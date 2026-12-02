#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include "ArduinoJson/Document/JsonDocument.hpp"
#include "ArduinoJson/Json/JsonDeserializer.hpp"
#include "HTTP_Method.h"
#include "config/Secrets.hpp"

////////////////////////////////////////////////////////////////////////////////
// Classe mère des contrôleurs HTTP : gère le routage, l'authentification
// par clé API et l'envoi uniforme des réponses JSON.
class BaseController {
private:
    ////////////////////////////////////////////////////////////////////////////
    // Vérifie si la clé API fournie correspond à une clé autorisée.
    bool isKeyValid(const String& apiKey) {
        for (size_t x = 0; x < std::size(apiKeys); x++) {
            if (apiKey == apiKeys[x].c_str()) return true;
        }
        return false;
    }

protected:
    WebServer& _srv;

    ////////////////////////////////////////////////////////////////////////////
    // Initialise le contrôleur de base avec la référence vers le serveur HTTP.
    BaseController(WebServer& srv): _srv(srv) {};

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une route protégée par le header X-API-Key.
    // Renvoie automatiquement une erreur 401 JSON si la clé est invalide.
    void protectedRoute(const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        _srv.on(path, method, [this, handler]() {
            if (!isKeyValid(_srv.header("X-API-Key"))) {
                sendJsonMessage(401, "Operation not permitted !");
                return;
            }
            handler();
        });
    }

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une route streamée protégée (handler final + callback de flux).
    // Ignore les paquets si la clé X-API-Key est invalide et renvoie 401 à la fin.
    void protectedRoute(const char* path, HTTPMethod method, WebServer::THandlerFunction handler, WebServer::THandlerFunction streamHandler) {
        _srv.on(path, method, [this, handler]() {
            if (!isKeyValid(_srv.header("X-API-Key"))) {
                sendJsonMessage(401, "Operation not permitted !");
                return ;
            }

            handler();
        }, [this, streamHandler]() {
            if (!isKeyValid(_srv.header("X-API-Key"))) {
                return ;
            }

            streamHandler();
        });
    }

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une route HTTP publique sans vérification de clé API.
    void openRoute(const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        _srv.on(path, method, handler);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Envoie une réponse HTTP JSON normalisée au format {"message": "..."}.
    void sendJsonMessage(uint16_t code, const String& message) {
        JsonDocument doc;
        doc["message"] = message;
        String output;
        serializeJson(doc, output);
        _srv.send(code, "application/json", output);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Parse le corps JSON brut ("plain") de la requête HTTP dans doc.
    // Envoie une erreur 400 et retourne false si absent ou invalide.
    bool parseJsonBody(JsonDocument& doc) {
        if (!_srv.hasArg("plain")) {
            sendJsonMessage(400, "Required argument not provided !");
            return false;
        }

        if (deserializeJson(doc, _srv.arg("plain"))) {
            sendJsonMessage(400, "Bad argument provided !");
            return false;
        }

        return true;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vérifie qu'une clé du document JSON correspond au type attendu T.
    // Envoie une erreur 400 et retourne false si le type est invalide.
    template <typename T>
    bool checkRequiredField(JsonDocument& doc, const String key) {
        if (!doc[key].is<T>()) {
            sendJsonMessage(400, "Bad argument type !");
            return false;
        }

        return true;
    }
};
