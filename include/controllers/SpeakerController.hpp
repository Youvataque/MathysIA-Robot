#pragma  once

#include <ArduinoJson.h>
#include "WString.h"
#include "WebServer.h"
#include "controllers/BaseController.hpp"
#include "http_parser.h"
#include "services/primitive/SpeakerService.hpp"
#include <cstddef>
#include <cstdint>
#include "micro_wav/wav_decoder.h"

////////////////////////////////////////////////////////////////////////////////
// Contrôleur HTTP dédié à la lecture audio sur le haut-parleur de Linn.
class SpeakerController : public BaseController {
public :
    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerController avec le serveur HTTP et le service audio.
    SpeakerController(WebServer& srv, SpeakerService& speaker):
        BaseController(srv),
        _speaker(speaker),
        _decoder() {}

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
    micro_wav::WAVDecoder _decoder;

    uint16_t _code = 200;

    ////////////////////////////////////////////////////////////////////////////
    // Renvoie la réponse HTTP JSON finale selon le statut _code du flux audio.
    void handlePlaySound() {
        sendJsonMessage(_code, _code != 200 ? "Error while playing audio." : "Audio played successfully.");
    }

    ////////////////////////////////////////////////////////////////////////////
    // Traite chaque étape du flux HTTP brut (RAW_START, WRITE, ABORTED, END)
    // et délègue le décodage WAV des paquets à decodeAndPlaySound().
    void streamHandlePlaySound() {
        HTTPRaw& raw = _srv.raw();

        switch (raw.status) {
            case HTTPRawStatus::RAW_START:
                _code = 200;
                _decoder.reset();
                return ;
            case HTTPRawStatus::RAW_WRITE:
                if (_code == 400) return ;
                decodeAndPlaySound(raw);
                return ;
            case HTTPRawStatus::RAW_ABORTED:
                _code = 400;
                return ;
            case HTTPRawStatus::RAW_END:
                return ;
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Décode un paquet WAV en streaming, valide le format 16 kHz mono 16-bit
    // et envoie les échantillons PCM décodés vers SpeakerService.
    void decodeAndPlaySound(HTTPRaw& raw) {
        int16_t buffer[256];
        size_t bufferSize;
        size_t consumedBytes;
        size_t totalconsumedBytes = 0;

        while (totalconsumedBytes < raw.currentSize) {
            micro_wav::WAVDecoderResult result = _decoder.decode(
                &raw.buf[totalconsumedBytes],
                raw.currentSize - totalconsumedBytes,
                reinterpret_cast<uint8_t*>(buffer),
                sizeof(buffer),
                consumedBytes,
                bufferSize
            );
            totalconsumedBytes += consumedBytes;

            if (result == micro_wav::WAV_DECODER_HEADER_READY) {
                if (_decoder.get_sample_rate() != 16000 ||
                    _decoder.get_channels() != 1 ||
                    _decoder.get_bits_per_sample() != 16
                ) {
                    _code = 400;
                    return ;
                }
            }

            if (result < 0) {
                _code = 400;
                return ;
            }

            if (result == micro_wav::WAV_DECODER_END_OF_STREAM || consumedBytes == 0)
                return ;

            if (result == micro_wav::WAV_DECODER_SUCCESS) {
                _speaker.playSound(buffer, bufferSize);
            }
        }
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
