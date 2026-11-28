#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "config/Secrets.hpp"

////////////////////////////////////////////////////////////////////////////////
// Service réseau chargé de la connexion Wi-Fi et de la découverte mDNS.
class NetworkService {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Connecte l'ESP32 au Wi-Fi en mode station et démarre mDNS (linn.local).
    static void begin() {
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
};
