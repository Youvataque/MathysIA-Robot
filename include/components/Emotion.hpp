#pragma once
#include <cstdint>
#include "FaceBitmaps.hpp"

enum class Emotion {Neutral, Happy, Angry, Ashamed};

struct EmotionItem {
    const char* name;
    Emotion value;
    const uint8_t* bitmap;
};

constexpr EmotionItem EMOTIONS[] = {
    {"neutral", Emotion::Neutral, FaceBitmaps::NEUTRAL},
    {"happy", Emotion::Happy, FaceBitmaps::HAPPY},
    {"angry", Emotion::Angry, FaceBitmaps::ANGRY},
    {"ashamed", Emotion::Ashamed, FaceBitmaps::ASHAMED}
};
