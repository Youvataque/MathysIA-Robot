#pragma  once

#include "ArduinoJson/Document/JsonDocument.hpp"
#include <ArduinoJson.h>
#include "WString.h"
#include "WebServer.h"
#include "controllers/BaseController.hpp"
#include "http_parser.h"
#include "services/SpeakerService.hpp"
#include <cstdint>

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP dédié à la lecture audio sur le haut-parleur de Linn.
class SpeakerController : public BaseController {
public :
    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerController avec le serveur HTTP et le service audio.
    SpeakerController(WebServer& srv, SpeakerService& speaker): BaseController(srv), _speaker(speaker) {}

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les routes protégées POST /playSound et POST /updateVolume.
    void registerRoutes() {
        protectedRoute(
            "/playSound",
            HTTP_POST, [this]() { handlePlaySound(); },
            [this]() { streamHandlePlaySound(); }
        );
        protectedRoute("/updateVolume", HTTP_POST, [this]() {handleUpdateVolume();});
    }

private:
    SpeakerService& _speaker;
    uint16_t _code = 200;
    bool _needToJump = false;
    int16_t _buffer[719];

    ////////////////////////////////////////////////////////////////////////////
    // Renvoie la réponse HTTP JSON finale selon le statut _code du flux audio.
    void handlePlaySound() {
        sendJsonMessage(_code, _code != 200 ? "Error while playing audio." : "Audio played successfully.");
    }

    ////////////////////////////////////////////////////////////////////////////
    // Traite chaque étape du flux HTTP brut (RAW_START, WRITE, ABORTED, END)
    // et pousse les échantillons convertis vers SpeakerService.
    void streamHandlePlaySound() {
        HTTPRaw& raw = _srv.raw();

        switch (raw.status) {
            case HTTPRawStatus::RAW_START:
                _code = 200;
                _needToJump = true;
                return ;
            case HTTPRawStatus::RAW_WRITE:
            {
                size_t size = convertOctetToSound(raw.buf, raw.currentSize);
                _speaker.playSound(_buffer, size / 2);
                return ;
            }
            case HTTPRawStatus::RAW_ABORTED:
                _code = 400;
                return ;
            case HTTPRawStatus::RAW_END:
                return ;
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Saute l'en-tête WAV de 44 octets au premier paquet puis recolle les
    // octets little-endian en échantillons int16_t dans _buffer.
    size_t convertOctetToSound(uint8_t *octets, size_t size) {
        if (_needToJump) {
            _needToJump = false;
            octets = &octets[44];
            size -= 44;
        }

        for (size_t x = 0; x < size / 2; x++) {
            _buffer[x] = static_cast<int16_t>(octets[2 * x + 1] << 8 | octets[2 * x]);
        }

        return size;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Traite la requête POST /updateVolume pour modifier le volume du HP.
    void handleUpdateVolume() {
        JsonDocument doc;
        if (!parseJsonBody(doc) || !checkRequiredField<float>(doc, "volume")) {
            return ;
        }

        float volumeValue = doc["volume"].as<float>();
        if (_speaker.setVolumeTo(volumeValue)) {
            sendJsonMessage(200, "Volume updated.");
        } else {
            sendJsonMessage(400, "Volume must be between 0.0 and 1.0, received: " + static_cast<String>(volumeValue));
        }
    }
};
