#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include "ArduinoJson/Document/JsonDocument.hpp"
#include "ArduinoJson/Json/JsonDeserializer.hpp"
#include "config/Secrets.hpp"

////////////////////////////////////////////////////////////////////////////////
// Classe mère des contrôleurs HTTP : gère le routage, l'authentification
// par clé API et l'envoi uniforme des réponses JSON.
class BaseController {
private:

    ////////////////////////////////////////////////////////////////////////////
    // Vérifie si la clé API fournie correspond à une clé autorisée.
    static bool isKeyValid(const String& apiKey) {
        for (size_t x = 0; x < std::size(apiKeys); x++) {
            if (apiKey == apiKeys[x].c_str()) return true;
        }
        return false;
    }

protected:

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une route protégée par le header X-API-Key.
    // Renvoie automatiquement une erreur 401 JSON si la clé est invalide.
    static void protectedRoute(WebServer& srv, const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        srv.on(path, method, [&srv, handler]() {
            if (!isKeyValid(srv.header("X-API-Key"))) {
                sendJsonMessage(srv, 401, "Operation not permitted !");
                return;
            }
            handler();
        });
    }

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre une route HTTP publique sans vérification de clé API.
    static void openRoute(WebServer& srv, const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        srv.on(path, method, handler);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Envoie une réponse HTTP JSON normalisée au format {"message": "..."}.
    static void sendJsonMessage(WebServer& srv, uint16_t code, const String& message) {
        JsonDocument doc;
        doc["message"] = message;
        String output;
        serializeJson(doc, output);
        srv.send(code, "application/json", output);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Parse le corps JSON brut ("plain") de la requête HTTP dans doc.
    // Envoie une erreur 400 et retourne false si absent ou invalide.
    static bool parseJsonBody(WebServer& srv, JsonDocument& doc) {
        if (!srv.hasArg("plain")) {
            sendJsonMessage(srv, 400, "Required argument not provided !");
            return false;
        }

        if (deserializeJson(doc, srv.arg("plain"))) {
            sendJsonMessage(srv, 400, "Bad argument provided !");
            return false;
        }

        return true;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vérifie qu'une clé du document JSON correspond au type attendu T.
    // Envoie une erreur 400 et retourne false si le type est invalide.
    template <typename T>
    static bool checkRequiredField(WebServer& srv, JsonDocument& doc, const String key) {
        if (!doc[key].is<T>()) {
            sendJsonMessage(srv, 400, "Bad argument type !");
            return false;
        }

        return true;
    }
};
