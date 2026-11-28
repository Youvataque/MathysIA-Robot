#pragma once

#include "WebServer.h"
#include "ArduinoJson.h"
#include "components/Emotion.hpp"
#include "components/Face.hpp"
#include "controllers/BaseController.hpp"

class FaceController: public BaseController {
public:
    static void registerRoutes(WebServer& srv, Face& face) {
        protectedRoute(srv, "/emotionsList", HTTP_GET, [&srv]() { handleEmotionList(srv); });
        protectedRoute(srv, "/setEmotion", HTTP_POST, [&srv, &face]() { handleSetEmotion(srv, face); });
    }
private:
    static void handleEmotionList(WebServer& srv) {
        JsonDocument doc;
        JsonArray list = doc["emotions"].to<JsonArray>();

        for (const auto& item: EMOTIONS) {
            list.add(item.name);
        }

        String output;
        serializeJson(doc, output);
        srv.send(200, "application/json", output);
    }

    static void handleSetEmotion(WebServer& srv, Face& face) {
        if (!srv.hasArg("plain")) {
            sendJsonMessage(srv, 400, "No arguments !");
            return ;
        }

        JsonDocument doc;
        if (deserializeJson(doc, srv.arg("plain"))) {
            sendJsonMessage(srv, 400, "Invalid argument !");
            return ;
        }

        if (!doc["emotion"].is<String>()) {
            sendJsonMessage(srv, 400, "Invalid argument type !");
            return ;
        }

        String emotion = doc["emotion"].as<String>();
        if (face.setEmotion(emotion)) {
            sendJsonMessage(srv, 200, "Emotion is set.");
        } else {
            sendJsonMessage(srv, 400, "No emotion found for : " + emotion);
        }
    }
};
