#pragma once
#include <WebServer.h>
#include <iterator>
#include "assets/Emotion.hpp"
#include "controllers/BaseController.hpp"
#include "controllers/FaceController.hpp"
#include "controllers/HealthController.hpp"
#include "services/FaceService.hpp"

////////////////////////////////////////////////////////////////////////////////
// Service HTTP enregistrant les contrôleurs, le 404 et démarrant le serveur.
class WebServerService {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les routes, le handler 404 et les headers collectés,
    // puis démarre le serveur HTTP.
    static void begin(WebServer& srv, FaceService& face) {
        const char* headerKeys[] = {"X-API-Key", "Authorization"};

        HealthController::registerRoutes(srv);
        FaceController::registerRoutes(srv, face);

        srv.onNotFound([&srv, &face]() {
            face.setEmotion(Emotion::Angry);
            BaseController::sendJsonMessage(srv, 404, "Nothing here");
        });

        srv.collectHeaders(headerKeys, std::size(headerKeys));
        srv.begin();
    }
};
