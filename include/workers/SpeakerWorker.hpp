#pragma once

#include "services/primitive/SpeakerService.hpp"
#include "types/AudioChunk.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

////////////////////////////////////////////////////////////////////////////////
// Worker FreeRTOS gérant la lecture audio asynchrone sur le Core 1 via une
// file FIFO de blocs AudioChunk transmise à SpeakerService.
class SpeakerWorker {
private:
    SpeakerService& _speaker;
    TaskHandle_t _taskHandle = nullptr;
    QueueHandle_t _queue = nullptr;
    QueueHandle_t _afeQueue = nullptr;
    AudioChunk _pendingChunk{};

    ////////////////////////////////////////////////////////////////////////////
    // Applique le volume au bloc joué et l'empile sans blocage dans _afeQueue
    // en maintenant une fenêtre glissante de référence (~3 blocs) pour l'AEC.
    void pushRefChunk(AudioChunk& chunk) {
        AudioChunk trash{};
        if (uxQueueMessagesWaiting(_afeQueue) >= 4) {
            xQueueReceive(_afeQueue, &trash, 0);
        }

        float volume = _speaker.getVolume();
        for (auto& sample: chunk.samples) {
            sample = static_cast<int16_t>(sample * volume);
        }
        xQueueSend(_afeQueue, &chunk, 0);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Point d'entrée statique FreeRTOS redirigeant l'exécution vers run().
    static void taskEntry(void *param) {
        static_cast<SpeakerWorker *>(param)->run();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Boucle infinie dépilant les AudioChunk à jouer sur le HP, ou envoyant
    // des blocs de silence quand la Queue est vide pour fixer la latence DMA.
    void run() {
        AudioChunk empty{};
        empty.size = CHUNK_SIZE;

        while (true) {
            AudioChunk chunk;
            if (xQueueReceive(_queue, &chunk, 0) == pdTRUE) {
                _speaker.playSound(chunk.samples, chunk.size);
                pushRefChunk(chunk);
            } else {
                _speaker.playSound(empty.samples, empty.size);
                pushRefChunk(empty);
            }
        }
    }

public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerWorker avec une référence vers SpeakerService.
    SpeakerWorker(SpeakerService& speaker): _speaker(speaker) {}

    ////////////////////////////////////////////////////////////////////////////
    // Crée les Queues audio (16 blocs) et référence AFE (8 blocs) puis lance
    // la tâche FreeRTOS sur le Core 1.
    void start() {
        if (_taskHandle != nullptr) return ;

        _queue = xQueueCreate(16, sizeof(AudioChunk));
        _afeQueue = xQueueCreate(8, sizeof(AudioChunk));

        xTaskCreatePinnedToCore(
            taskEntry,
            "Speaker",
            4096,
            this,
            2,
            &_taskHandle,
            1
        );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Accumule un tampon PCM 16-bit en blocs exacts de 256 samples (sans bloc
    // partiel) et les empile dans la Queue FreeRTOS du haut-parleur.
    void playSound(const int16_t *buffer, size_t size) {
        if (_queue == nullptr || buffer == nullptr || size == 0) return ;

        size_t offset = 0;
        while (offset < size) {
            size_t space = CHUNK_SIZE - _pendingChunk.size;
            size_t toCopy = std::min(space, size - offset);
            memcpy(
                &_pendingChunk.samples[_pendingChunk.size],
                &buffer[offset],
                toCopy * sizeof(int16_t)
            );
            _pendingChunk.size += toCopy;
            offset += toCopy;

            if (_pendingChunk.size == CHUNK_SIZE) {
                xQueueSend(_queue, &_pendingChunk, portMAX_DELAY);
                _pendingChunk.size = 0;
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vide immédiatement la Queue audio et le bloc en cours d'accumulation.
    void clearAudio() {
        if (_queue == nullptr) return ;

        _pendingChunk.size = 0;
        xQueueReset(_queue);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Met à jour le volume logiciel du haut-parleur via SpeakerService.
    bool setVolumeTo(float newVolume) {
        return _speaker.setVolumeTo(newVolume);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dépile un bloc de référence retardé depuis _afeQueue si au moins 2 blocs
    // sont en attente (retourne true si un bloc a été lu, false sinon).
    bool getSamples(AudioChunk& chunk) {
        if (_afeQueue == nullptr || uxQueueMessagesWaiting(_afeQueue) < 2) return false;

        if (xQueueReceive(_afeQueue, &chunk, 0)) {
            return true;
        }

        return false;
    }
};
