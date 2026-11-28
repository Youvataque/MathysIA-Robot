#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>
#include "assets/Emotion.hpp"
#include "controllers/BaseController.hpp"
#include "services/FaceService.hpp"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP dédié au visage de Linn (liste et changement d'émotions).
class FaceController: public BaseController {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les routes protégées GET /emotionsList et POST /setEmotion.
    static void registerRoutes(WebServer& srv, FaceService& face) {
        protectedRoute(srv, "/emotionsList", HTTP_GET, [&srv]() { handleEmotionList(srv); });
        protectedRoute(srv, "/setEmotion", HTTP_POST, [&srv, &face]() { handleSetEmotion(srv, face); });
    }

private:
    ////////////////////////////////////////////////////////////////////////////
    // Renvoie en JSON la liste des noms d'émotions disponibles dans EMOTIONS.
    static void handleEmotionList(WebServer& srv) {
        JsonDocument doc;
        JsonArray list = doc["emotions"].to<JsonArray>();

        for (const auto& item : EMOTIONS) {
            list.add(item.name);
        }

        String output;
        serializeJson(doc, output);
        srv.send(200, "application/json", output);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Parse le body JSON {"emotion": "..."} et applique l'émotion demandée.
    // Renvoie 400 si le payload est invalide ou si l'émotion n'existe pas.
    static void handleSetEmotion(WebServer& srv, FaceService& face) {
        if (!srv.hasArg("plain")) {
            sendJsonMessage(srv, 400, "No arguments !");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, srv.arg("plain"))) {
            sendJsonMessage(srv, 400, "Invalid argument !");
            return;
        }

        if (!doc["emotion"].is<String>()) {
            sendJsonMessage(srv, 400, "Invalid argument type !");
            return;
        }

        String emotion = doc["emotion"].as<String>();
        if (face.setEmotion(emotion)) {
            sendJsonMessage(srv, 200, "Emotion is set.");
        } else {
            sendJsonMessage(srv, 400, "No emotion found for : " + emotion);
        }
    }
};
