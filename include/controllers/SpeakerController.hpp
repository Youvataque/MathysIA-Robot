#pragma  once

#include "WebServer.h"
#include "controllers/BaseController.hpp"
#include "http_parser.h"
#include "services/SpeakerService.hpp"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP dédié à la lecture audio sur le haut-parleur de Linn.
class SpeakerController : public BaseController {
public :
    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerController avec le serveur HTTP et le service audio.
    SpeakerController(WebServer& srv, SpeakerService& speaker): BaseController(srv), _speaker(speaker) {}

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre la route protégée POST /playSound sur le serveur web.
    void registerRoutes() {
        protectedRoute("/playSound", HTTP_POST, [this]() { handlePlaySound(); });
    }

private:
    SpeakerService& _speaker;

    ////////////////////////////////////////////////////////////////////////////
    // Traite la requête entrante de lecture audio sur le haut-parleur.
    void handlePlaySound() {

    }
};
