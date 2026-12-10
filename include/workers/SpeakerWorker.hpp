#pragma once

#include "services/primitive/SpeakerService.hpp"
#include "types/AudioChunk.hpp"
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

    ////////////////////////////////////////////////////////////////////////////
    // Point d'entrée statique FreeRTOS redirigeant l'exécution vers run().
    static void taskEntry(void *param) {
        static_cast<SpeakerWorker *>(param)->run();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Boucle infinie dépilant les AudioChunk à jouer sur le HP, ou envoyant
    // des blocs de silence quand la Queue est vide pour fixer la latence DMA.
    void run() {
        int16_t empty[CHUNK_SIZE] = {0};

        while (true) {
            AudioChunk chunk;
            if (xQueueReceive(_queue, &chunk, 0) == pdTRUE) {
                _speaker.playSound(chunk.samples, chunk.size);
            } else {
                _speaker.playSound(empty, CHUNK_SIZE);
            }
        }
    }

public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerWorker avec une référence vers SpeakerService.
    SpeakerWorker(SpeakerService& speaker): _speaker(speaker) {}

    ////////////////////////////////////////////////////////////////////////////
    // Crée la Queue audio (16 blocs) et lance la tâche FreeRTOS sur le Core 1.
    void start() {
        if (_taskHandle != nullptr) return ;

        _queue = xQueueCreate(16, sizeof(AudioChunk));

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
    // Découpe un tampon PCM 16-bit en blocs de 256 samples et les empile
    // dans la Queue FreeRTOS du haut-parleur.
    void playSound(const int16_t *buffer, size_t size) {
        if (_queue == nullptr) return ;

        size_t nbUsedChunk = (size + CHUNK_SIZE - 1) / CHUNK_SIZE;
        AudioChunk chunk;
        for (size_t x = 0; x < nbUsedChunk; x++) {
            size_t chunkSize = x < nbUsedChunk - 1 ? 256 : size - x * 256;
            memcpy(chunk.samples, &buffer[x * CHUNK_SIZE], sizeof(int16_t) * chunkSize);
            chunk.size = chunkSize;
            xQueueSend(_queue, &chunk, portMAX_DELAY);
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vide immédiatement la Queue audio du haut-parleur (ex. coupure de parole).
    void clearAudio() {
        if (_queue == nullptr) return ;

        xQueueReset(_queue);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Met à jour le volume logiciel du haut-parleur via SpeakerService.
    bool setVolumeTo(float newVolume) {
        return _speaker.setVolumeTo(newVolume);
    }
};
