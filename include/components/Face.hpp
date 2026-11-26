#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "Emotion.hpp"
#include "FaceBitmaps.hpp"
#include <optional>

class Face {
private:

    std::optional<Emotion> _state;
    Adafruit_SSD1306& _display;

public:
    Face(Adafruit_SSD1306& display): _display(display) {};

    void begin() {
        Wire.begin(2, 1);
        _display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    }

    void setEmotion(Emotion emotion) {
        if (_state == emotion) {
            return ;
        }
        _display.clearDisplay();
        _state = emotion;
        _display.drawBitmap(
            0,
            0,
            FaceBitmaps::forEmotion(emotion),
            FaceBitmaps::WIDTH,
            FaceBitmaps::HEIGHT,
            SSD1306_WHITE
        );
        _display.display();
    }
};
