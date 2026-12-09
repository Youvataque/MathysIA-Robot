#pragma once

#include "services/bridge/PipecatWsService.hpp"
#include "types/AudioChunk.hpp"
#include "workers/MicWorker.hpp"
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

////////////////////////////////////////////////////////////////////////////////
// Worker FreeRTOS (Core 0) orchestrant la boucle réseau Pipecat et l'envoi
// continu des blocs audio capturés par MicWorker.
class PipecatWorker {
private:

    PipecatWsService& _wsClient;
    MicWorker& _mic;
    TaskHandle_t _taskHandle = nullptr;

    ////////////////////////////////////////////////////////////////////////////
    // Point d'entrée statique FreeRTOS redirigeant l'exécution vers run().
    static void taskEntry(void *param) {
        reinterpret_cast<PipecatWorker*>(param)->run();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Boucle infinie faisant tourner le WebSocket Pipecat et transmettant les
    // blocs audio du micro tant que la connexion est établie.
    void run() {
        while (true) {
            _wsClient.loop();

            AudioChunk audio;

            if (_wsClient.isConnected()) {
                if (_mic.listen(audio)) {
                    _wsClient.sendBin(
                        reinterpret_cast<const uint8_t *>(audio.samples),
                        audio.size * sizeof(int16_t)
                    );
                }
            } else {
                _mic.stopListen();
            }

            vTaskDelay(pdMS_TO_TICKS(2));
        }
    }

public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise PipecatWorker avec le service WebSocket Pipecat et MicWorker.
    PipecatWorker(PipecatWsService& wsClient, MicWorker& mic): _wsClient(wsClient), _mic(mic) {}

    ////////////////////////////////////////////////////////////////////////////
    // Lance la tâche FreeRTOS Pipecat sur le Core 0 (stack 8192, priorité 2).
    void start() {
        if (_taskHandle != nullptr) return ;

        xTaskCreatePinnedToCore(
            taskEntry,
            "Pipecat",
            8192,
            this,
            2,
            &_taskHandle,
            0
        );
    }
};
