#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP_I2S.h>
#include <WebServer.h>
#include <Wire.h>
#include "WebSocketsClient.h"
#include "assets/Emotion.hpp"
#include "config/Pins.hpp"
#include "controllers/FaceController.hpp"
#include "controllers/HealthController.hpp"
#include "controllers/SpeakerController.hpp"
#include "services/bridge/PipecatWsService.hpp"
#include "services/primitive/AfeService.hpp"
#include "services/primitive/FaceService.hpp"
#include "services/primitive/NetworkService.hpp"
#include "services/primitive/SpeakerService.hpp"
#include "services/primitive/WebServerService.hpp"
#include "services/primitive/MicService.hpp"
#include "workers/FaceWorker.hpp"
#include "workers/MicWorker.hpp"
#include "workers/PipecatWorker.hpp"
#include "workers/SpeakerWorker.hpp"
#include "workers/WebServerWorker.hpp"

//hardware
Adafruit_SSD1306 display(128, 64, &Wire, -1);
I2SClass i2sSpeaker;
I2SClass i2sMic;

// vars
bool isWsAlreadyActive = false;

// services
WebServer server(80);
WebSocketsClient wsClient;
FaceService face(display);
SpeakerService speaker(i2sSpeaker);
MicService mic(i2sMic);
AfeService afeService;


// workers
FaceWorker faceWorker(face);
WebServerWorker webServerWorker(server);
SpeakerWorker speakerWorker(speaker);
MicWorker micWorker(mic, afeService, speakerWorker);
// service obligatoirement après un worker
PipecatWsService pipecatWsService(wsClient, speakerWorker, face);
// workers suite
PipecatWorker pipecatWorker(pipecatWsService, micWorker);

//controllers
HealthController healthController(server);
FaceController faceController(server, face);
SpeakerController speakerController(server, speakerWorker);



////////////////////////////////////////////////////////////////////////////////
// Point d'entrée exécuté une fois au démarrage de l'ESP32-S3 : initialise
// le matériel, le Wi-Fi, le serveur HTTP et démarre les workers FreeRTOS.
void setup() {
    Serial.begin(115200);
    pinMode(Pins::SWITCH, INPUT_PULLUP);
    face.begin();
    face.setDefaultEmotion(Emotion::Sleeping, FaceService::DEFAULT_REVERT_DELAY_MS);
    faceWorker.start();
    speaker.begin();
    mic.begin();
    afeService.begin();
    afeService.printInfo();
    NetworkService::begin();
    WebServerService::begin(server, healthController, faceController, speakerController);

    // Lancement des workers
    webServerWorker.start();
    speakerWorker.start();
    micWorker.start();
    pipecatWsService.begin();
    pipecatWorker.start();
}

////////////////////////////////////////////////////////////////////////////////
// Boucle principale en continu : surveille le switch physique et commande
// le démarrage ou l'arrêt de la session Pipecat sur transition.
void loop() {
    vTaskDelay(pdMS_TO_TICKS(50));

    if (digitalRead(Pins::SWITCH) == LOW && !isWsAlreadyActive) {
        isWsAlreadyActive = true;
        pipecatWorker.selectCommand(Command::START);
    } else if (digitalRead(Pins::SWITCH) == HIGH && isWsAlreadyActive) {
        isWsAlreadyActive = false;
        pipecatWorker.selectCommand(Command::STOP);
    }
}
