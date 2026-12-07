#pragma once

#include "services/primitive/MicService.hpp"
#include "types/AudioChunk.hpp"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

////////////////////////////////////////////////////////////////////////////////
// Worker FreeRTOS gérant la capture audio asynchrone sur le Core 1 via une
// file FIFO de blocs AudioChunk alimentée par MicService.
class MicWorker {
private:
    MicService& _mic;
    std::atomic<bool> _isListening = false;
    TaskHandle_t _taskHandle = nullptr;
    QueueHandle_t _queue = nullptr;

    ////////////////////////////////////////////////////////////////////////////
    // Point d'entrée statique FreeRTOS redirigeant l'exécution vers run().
    static void taskEntry(void *param) {
        static_cast<MicWorker*>(param)->run();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Boucle infinie capturant les blocs AudioChunk tant que l'écoute est
    // active, puis les empilant sans blocage dans la Queue FreeRTOS.
    void run() {
        while (true) {
            if (_isListening) {
                AudioChunk chunk;
                chunk.size = CHUNK_SIZE;
                _mic.listen(chunk.samples, chunk.size);
                xQueueSend(_queue, &chunk, 0);
            } else {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
    }

public:
    ////////////////////////////////////////////////////////////////////////////
    // Initialise MicWorker avec une référence vers MicService.
    MicWorker(MicService& mic): _mic(mic) {}

    ////////////////////////////////////////////////////////////////////////////
    // Crée la Queue audio (16 blocs) et lance la tâche FreeRTOS sur le Core 1.
    void start() {
        if (_taskHandle != nullptr) return ;

        _queue = xQueueCreate(16, sizeof(AudioChunk));

        xTaskCreatePinnedToCore(
            taskEntry,
            "Mic",
            4096,
            this,
            2,
            &_taskHandle,
            1
        );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Active la capture si besoin et dépile un AudioChunk (retourne true si
    // un bloc était disponible dans la Queue, false sinon).
    bool listen(AudioChunk& chunk) {
        if (_queue == nullptr) return false;

        if (!_isListening) _isListening = true;
        if (xQueueReceive(_queue, &chunk, 0) == pdTRUE) {
            return true;
        }

        return false;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vide la Queue audio et désactive la capture sur le worker micro.
    void stopListen() {
        _isListening = false;

        if (_queue == nullptr) return ;
        xQueueReset(_queue);
    }
};
