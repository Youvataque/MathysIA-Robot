#include "WebServer.h"
#include "http_parser.h"
#include "BaseController.hpp"

class HealthController: public BaseController {
public:

  static void registerRoutes(WebServer& srv) {
      openRoute(srv, "/health", HTTP_GET, [&srv]() { handleHealth(srv); });
      protectedRoute(srv, "/health2", HTTP_GET, [&srv]() { handleHealth(srv); });
  }

private:
    static void handleHealth(WebServer& srv) {
        srv.send(200, "text/plain", "everything is up !");
    }
};
