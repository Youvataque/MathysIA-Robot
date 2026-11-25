#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "Emotion.hpp"
#include "Face.hpp"
#include "HardwareSerial.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "Setup.hpp"

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire, -1);
Face face = Face(display);
Emotion emot[] = {Emotion::Neutral, Emotion::Angry, Emotion::Ashamed, Emotion::Happy};
int indexEmot = 0;

void setup() {
    face.setEmotion(Emotion::Neutral);
    Setup::setInput(face);
    Setup::setWifi();
}

void loop() {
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
