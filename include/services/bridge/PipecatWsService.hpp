#pragma once

#include "assets/Emotion.hpp"
#include "assets/PipecatActionType.hpp"
#include "services/primitive/FaceService.hpp"
#include "services/primitive/WsService.hpp"
#include "workers/SpeakerWorker.hpp"
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <cstdint>


////////////////////////////////////////////////////////////////////////////////
// Service métier WebSocket dédié au protocole Pipecat (réception PCM audio
// vers SpeakerWorker et dispatch des messages JSON de contrôle).
class PipecatWsService: public WsService {
private:

    SpeakerWorker& _speaker;
    FaceService& _face;

public:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise PipecatWsService avec le client WebSocket, Speaker et Face.
    PipecatWsService(
        WebSocketsClient& wsClient,
        SpeakerWorker& speaker,
        FaceService& face
    ): WsService(wsClient), _speaker(speaker), _face(face) {}

    ////////////////////////////////////////////////////////////////////////////
    // Ouvre la session WebSocket vers le serveur Pipecat local (port 7863).
    void begin() {
        WsService::begin(
            "192.168.1.207",
            7863,
            "/ws-robot/"
        );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Rallume immédiatement l'écran et active la connexion WebSocket Pipecat.
    void connect() {
        _face.wakeUp(false);
        WsService::connect();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Réveille le visage en mode neutre et bloque l'extinction pendant l'appel.
    void onConnected() override {
        _face.wakeUp(true);
        _face.setDefaultEmotion(Emotion::Neutral, 0);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Passe le visage en veille, lance le timer d'extinction (10 min) et coupe
    // la session WebSocket pour repasser automatiquement en écoute wakeword.
    void onDisconnected() override {
        _face.setDefaultEmotion(Emotion::Sleeping, FaceService::DEFAULT_REVERT_DELAY_MS);
        _face.startIdlePowerOff();
        WsService::disconnect();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Convertit les trames binaires PCM 16-bit reçues de Pipecat et les pousse
    // dans la file du haut-parleur.
    void onBinReceived(const uint8_t *payload, size_t size) override {
        _speaker.playSound(reinterpret_cast<const int16_t *>(payload), size / 2);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Parse les messages JSON de contrôle Pipecat et exécute l'action associée
    // (clear_audio, hangup, idle_timeout, emotion, etc.).
    void onTextReceived(const char *message, size_t size) override {
        JsonDocument doc;

        if (deserializeJson(doc, message, size)) return ;
        PipecatActionType type;

        if (!findPipecatActionType(doc["type"].as<const char*>(), type)) return ;

        switch (type) {
            case PipecatActionType::STATE:
                break;
            case PipecatActionType::TRANSCRIPT:
                break;
            case PipecatActionType::CLEAR_AUDIO:
                _speaker.clearAudio();
                break;
            case PipecatActionType::HANGUP:
                break;
            case PipecatActionType::IDLE_TIMEOUT:
                disconnect();
                break;
            case PipecatActionType::EMOTION:
                {
                    Emotion emotion;
                    if (!findEmotionItem(doc["name"].as<const char*>(), emotion)) break;
                    _face.setEmotion(emotion);
                }
                break;
        }
    }
};
