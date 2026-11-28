#pragma once

#include "WebServer.h"
#include "BaseController.hpp"

class HealthController: public BaseController {
public:

  static void registerRoutes(WebServer& srv) {
      openRoute(srv, "/health", HTTP_GET, [&srv]() { handleHealth(srv); });
  }

private:
    static void handleHealth(WebServer& srv) {
        sendJsonMessage(srv, 200, "Everything is up !");
    }
};
