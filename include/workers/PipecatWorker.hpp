#pragma once

#include "services/bridge/PipecatWsService.hpp"
#include "services/primitive/WakeWordService.hpp"
#include "types/AudioChunk.hpp"
#include "workers/MicWorker.hpp"
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

////////////////////////////////////////////////////////////////////////////////
// Worker FreeRTOS (Core 0) aiguillant le flux micro propre entre le wakeword
// en veille et le streaming WebSocket Pipecat lorsque la session est active.
class PipecatWorker {
private:

    PipecatWsService& _wsClient;
    MicWorker& _mic;
    WakeWordService& _wakeWord;
    TaskHandle_t _taskHandle = nullptr;
    bool _wasActive = false;

    ////////////////////////////////////////////////////////////////////////////
    // Point d'entrée statique FreeRTOS redirigeant l'exécution vers run().
    static void taskEntry(void *param) {
        reinterpret_cast<PipecatWorker*>(param)->run();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Boucle infinie gérant le WebSocket Pipecat en appel et la détection
    // locale du mot de réveil "ok linn" pendant la veille.
    void run() {
        while (true) {
            _wsClient.loop();

            AudioChunk audio;

            if (_wsClient.isConnected()) {
                _wasActive = true;
                if (_mic.listen(audio)) {
                    _wsClient.sendBin(
                        reinterpret_cast<const uint8_t *>(audio.samples),
                        audio.size * sizeof(int16_t)
                    );
                }
            } else if (!_wsClient.isActive()) {
                if (_wasActive) {
                    _wasActive = false;
                    _wakeWord.reset();
                }

                if (_mic.listen(audio)) {
                    if (_wakeWord.detect(audio.samples, audio.size)) {
                        Serial.println("[WakeWord] 'ok linn' detected!");
                        _wakeWord.reset();
                        _mic.clear();
                        _wsClient.connect();
                        _wasActive = true;
                    }
                }
            } else {
                _wasActive = true;
                _mic.clear();
            }

            vTaskDelay(pdMS_TO_TICKS(2));
        }
    }

public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise PipecatWorker avec PipecatWsService, MicWorker et WakeWord.
    PipecatWorker(
        PipecatWsService& wsClient,
        MicWorker& mic,
        WakeWordService& wakeWord
    ): _wsClient(wsClient), _mic(mic), _wakeWord(wakeWord) {}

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
