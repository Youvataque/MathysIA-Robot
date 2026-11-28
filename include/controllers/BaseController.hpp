#pragma once

#include <ArduinoJson.h>
#include "HTTP_Method.h"
#include "Secrets.hpp"
#include "WebServer.h"
#include <cstddef>
#include <cstdint>
#include <iterator>

class BaseController {
private:
    static bool isKeyValide(const String& apiKey) {
        for (size_t x = 0; x < std::size(apiKeys); x++) {
            if (apiKey == apiKeys[x].c_str()) return true;
        }
        return false;
    }
protected:
    static void protectedRoute(WebServer& srv, const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        srv.on(path, method, [&srv, handler]() {
            if (!isKeyValide(srv.header("X-API-Key"))) {
                sendJsonMessage(srv, 401, "Operation not permitted !");
                return ;
            }
            handler();
        });
    }

    static void openRoute(WebServer& srv, const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        srv.on(path, method, handler);
    }

public:
    static void sendJsonMessage(WebServer& srv, uint16_t code, const String& message) {
        JsonDocument doc;
        doc["message"] = message;
        String output;
        serializeJson(doc, output);
        srv.send(code, "application/json", output);
    }
};
