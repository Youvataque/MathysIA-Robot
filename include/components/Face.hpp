#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "Emotion.hpp"
#include "FaceBitmaps.hpp"
#include <optional>

////////////////////////////////////////////////////////////////////////////////
// Gère l'affichage du visage et des émotions de Linn sur l'écran OLED.
// Encapsule l'état courant et les appels matériels Adafruit_SSD1306.
class Face {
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
    // Initialise le composant Face avec une référence vers l'écran OLED.
    Face(Adafruit_SSD1306& display): _display(display) {};

    ////////////////////////////////////////////////////////////////////////////
    // Démarre le bus I2C (pins 2, 1) et initialise le contrôleur SSD1306.
    void begin() {
        Wire.begin(2, 1);
        _display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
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
