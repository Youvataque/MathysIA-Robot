#pragma once

#include "config/Secrets.hpp"
#include <Arduino.h>
#include <WebSocketsClient.h>
#include <cstddef>
#include <cstdint>

////////////////////////////////////////////////////////////////////////////////
// Service primitif encapsulant un client WebSocket (connexion, boucle réseau,
// déconnexion et dispatch des événements WStype_t).
class WsService {
private:

    WebSocketsClient& _wsClient;
    bool _isActive = false;

    ////////////////////////////////////////////////////////////////////////////
    // Dispatch les événements WebSocket reçus selon leur type WStype_t.
    void handleEvent(WStype_t type, uint8_t *payload, size_t size) {
        switch (type) {
            case WStype_ERROR:
                Serial.println("Error in websocket");
                break;
            case WStype_DISCONNECTED:
                Serial.println("Websocket disconnected");
                onDisconnected();
                break;
            case WStype_CONNECTED:
                Serial.println("Websocket connected");
                onConnected();
                break;
            case WStype_TEXT:
                onTextReceived(
                    reinterpret_cast<char*>(payload),
                    size
                );
                break;
            case WStype_BIN:
                onBinReceived(payload, size);
                break;
            default:
                break;
        }
    }

public:
    ////////////////////////////////////////////////////////////////////////////
    // Destructeur virtuel par défaut pour permettre l'héritage polymorphe.
    virtual ~WsService() = default;

    ////////////////////////////////////////////////////////////////////////////
    // Fait tourner la pompe réseau WebSocket tant que la session est active.
    void loop() {
        if (!_isActive) return ;
        _wsClient.loop();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Active la session WebSocket pour lancer la connexion au prochain loop().
    void connect() {
        _isActive = true;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Indique si la session WebSocket est activée (connectée ou en connexion).
    bool isActive() const {
        return _isActive;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Indique si la connexion WebSocket est actuellement établie.
    bool isConnected() {
        return _wsClient.isConnected();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Désactive la session et ferme proprement la connexion WebSocket.
    void disconnect() {
        _isActive = false;
        _wsClient.disconnect();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Envoie une trame binaire sur le WebSocket si actif et connecté.
    void sendBin(const uint8_t *payload, size_t size) {
          if (!_isActive||!isConnected()) return;

          _wsClient.sendBIN(
              payload,
              size
          );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Envoie une trame texte sur le WebSocket si actif et connecté.
    void sendText(const char* message, size_t size) {
        if (!_isActive ||!isConnected()) return;

        _wsClient.sendTXT(
            message,
            size
        );
    }

protected:

    ////////////////////////////////////////////////////////////////////////////
    // Initialise WsService avec une référence vers WebSocketsClient.
    WsService(WebSocketsClient& wsClient): _wsClient(wsClient) {}

    ////////////////////////////////////////////////////////////////////////////
    // Configure la cible WebSocket authentifiée (host:port/path) et branche
    // le gestionnaire d'événements interne sans activer la session.
    void begin(const char* host, uint16_t port, const char* path) {
        _wsClient.begin(
            host,
            port,
            String(path) +  websocketKey,
            ""
        );

        _wsClient.onEvent([this](WStype_t type, uint8_t *payload, size_t size) {
            handleEvent(type, payload, size);
        });
    }

    ////////////////////////////////////////////////////////////////////////////
    // Hook appelé à la réception d'une trame texte (à redéfinir dans la fille).
    virtual void onTextReceived(const char* message, size_t size) {}

    ////////////////////////////////////////////////////////////////////////////
    // Hook appelé à la réception d'une trame binaire (à redéfinir en fille).
    virtual void onBinReceived(const uint8_t *payload, size_t size) {}

    ////////////////////////////////////////////////////////////////////////////
    // Hook appelé lors de l'ouverture du WebSocket (à redéfinir en fille).
    virtual void onConnected() {}

    ////////////////////////////////////////////////////////////////////////////
    // Hook appelé lors de la fermeture du WebSocket (à redéfinir en fille).
    virtual void onDisconnected() {}

};
