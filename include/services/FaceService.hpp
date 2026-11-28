#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <optional>
#include "assets/Emotion.hpp"
#include "assets/FaceBitmaps.hpp"
#include "config/Pins.hpp"

////////////////////////////////////////////////////////////////////////////////
// Service gérant l'affichage du visage et des émotions de Linn sur l'OLED.
// Encapsule l'état courant et les appels matériels Adafruit_SSD1306.
class FaceService {
private:
    std::optional<Emotion> _state;
    Adafruit_SSD1306& _display;

    ////////////////////////////////////////////////////////////////////////////
    // Dessine le bitmap d'une émotion sur l'OLED si l'état a changé.
    // Met à jour _state pour éviter les rafraîchissements inutiles.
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
    ////////////////////////////////////////////////////////////////////////////
    // Initialise FaceService avec une référence vers l'écran OLED.
    FaceService(Adafruit_SSD1306& display): _display(display) {}

    ////////////////////////////////////////////////////////////////////////////
    // Démarre le bus I2C et initialise le contrôleur OLED SSD1306.
    void begin() {
        Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
        _display.begin(SSD1306_SWITCHCAPVCC, Pins::OLED_ADDR);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Applique une émotion directement à partir de sa valeur d'enum Emotion.
    void setEmotion(Emotion emotion) {
        for (const auto& item : EMOTIONS) {
            if (item.value == emotion) {
                apply(item);
                return;
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Recherche et applique une émotion par son nom (insensible à la casse).
    // Retourne true si trouvée, false si le nom ne correspond à aucune entrée.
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
