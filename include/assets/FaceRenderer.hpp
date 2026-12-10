#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "assets/Emotion.hpp"
#include "assets/FacePatterns.hpp"
#include "types/FacePose.hpp"

////////////////////////////////////////////////////////////////////////////////
// Moteur de dessin procédural des formes du visage de Linn sur OLED 128x64
// bicolore (sourcils/notifs en zone jaune 0-15, yeux/bouche en zone bleue).
class FaceRenderer {
private:
    ////////////////////////////////////////////////////////////////////////////
    // Convertit une coordonnée X du repère SVG SCREEN vers l'écran OLED 128x64.
    static float toX(const FacePose& pose, float svgX) {
        float sx = std::max(0.01f, pose.crtW);
        return FacePatterns::OLED_CX + (svgX - FacePatterns::SVG_CX) * FacePatterns::SCALE_X * sx;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Convertit une coordonnée Y du repère SVG vers la zone bleue (y = 16..63).
    static float toFaceY(const FacePose& pose, float svgY) {
        float sy = std::max(0.015f, pose.crtH);
        return FacePatterns::FACE_CY
            + (svgY + pose.bobY - FacePatterns::SVG_CY) * FacePatterns::FACE_SCALE_Y * sy;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dessine une ellipse pleine par scanlines, strictement en zone bleue.
    static void drawFilledEllipse(
        Adafruit_SSD1306& display,
        float cx, float cy,
        float rx, float ry
    ) {
        int16_t icx = static_cast<int16_t>(roundf(cx));
        int16_t icy = static_cast<int16_t>(roundf(cy));
        int16_t irx = std::max<int16_t>(1, static_cast<int16_t>(roundf(rx)));
        int16_t iry = static_cast<int16_t>(roundf(ry));

        if (iry < 1) {
            int16_t y = std::clamp<int16_t>(icy, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y);
            display.drawFastHLine(icx - irx, y, irx * 2 + 1, SSD1306_WHITE);
            return;
        }

        for (int16_t dy = -iry; dy <= iry; dy++) {
            int16_t y = icy + dy;
            if (y < FacePatterns::BLUE_MIN_Y || y > FacePatterns::BLUE_MAX_Y) continue;
            float norm = static_cast<float>(dy) / static_cast<float>(iry);
            float inside = 1.0f - norm * norm;
            if (inside < 0.0f) continue;
            int16_t span = static_cast<int16_t>(roundf(rx * sqrtf(inside)));
            display.drawFastHLine(icx - span, y, span * 2 + 1, SSD1306_WHITE);
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Trace un segment épais confiné dans la bande verticale [minY, maxY].
    static void drawThickLine(
        Adafruit_SSD1306& display,
        float x0, float y0,
        float x1, float y1,
        int16_t radius,
        int16_t minY, int16_t maxY
    ) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        int steps = std::max(1, static_cast<int>(ceilf(hypotf(dx, dy))));
        int16_t lo = minY + radius;
        int16_t hi = maxY - radius;

        for (int i = 0; i <= steps; i++) {
            float t = static_cast<float>(i) / static_cast<float>(steps);
            int16_t px = static_cast<int16_t>(roundf(x0 + dx * t));
            int16_t py = std::clamp<int16_t>(static_cast<int16_t>(roundf(y0 + dy * t)), lo, hi);
            if (radius <= 0) {
                display.drawPixel(px, py, SSD1306_WHITE);
            } else {
                display.fillCircle(px, py, radius, SSD1306_WHITE);
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Trace une courbe de Bézier quadratique confinée dans [minY, maxY].
    static void drawThickQuadBezier(
        Adafruit_SSD1306& display,
        float x0, float y0,
        float x1, float y1,
        float x2, float y2,
        int16_t radius,
        int16_t minY, int16_t maxY
    ) {
        constexpr int STEPS = 18;
        int16_t lo = minY + radius;
        int16_t hi = maxY - radius;

        for (int i = 0; i <= STEPS; i++) {
            float t = static_cast<float>(i) / static_cast<float>(STEPS);
            float u = 1.0f - t;
            float px = u * u * x0 + 2.0f * u * t * x1 + t * t * x2;
            float py = u * u * y0 + 2.0f * u * t * y1 + t * t * y2;
            int16_t ix = static_cast<int16_t>(roundf(px));
            int16_t iy = std::clamp<int16_t>(static_cast<int16_t>(roundf(py)), lo, hi);
            if (radius <= 0) {
                display.drawPixel(ix, iy, SSD1306_WHITE);
            } else {
                display.fillCircle(ix, iy, radius, SSD1306_WHITE);
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dessine le polygone d'un sourcil de Linn en zone jaune stricte (y=0..15).
    static void drawEyebrow(
        Adafruit_SSD1306& display,
        const FacePose& pose,
        float svgCx, float browY,
        float angleDeg, float side
    ) {
        float rad = angleDeg * FacePatterns::DEG_TO_RAD_F;
        float ca = cosf(rad);
        float sa = sinf(rad);
        float sy = std::max(0.015f, pose.crtH);

        int16_t px[6];
        int16_t py[6];
        int16_t minPy = FacePatterns::YELLOW_MAX_Y;
        int16_t maxPy = FacePatterns::YELLOW_MIN_Y;

        for (int i = 0; i < 6; i++) {
            float lx = FacePatterns::BROW_VX[i] * side;
            float ly = FacePatterns::BROW_VY[i];
            float rx = lx * ca - ly * sa;
            float ry = lx * sa + ly * ca;
            px[i] = static_cast<int16_t>(roundf(toX(pose, svgCx + rx)));
            py[i] = static_cast<int16_t>(roundf(browY + ry * FacePatterns::BROW_SCALE_Y * sy));
            minPy = std::min(minPy, py[i]);
            maxPy = std::max(maxPy, py[i]);
        }

        int16_t shiftY = 0;
        if (maxPy > FacePatterns::YELLOW_MAX_Y) {
            shiftY = FacePatterns::YELLOW_MAX_Y - maxPy;
        } else if (minPy < FacePatterns::YELLOW_MIN_Y) {
            shiftY = FacePatterns::YELLOW_MIN_Y - minPy;
        }
        if (shiftY != 0) {
            for (int i = 0; i < 6; i++) {
                py[i] = std::clamp<int16_t>(
                    py[i] + shiftY, FacePatterns::YELLOW_MIN_Y, FacePatterns::YELLOW_MAX_Y
                );
            }
        }

        display.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], SSD1306_WHITE);
        display.fillTriangle(px[0], py[0], px[2], py[2], px[5], py[5], SSD1306_WHITE);
        display.fillTriangle(px[5], py[5], px[2], py[2], px[3], py[3], SSD1306_WHITE);
        display.fillTriangle(px[5], py[5], px[3], py[3], px[4], py[4], SSD1306_WHITE);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dessine une bouche ouverte (parole / surprise) confinée en zone bleue.
    static void drawOpenMouth(
        Adafruit_SSD1306& display,
        float cx, float topY,
        float halfW, float topDrop, float bottomY
    ) {
        int16_t xStart = static_cast<int16_t>(roundf(cx - halfW));
        int16_t xEnd = static_cast<int16_t>(roundf(cx + halfW));
        if (xEnd <= xStart) return;

        for (int16_t x = xStart; x <= xEnd; x++) {
            float u = (static_cast<float>(x) - cx) / halfW;
            float arch = 1.0f - u * u;
            if (arch < 0.0f) continue;
            int16_t yTop = std::clamp<int16_t>(
                static_cast<int16_t>(roundf(topY + topDrop * arch)),
                FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
            );
            int16_t yBot = std::clamp<int16_t>(
                static_cast<int16_t>(roundf(topY + (bottomY - topY) * arch)),
                yTop, FacePatterns::BLUE_MAX_Y
            );
            display.drawFastVLine(x, yTop, yBot - yTop + 1, SSD1306_WHITE);
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dessine la bouche ondulée (honteux / confus) confinée en zone bleue.
    static void drawWavyMouth(
        Adafruit_SSD1306& display,
        const FacePose& pose,
        float svgCx, float svgCy,
        float svgHalfW, float svgAmp
    ) {
        constexpr int STEPS = 24;
        for (int i = 0; i <= STEPS; i++) {
            float t = static_cast<float>(i) / static_cast<float>(STEPS);
            float sx = svgCx - svgHalfW + t * (svgHalfW * 2.0f);
            float sy = svgCy + sinf(t * 3.14159265f * 4.0f) * svgAmp;
            int16_t ix = static_cast<int16_t>(roundf(toX(pose, sx)));
            int16_t iy = std::clamp<int16_t>(
                static_cast<int16_t>(roundf(toFaceY(pose, sy))),
                FacePatterns::BLUE_MIN_Y + 1, FacePatterns::BLUE_MAX_Y - 1
            );
            display.fillCircle(ix, iy, 1, SSD1306_WHITE);
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rendu des yeux strictement en zone bleue (ovales, ^ ^, zen U U, dodo).
    static void drawEyes(Adafruit_SSD1306& display, const FacePose& pose) {
        float cross = std::max(0.0f, -pose.mood);
        float sh = pose.shame;
        float baseScale = (1.0f - 0.92f * pose.blink) * (1.0f - 0.22f * cross) * (1.0f - 0.35f * sh);
        float shameLookX = pose.lookX - 10.0f * sh;
        float shameLookY = pose.lookY + 10.0f * sh;

        if (pose.sleep >= 0.5f) {
            for (int i = 0; i < 2; i++) {
                float ex = FacePatterns::EYE_X[i];
                drawThickQuadBezier(
                    display,
                    toX(pose, ex - 20.0f), toFaceY(pose, 274.0f),
                    toX(pose, ex), toFaceY(pose, 282.0f),
                    toX(pose, ex + 20.0f), toFaceY(pose, 274.0f),
                    1, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
                );
            }
            return;
        }

        if (pose.zen >= 0.5f && pose.happy < 0.5f) {
            for (int i = 0; i < 2; i++) {
                float ex = FacePatterns::EYE_X[i];
                drawThickQuadBezier(
                    display,
                    toX(pose, ex - 22.0f), toFaceY(pose, 268.0f),
                    toX(pose, ex), toFaceY(pose, 290.0f),
                    toX(pose, ex + 22.0f), toFaceY(pose, 268.0f),
                    2, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
                );
            }
            return;
        }

        if (pose.happy >= 0.5f) {
            for (int i = 0; i < 2; i++) {
                float ex = FacePatterns::EYE_X[i] + pose.lookX * 0.4f;
                drawThickLine(
                    display,
                    toX(pose, ex - 22.0f), toFaceY(pose, 284.0f),
                    toX(pose, ex), toFaceY(pose, 256.0f),
                    2, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
                );
                drawThickLine(
                    display,
                    toX(pose, ex), toFaceY(pose, 256.0f),
                    toX(pose, ex + 22.0f), toFaceY(pose, 284.0f),
                    2, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
                );
            }
            return;
        }

        float scales[2] = {baseScale * pose.eyeScaleL, baseScale * pose.eyeScaleR};
        float rx = 22.0f * FacePatterns::SCALE_X * std::max(0.01f, pose.crtW);
        for (int i = 0; i < 2; i++) {
            float ry = 28.0f * FacePatterns::FACE_SCALE_Y
                * std::max(0.015f, pose.crtH)
                * std::max(0.06f, scales[i]);
            drawFilledEllipse(
                display,
                toX(pose, FacePatterns::EYE_X[i] + shameLookX),
                toFaceY(pose, 270.0f + shameLookY),
                rx, ry
            );
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rendu des sourcils de Linn confinés dans la bande jaune (y = 0..15).
    static void drawEyebrows(Adafruit_SSD1306& display, const FacePose& pose) {
        if (pose.happy >= 0.5f || pose.sleep >= 0.5f) return;

        float happy = std::max(0.0f, pose.mood);
        float cross = std::max(0.0f, -pose.mood);
        float sh = pose.shame;
        float baseY = FacePatterns::BROW_CY
            - 2.0f * happy
            + 2.5f * cross
            - 1.5f * sh
            + (pose.lookY * 0.12f)
            + (pose.bobY * 0.18f);

        float offsets[2] = {pose.browOffsetL, pose.browOffsetR};
        float extraAngles[2] = {pose.browAngleL, pose.browAngleR};
        float sides[2] = {-1.0f, 1.0f};

        for (int i = 0; i < 2; i++) {
            float side = sides[i];
            float cx = 300.0f + side * 48.0f + pose.lookX - 8.0f * sh;
            float cy = baseY + offsets[i] * 0.28f;
            float angle = side * (18.0f * pose.mood + 22.0f * sh) + extraAngles[i];
            drawEyebrow(display, pose, cx, cy, angle, side);
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rendu des traits de gêne sur les joues (/// ///) en zone bleue.
    static void drawShameBlush(Adafruit_SSD1306& display, const FacePose& pose) {
        if (pose.shame < 0.35f) return;

        for (int s = 0; s < 2; s++) {
            for (int i = 0; i < 3; i++) {
                float x0 = FacePatterns::BLUSH_X[s] + i * 12.0f;
                float y0 = 306.0f;
                drawThickLine(
                    display,
                    toX(pose, x0), toFaceY(pose, y0),
                    toX(pose, x0 - 6.0f), toFaceY(pose, y0 + 10.0f),
                    0, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
                );
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rendu de la bouche (ondulée, sourire/moue ou ouverte) en zone bleue.
    static void drawMouth(Adafruit_SSD1306& display, const FacePose& pose) {
        float sh = pose.shame;
        float smile = 326.0f + (pose.mood >= 0.0f ? 10.0f * pose.mood : 22.0f * pose.mood);

        if (pose.mouth >= 0.08f) {
            float topY = toFaceY(pose, 314.0f);
            float bottomY = std::min(62.0f, toFaceY(pose, 320.0f + 24.0f * pose.mouth));
            float halfW = (24.0f + 4.0f * pose.mouth) * FacePatterns::SCALE_X
                * std::max(0.01f, pose.crtW);
            float topDrop = (2.0f + 2.0f * pose.mouth) * FacePatterns::FACE_SCALE_Y;
            drawOpenMouth(
                display, toX(pose, 300.0f + pose.lookX * 0.15f), topY, halfW, topDrop, bottomY
            );
            return;
        }

        if (pose.wavyMouth >= 0.5f || sh > 0.5f) {
            float offsetX = -6.0f * sh;
            drawWavyMouth(display, pose, 300.0f + offsetX, 322.0f, 18.0f, 4.5f);
            return;
        }

        if (pose.sleep >= 0.5f) {
            drawThickQuadBezier(
                display,
                toX(pose, 286.0f), toFaceY(pose, 320.0f),
                toX(pose, 300.0f), toFaceY(pose, 326.0f),
                toX(pose, 314.0f), toFaceY(pose, 320.0f),
                1, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
            );
            return;
        }

        drawThickQuadBezier(
            display,
            toX(pose, 276.0f), toFaceY(pose, 318.0f),
            toX(pose, 300.0f), toFaceY(pose, smile - 10.0f * sh),
            toX(pose, 324.0f), toFaceY(pose, 318.0f),
            2, FacePatterns::BLUE_MIN_Y, FacePatterns::BLUE_MAX_Y
        );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rendu des indicateurs animés confinés en zone jaune (. . ., ?, z Z).
    static void drawOverlays(
        Adafruit_SSD1306& display,
        const FacePose& pose,
        Emotion emotion,
        float time
    ) {
        if (pose.crtH < 0.85f) return;

        if (emotion == Emotion::Thinking) {
            for (int i = 0; i < 3; i++) {
                float wave = sinf(time * 4.5f - i * 0.9f);
                int16_t r = (wave > 0.25f) ? 2 : 1;
                int16_t dy = (wave > 0.25f) ? -2 : 0;
                display.fillCircle(109 + i * 7, 8 + dy, r, SSD1306_WHITE);
            }
        } else if (emotion == Emotion::Confused) {
            int16_t dy = static_cast<int16_t>(roundf(sinf(time * 4.0f) * 1.0f));
            int16_t cx = 119;
            int16_t cy = 7 + dy;
            drawThickQuadBezier(
                display,
                cx - 3, cy - 3,
                cx, cy - 7,
                cx + 3, cy - 3,
                0, FacePatterns::YELLOW_MIN_Y, FacePatterns::YELLOW_MAX_Y
            );
            drawThickLine(
                display, cx + 3, cy - 3, cx, cy + 1, 0,
                FacePatterns::YELLOW_MIN_Y, FacePatterns::YELLOW_MAX_Y
            );
            drawThickLine(
                display, cx, cy + 1, cx, cy + 2, 0,
                FacePatterns::YELLOW_MIN_Y, FacePatterns::YELLOW_MAX_Y
            );
            display.fillCircle(cx, cy + 5, 1, SSD1306_WHITE);
        } else if (emotion == Emotion::Sleeping) {
            for (int i = 0; i < 2; i++) {
                float phase = fmodf(time * 0.45f + i * 0.5f, 1.0f);
                int16_t zx = 108 + static_cast<int16_t>(phase * 12.0f);
                int16_t zy = 11 - static_cast<int16_t>(phase * 10.0f);
                int16_t s = (phase > 0.5f) ? 4 : 3;
                display.drawLine(zx, zy, zx + s, zy, SSD1306_WHITE);
                display.drawLine(zx + s, zy, zx, zy + s, SSD1306_WHITE);
                display.drawLine(zx, zy + s, zx + s, zy + s, SSD1306_WHITE);
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Dessine le flash lumineux d'allumage CRT centré dans la zone bleue.
    static void drawCrtLine(Adafruit_SSD1306& display, const FacePose& pose) {
        if (pose.crtH >= 0.25f || pose.crtW <= 0.0f) return;

        int16_t halfW = static_cast<int16_t>(roundf(60.0f * pose.crtW));
        int16_t cy = (FacePatterns::BLUE_MIN_Y + FacePatterns::BLUE_MAX_Y) / 2;
        display.fillRect(64 - halfW, cy - 1, halfW * 2, 3, SSD1306_WHITE);
    }

public:
    ////////////////////////////////////////////////////////////////////////////
    // Dessine une frame complète du visage de Linn dans le framebuffer OLED.
    static void draw(
        Adafruit_SSD1306& display,
        const FacePose& pose,
        Emotion emotion,
        float time
    ) {
        display.clearDisplay();
        if (pose.crtH < 0.25f) {
            drawCrtLine(display, pose);
        } else {
            drawEyes(display, pose);
            drawEyebrows(display, pose);
            drawShameBlush(display, pose);
            drawMouth(display, pose);
            drawOverlays(display, pose, emotion, time);
        }
    }
};
