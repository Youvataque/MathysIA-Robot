#include "WebServer.h"
#include "http_parser.h"
class HealthController {
public:

  static void registerRoutes(WebServer& srv) {
      srv.on("/health", HTTP_GET, [&srv]() { handleHealth(srv); });
  }

private:
    static void handleHealth(WebServer& srv) {
        srv.send(200, "text/plain", "everything is up !");
    }
};
