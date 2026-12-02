#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>
#include "ArduinoJson/Document/JsonDocument.hpp"
#include "assets/Emotion.hpp"
#include "controllers/BaseController.hpp"
#include "services/FaceService.hpp"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP dédié au visage de Linn (liste et changement d'émotions).
class FaceController: public BaseController {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Initialise FaceController avec le serveur HTTP et le service du visage.
    FaceController(WebServer& srv, FaceService& face): BaseController(srv), _face(face) {};

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les routes protégées GET /emotionsList et POST /setEmotion.
    void registerRoutes() {
        protectedRoute("/emotionsList", HTTP_GET, [this]() { handleEmotionList(); });
        protectedRoute("/setEmotion", HTTP_POST, [this]() { handleSetEmotion(); });
    }

private:
    FaceService& _face;

    ////////////////////////////////////////////////////////////////////////////
    // Renvoie en JSON la liste des noms d'émotions disponibles dans EMOTIONS.
    void handleEmotionList() {
        JsonDocument doc;
        JsonArray list = doc["emotions"].to<JsonArray>();

        for (const auto& item : EMOTIONS) {
            list.add(item.name);
        }

        String output;
        serializeJson(doc, output);
        _srv.send(200, "application/json", output);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Parse le body JSON {"emotion": "..."} et applique l'émotion demandée.
    // Renvoie 400 si le payload est invalide ou si l'émotion n'existe pas.
    void handleSetEmotion() {
        JsonDocument doc;
        if (!parseJsonBody(doc) || !checkRequiredField<String>(doc, "emotion")) {
            return ;
        }

        String emotion = doc["emotion"].as<String>();
        if (_face.setEmotion(emotion)) {
            sendJsonMessage(200, "Emotion is set.");
        } else {
            sendJsonMessage(400, "No emotion found for : " + emotion);
        }
    }
};
