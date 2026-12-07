#pragma once
#include <WebServer.h>
#include <iterator>
#include "assets/Emotion.hpp"
#include "controllers/FaceController.hpp"
#include "controllers/HealthController.hpp"
#include "controllers/SpeakerController.hpp"
#include "services/primitive/FaceService.hpp"
#include "services/primitive/SpeakerService.hpp"

////////////////////////////////////////////////////////////////////////////////
// Service HTTP enregistrant les contrôleurs, le 404 et démarrant le serveur.
class WebServerService {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les routes, le handler 404 et les headers collectés,
    // puis démarre le serveur HTTP.
    static void begin(
        WebServer& srv,
        HealthController& healthController,
        FaceController& faceController,
        SpeakerController& speakerController
    ) {
        const char* headerKeys[] = {"X-API-Key", "Authorization"};

        healthController.registerRoutes();
        faceController.registerRoutes();
        speakerController.registerRoutes();

        srv.onNotFound([&srv]() {
            srv.send(404, "application/json", R"({"message":"Route not found."})");
        });

        srv.collectHeaders(headerKeys, std::size(headerKeys));
        srv.begin();
    }
};
