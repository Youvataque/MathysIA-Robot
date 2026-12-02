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
        Serial.printf("Connecting to Wi-Fi ");
        while (WiFi.status() != WL_CONNECTED) {
            Serial.print(".");
            delay(500);
        }
        Serial.printf(
            "\nConnected to Wi-Fi: %s (IP: %s)\n",
            ssid,
            WiFi.localIP().toString().c_str()
        );
        MDNS.begin("linn");
        Serial.println("Linn is reachable at http://linn.local");
    }
};
