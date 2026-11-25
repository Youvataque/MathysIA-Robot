#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "Emotion.hpp"
#include "Face.hpp"
#include "HardwareSerial.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"


#define BUTTON 35
#define SWITCH 36

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire, -1);
Face face = Face(display);
Emotion emot[] = {Emotion::Neutral, Emotion::Angry, Emotion::Ashamed, Emotion::Happy};
int indexEmot = 0;

void setup() {
    Serial.begin(115200);
    face.begin();
    pinMode(BUTTON, INPUT_PULLUP);
    pinMode(SWITCH, INPUT_PULLUP);
    face.setEmotion(Emotion::Neutral);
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
