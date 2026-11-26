#pragma once
#include "Arduino.h"
#include "components/Emotion.hpp"
#include "components/Face.hpp"
#include "HardwareSerial.h"
#include "Secrets.hpp"
#include "WiFiType.h"
#include "esp32-hal.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <iterator>
#include "controllers/healthController.hpp"

#define BUTTON 35
#define SWITCH 36

class Setup {
public:

    static void setInput(Face& face){
        Serial.begin(115200);
        face.begin();
        pinMode(BUTTON, INPUT_PULLUP);
        pinMode(SWITCH, INPUT_PULLUP);
    }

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

    static void setWebServ(WebServer& srv, Face& face) {
        const char * headerKeys[] = {"X-API-Key", "Authorization"};

        HealthController::registerRoutes(srv);

        srv.onNotFound([&srv, &face]() {
            face.setEmotion(Emotion::Angry);
            srv.send(404, "text/plain", "Nothing here");
        });

        srv.collectHeaders(headerKeys, std::size(headerKeys));
        srv.begin();
    }

    static bool checkWebServKey(std::string& key) {
        for (size_t x = 0; x < std::size(apiKeys); x++) {
            if (apiKeys[x] == key) return true;
        }
        return false;
    }
};
