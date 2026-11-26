#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "WebServer.h"
#include "components/Emotion.hpp"
#include "components/Face.hpp"
#include "HardwareSerial.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "utils/Setup.hpp"

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire, -1);
WebServer server = WebServer(80);
Face face = Face(display);
Emotion emot[] = {Emotion::Neutral, Emotion::Angry, Emotion::Ashamed, Emotion::Happy};
int indexEmot = 1;

void setup() {
    Setup::setInput(face);
    face.setEmotion(Emotion::Neutral);
    Setup::setWifi();
    Setup::setWebServ(server, face);
}

void loop() {
    server.handleClient();
    if (digitalRead(SWITCH) == LOW)
        return ;

    if (digitalRead(BUTTON) == LOW) {
        Serial.println("Bouton cliqué");
        face.setEmotion(emot[indexEmot]);
        Serial.printf("Emotion sélectionné: %d\n", indexEmot);
        if (indexEmot == 3) indexEmot = -1;
        indexEmot++;
        delay(300);
    }
}
