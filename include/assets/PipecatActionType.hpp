#pragma once

#include <cstring>

////////////////////////////////////////////////////////////////////////////////
// Types de messages JSON de contrôle envoyés par le serveur Pipecat vers Linn.
enum class PipecatActionType {
    STATE,
    TRANSCRIPT,
    CLEAR_AUDIO,
    HANGUP,
    IDLE_TIMEOUT,
    EMOTION
};

////////////////////////////////////////////////////////////////////////////////
// Associe le nom texte JSON et l'identifiant enum d'une action Pipecat.
struct PipecatActionItem {
    const char* name;
    PipecatActionType value;
};

constexpr PipecatActionItem actionItems[] = {
    {"state", PipecatActionType::STATE},
    {"transcript", PipecatActionType::TRANSCRIPT},
    {"clear_audio", PipecatActionType::CLEAR_AUDIO},
    {"hangup", PipecatActionType::HANGUP},
    {"idle_timeout", PipecatActionType::IDLE_TIMEOUT},
    {"emotion", PipecatActionType::EMOTION}
};

////////////////////////////////////////////////////////////////////////////////
// Convertit un nom d'action JSON en PipecatActionType (retourne true si trouvé,
// false si le nom est nul ou inconnu).
inline bool findPipecatActionType(const char* name, PipecatActionType& out) {
    if (name == nullptr) return false;

    for (const auto& item : actionItems) {
        if (strcmp(item.name, name) == 0) {
            out = item.value;
            return true;
        }
    }

    return false;
}
