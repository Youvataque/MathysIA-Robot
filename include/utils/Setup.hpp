#pragma once
#include "components/Emotion.hpp"
#include "components/Face.hpp"
#include "HardwareSerial.h"
#include "Secrets.hpp"
#include "WiFiType.h"
#include "controllers/BaseController.hpp"
#include "controllers/FaceController.hpp"
#include "esp32-hal.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <iterator>
#include "controllers/healthController.hpp"
#include <ESP_I2S.h>

#define SWITCH 4

#define HP_LRC 7
#define HP_BCLK 15
#define HP_DIN 16

////////////////////////////////////////////////////////////////////////////////
// Regroupe les routines d'initialisation matérielle et réseau au démarrage.
class Setup {
public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise la liaison série, l'écran OLED (Face) et les broches GPIO.
    static void setInput(Face& face){
        Serial.begin(115200);
        face.begin();
        pinMode(SWITCH, INPUT_PULLUP);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Configure les broches I2S (BCLK, LRC, DIN) pour le haut-parleur.
    static void setHp(I2SClass& i2s) {
        i2s.setPins(HP_BCLK, HP_LRC, HP_DIN);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Connecte l'ESP32 au Wi-Fi en mode station et démarre mDNS (linn.local).
    static void setWifi() {
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid, password);
        Serial.printf("Wifi en cours de connexion ");
        while (WiFi.status() != WL_CONNECTED) {
            Serial.print(".");
            delay(500);
        }
        Serial.printf(
            "\nWifi connecté sur : %s. Mon ip est : %s\n",
            ssid,
            WiFi.localIP().toString().c_str()
        );
        MDNS.begin("linn");
        Serial.println("Linn est exposé sur : linn.local");
    }

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les contrôleurs, le handler 404 et les headers collectés,
    // puis démarre le serveur HTTP.
    static void setWebServ(WebServer& srv, Face& face) {
        const char * headerKeys[] = {"X-API-Key", "Authorization"};

        HealthController::registerRoutes(srv);
        FaceController::registerRoutes(srv, face);

        srv.onNotFound([&srv, &face]() {
            face.setEmotion(Emotion::Angry);
            BaseController::sendJsonMessage(srv, 404, "Nothing here");
        });

        srv.collectHeaders(headerKeys, std::size(headerKeys));
        srv.begin();
    }


};
