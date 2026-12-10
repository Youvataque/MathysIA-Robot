#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include "assets/Emotion.hpp"
#include "types/FacePose.hpp"

////////////////////////////////////////////////////////////////////////////////
// Constantes géométriques OLED bicolore et patterns d'animation procéduraux
// propres à chaque émotion du visage de Linn (inspirés de linn_drawing.tsx).
namespace FacePatterns {
    constexpr int16_t YELLOW_MIN_Y = 0;
    constexpr int16_t YELLOW_MAX_Y = 15;
    constexpr int16_t BLUE_MIN_Y = 16;
    constexpr int16_t BLUE_MAX_Y = 63;

    constexpr float OLED_CX = 64.0f;
    constexpr float BROW_CY = 8.5f;
    constexpr float FACE_CY = 36.0f;
    constexpr float SVG_CX = 300.0f;
    constexpr float SVG_CY = 270.0f;
    constexpr float SCALE_X = 0.45f;
    constexpr float BROW_SCALE_Y = 0.30f;
    constexpr float FACE_SCALE_Y = 0.36f;
    constexpr float DEG_TO_RAD_F = 3.14159265f / 180.0f;

    constexpr float EYE_X[2] = {252.0f, 348.0f};
    constexpr float BLUSH_X[2] = {236.0f, 332.0f};
    constexpr float BROW_VX[6] = {-23.0f, -23.0f, 8.0f, 24.0f, 21.0f, 7.0f};
    constexpr float BROW_VY[6] = {8.0f, 1.0f, -8.0f, 0.0f, 5.0f, -1.0f};

    ////////////////////////////////////////////////////////////////////////////
    // Calcule la pose cible animée en continu pour une émotion à l'instant t.
    inline FacePose computePose(Emotion emotion, float t, float idleLookX, float idleLookY) {
        FacePose target{};

        switch (emotion) {
            case Emotion::Neutral:
                target.mood = 0.3f;
                target.lookX = idleLookX;
                target.lookY = idleLookY;
                target.bobY = sinf(t * 2.1f) * 2.2f;
                break;

            case Emotion::Happy:
                target.mood = 1.0f;
                target.happy = 1.0f;
                target.bobY = -fabsf(sinf(t * 4.2f)) * 6.5f;
                target.lookX = sinf(t * 2.1f) * 4.0f;
                break;

            case Emotion::Content:
                target.mood = 1.0f;
                target.happy = 0.0f;
                target.lookX = sinf(t * 1.1f) * 7.0f;
                target.lookY = sinf(t * 0.7f) * 3.0f;
                target.bobY = sinf(t * 2.4f) * 3.0f;
                break;

            case Emotion::Angry:
                target.mood = -1.0f;
                target.lookX = sinf(t * 1.8f) * 5.0f + sinf(t * 29.0f) * 1.5f;
                target.lookY = 2.0f + sinf(t * 23.0f) * 1.0f;
                target.bobY = sinf(t * 5.0f) * 1.8f;
                break;

            case Emotion::Ashamed:
                target.mood = 0.0f;
                target.shame = 1.0f;
                target.wavyMouth = 1.0f;
                target.lookX = -6.0f + sinf(t * 1.7f) * 8.0f;
                target.lookY = sinf(t * 1.1f) * 2.5f;
                target.bobY = sinf(t * 1.8f) * 2.0f;
                break;

            case Emotion::Zen:
                target.mood = 0.6f;
                target.zen = 1.0f;
                target.bobY = sinf(t * 1.3f) * 5.0f;
                break;

            case Emotion::Thinking:
                target.mood = 0.05f;
                target.lookX = sinf(t * 1.15f) * 15.0f;
                target.lookY = -10.0f + sinf(t * 2.3f) * 2.0f;
                target.eyeScaleL = 0.92f;
                target.eyeScaleR = 0.92f;
                target.browOffsetL = -7.0f + sinf(t * 1.15f) * 2.0f;
                target.browOffsetR = 4.0f;
                target.browAngleL = 10.0f;
                target.browAngleR = -12.0f;
                target.bobY = sinf(t * 1.6f) * 2.0f;
                break;

            case Emotion::Confused:
                target.mood = -0.15f;
                target.wavyMouth = 1.0f;
                target.lookX = sinf(t * 1.5f) * 12.0f;
                target.lookY = sinf(t * 0.9f) * 3.5f;
                target.eyeScaleL = 0.72f;
                target.eyeScaleR = 1.14f;
                target.browOffsetL = 6.0f;
                target.browOffsetR = -9.0f - sinf(t * 2.4f) * 2.0f;
                target.browAngleL = -15.0f;
                target.browAngleR = 14.0f;
                target.bobY = sinf(t * 2.2f) * 2.5f;
                break;

            case Emotion::Listening:
                target.mood = 0.45f;
                target.eyeScaleL = 1.08f + sinf(t * 3.2f) * 0.04f;
                target.eyeScaleR = 1.08f + sinf(t * 3.2f) * 0.04f;
                target.browOffsetL = -6.0f;
                target.browOffsetR = -6.0f;
                target.lookX = sinf(t * 0.9f) * 4.0f;
                target.lookY = -2.0f + sinf(t * 2.8f) * 2.0f;
                target.bobY = sinf(t * 2.8f) * 2.5f;
                break;

            case Emotion::Speaking: {
                float talk = 0.5f + 0.35f * sinf(t * 13.0f) + 0.25f * sinf(t * 19.7f);
                target.mood = 0.6f;
                target.mouth = std::clamp(talk, 0.08f, 0.95f);
                target.lookX = sinf(t * 1.4f) * 6.0f;
                target.lookY = sinf(t * 2.1f) * 2.5f;
                target.browOffsetL = -4.0f * target.mouth;
                target.browOffsetR = -4.0f * target.mouth;
                target.bobY = sinf(t * 4.0f) * 2.5f;
                break;
            }

            case Emotion::Surprised:
                target.mood = 0.2f;
                target.mouth = 0.75f + sinf(t * 5.0f) * 0.12f;
                target.eyeScaleL = 1.20f;
                target.eyeScaleR = 1.20f;
                target.browOffsetL = -11.0f;
                target.browOffsetR = -11.0f;
                target.browAngleL = 8.0f;
                target.browAngleR = 8.0f;
                target.bobY = sinf(t * 6.0f) * 2.5f;
                break;

            case Emotion::Sleeping:
                target.mood = 0.25f;
                target.sleep = 1.0f;
                target.bobY = sinf(t * 1.1f) * 4.5f;
                break;
        }

        return target;
    }
}
