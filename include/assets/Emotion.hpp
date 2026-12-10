#pragma once

#include <cstring>

////////////////////////////////////////////////////////////////////////////////
// Identifiants des émotions et animations faciales affichables par Linn.
enum class Emotion {
    Neutral,
    Happy,
    Content,
    Angry,
    Ashamed,
    Zen,
    Thinking,
    Confused,
    Listening,
    Speaking,
    Surprised,
    Sleeping
};

////////////////////////////////////////////////////////////////////////////////
// Associe le nom texte (API HTTP / WebSocket) à son identifiant d'enum Emotion.
struct EmotionItem {
    const char* name;
    Emotion value;
};

constexpr EmotionItem EMOTIONS[] = {
    {"neutral", Emotion::Neutral},
    {"happy", Emotion::Happy},
    {"content", Emotion::Content},
    {"angry", Emotion::Angry},
    {"ashamed", Emotion::Ashamed},
    {"zen", Emotion::Zen},
    {"thinking", Emotion::Thinking},
    {"confused", Emotion::Confused},
    {"listening", Emotion::Listening},
    {"speaking", Emotion::Speaking},
    {"surprised", Emotion::Surprised},
    {"sleeping", Emotion::Sleeping}
};

////////////////////////////////////////////////////////////////////////////////
// Convertit un nom d'émotion en identifiant Emotion (retourne true si trouvé,
// false si le nom est nul ou inconnu).
inline bool findEmotionItem(const char* name, Emotion& out) {
    if (name == nullptr) return false;

    for (const auto& item : EMOTIONS) {
        if (strcmp(item.name, name) == 0) {
            out = item.value;
            return true;
        }
    }

    return false;
}
