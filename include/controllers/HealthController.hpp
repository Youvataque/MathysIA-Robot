#pragma once

#include <WebServer.h>
#include "controllers/BaseController.hpp"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP de diagnostic exposant l'état de santé du robot.
class HealthController: public BaseController {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Enregistre la route publique GET /health sur le serveur web.
    static void registerRoutes(WebServer& srv) {
        openRoute(srv, "/health", HTTP_GET, [&srv]() { handleHealth(srv); });
    }

private:
    ////////////////////////////////////////////////////////////////////////////
    // Répond 200 JSON pour confirmer que le serveur HTTP est opérationnel.
    static void handleHealth(WebServer& srv) {
        sendJsonMessage(srv, 200, "Everything is up !");
    }
};
