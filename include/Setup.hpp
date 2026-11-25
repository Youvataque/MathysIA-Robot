#pragma once
#include "Face.hpp"
#include "HardwareSerial.h"
#include "Secrets.hpp"
#include "WiFiType.h"
#include "esp32-hal.h"
#include <WiFi.h>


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
    }

};
