#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "ESP_I2S.h"
#include "WebServer.h"
#include "components/Emotion.hpp"
#include "components/Face.hpp"
#include "HardwareSerial.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "utils/Setup.hpp"

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire, -1);
I2SClass i2s;
WebServer server = WebServer(80);
Face face = Face(display);

////////////////////////////////////////////////////////////////////////////////
// Point d'entrée exécuté une fois au démarrage de l'ESP32-S3.
// Initialise les entrées/sorties, le visage par défaut, le Wi-Fi et l'API.
void setup() {
    Setup::setInput(face);
    face.setEmotion(Emotion::Neutral);
    Setup::setWifi();
    Setup::setWebServ(server, face);
}

////////////////////////////////////////////////////////////////////////////////
// Boucle principale exécutée en continu : traite les requêtes HTTP
// entrantes et surveille l'état du switch physique.
void loop() {
    server.handleClient();
    if (digitalRead(SWITCH) == LOW)
        return ;
}
