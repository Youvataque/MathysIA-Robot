#pragma once

#include "services/bridge/PipecatWsService.hpp"
#include "types/AudioChunk.hpp"
#include "workers/MicWorker.hpp"
#include <atomic>
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

////////////////////////////////////////////////////////////////////////////////
// Commandes de contrôle de session exécutables par PipecatWorker sur Core 0.
enum class Command {
    NONE,
    START,
    STOP
};

////////////////////////////////////////////////////////////////////////////////
// Worker FreeRTOS (Core 0) orchestrant la boucle réseau Pipecat et l'envoi
// continu des blocs audio capturés par MicWorker.
class PipecatWorker {
private:

    PipecatWsService& _wsClient;
    MicWorker& _mic;
    TaskHandle_t _taskHandle = nullptr;
    std::atomic<Command> _command = Command::NONE;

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
            executeCommand();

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

    ////////////////////////////////////////////////////////////////////////////
    // Consomme et exécute la commande en attente (START ou STOP) sur le Core 0.
    void executeCommand() {
        switch (_command) {
            case Command::START:
                _command = Command::NONE;
                _wsClient.connect();
                break;
            case Command::STOP:
                _command = Command::NONE;
                _wsClient.disconnect();
                break;
            default:
                break;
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

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une commande atomique à exécuter au prochain tour de run().
    void selectCommand(Command command) {
        _command = command;
    }
};
