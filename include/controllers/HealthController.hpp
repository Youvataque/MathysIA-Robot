#pragma once

#include <WebServer.h>
#include "controllers/BaseController.hpp"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP de diagnostic exposant l'état de santé du robot.
class HealthController: public BaseController {
public:
    ////////////////////////////////////////////////////////////////////////////
    // Initialise HealthController avec la référence vers le serveur HTTP.
    HealthController(WebServer& srv): BaseController(srv) {}

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre la route publique GET /health sur le serveur web.
    void registerRoutes() {
        openRoute("/health", HTTP_GET, [this]() { handleHealth(); });
    }

private:
    ////////////////////////////////////////////////////////////////////////////
    // Répond 200 JSON pour confirmer que le serveur HTTP est opérationnel.
    void handleHealth() {
        sendJsonMessage(200, "Everything is up !");
    }
};
