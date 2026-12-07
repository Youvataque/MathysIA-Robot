#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP_I2S.h>
#include <WebServer.h>
#include <Wire.h>
#include "assets/Emotion.hpp"
#include "config/Pins.hpp"
#include "controllers/FaceController.hpp"
#include "controllers/HealthController.hpp"
#include "controllers/SpeakerController.hpp"
#include "services/FaceService.hpp"
#include "services/NetworkService.hpp"
#include "services/SpeakerService.hpp"
#include "services/WebServerService.hpp"
#include "services/MicService.hpp"

//hardware
Adafruit_SSD1306 display(128, 64, &Wire, -1);
I2SClass i2sSpeaker;
I2SClass i2sMic;

// services
WebServer server(80);
FaceService face(display);
SpeakerService speaker(i2sSpeaker);
MicService mic(i2sMic);

//controllers
HealthController healthController(server);
FaceController faceController(server, face);
SpeakerController speakerController(server, speaker);

////////////////////////////////////////////////////////////////////////////////
// Point d'entrée exécuté une fois au démarrage de l'ESP32-S3.
// Initialise le matériel, le visage par défaut, le Wi-Fi et le serveur HTTP.
void setup() {
    Serial.begin(115200);
    pinMode(Pins::SWITCH, INPUT_PULLUP);
    face.begin();
    face.setEmotion(Emotion::Neutral);
    speaker.begin();
    mic.begin();
    NetworkService::begin();
    WebServerService::begin(server, healthController, faceController, speakerController);
}

////////////////////////////////////////////////////////////////////////////////
// Boucle principale exécutée en continu : traite les requêtes HTTP
// entrantes et surveille l'état du switch physique.
void loop() {
    server.handleClient();
    if (digitalRead(Pins::SWITCH) == LOW)
        return;
}
