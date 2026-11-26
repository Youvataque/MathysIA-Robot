#pragma once

#include "HTTP_Method.h"
#include "Secrets.hpp"
#include "WebServer.h"
#include <cstddef>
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
                srv.send(401, "text/plain", "operation not permited !");
                return ;
            }
            handler();
        });
    }

    static void openRoute(WebServer& srv, const char* path, HTTPMethod method, WebServer::THandlerFunction handler) {
        srv.on(path, method, handler);
    }
};
