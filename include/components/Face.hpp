#pragma once
#include <Arduino.h>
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

    void apply(const EmotionItem& item) {
        if (_state == item.value) {
            return;
        }
        _display.clearDisplay();
        _state = item.value;
        _display.drawBitmap(
            0,
            0,
            item.bitmap,
            FaceBitmaps::WIDTH,
            FaceBitmaps::HEIGHT,
            SSD1306_WHITE
        );
        _display.display();
    }

public:
    Face(Adafruit_SSD1306& display): _display(display) {};

    void begin() {
        Wire.begin(2, 1);
        _display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    }

    void setEmotion(Emotion emotion) {
        for (const auto& item : EMOTIONS) {
            if (item.value == emotion) {
                apply(item);
                return;
            }
        }
    }

    bool setEmotion(const String& name) {
        for (const auto& item : EMOTIONS) {
            if (name.equalsIgnoreCase(item.name)) {
                apply(item);
                return true;
            }
        }
        return false;
    }
};
