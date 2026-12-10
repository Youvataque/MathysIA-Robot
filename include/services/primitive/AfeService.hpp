#pragma once

#include <Arduino.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "esp_afe_config.h"
#include "esp_afe_sr_models.h"
#include "esp_err.h"

////////////////////////////////////////////////////////////////////////////////
// Service encapsulant ESP-AFE (annulation d'écho AEC et suppression de bruit
// NS WebRTC) en entrée 2 canaux entrelacés [Mic, Ref] à 16 kHz 16-bit.
class AfeService {
private:
    const esp_afe_sr_iface_t *_afeHandle = nullptr;
    esp_afe_sr_data_t *_afeData = nullptr;

public:
    ////////////////////////////////////////////////////////////////////////////
    // Configure et initialise l'instance ESP-AFE en PSRAM (VoIP haute perf).
    // Retourne true si l'initialisation réussit, false sinon.
    bool begin() {
        if (_afeData != nullptr) return true;

        afe_config_t *config = afe_config_init(
            "MR",
            nullptr,
            AFE_TYPE_VC,
            AFE_MODE_HIGH_PERF
        );
        if (config == nullptr) return false;

        config->aec_init = true;
        config->aec_mode = AEC_MODE_VOIP_HIGH_PERF;
        config->aec_filter_length = 5;
        config->aec_nlp_level = AEC_NLP_LEVEL_VERYAGGR;
        config->ns_init = true;
        config->afe_ns_mode = AFE_NS_MODE_WEBRTC;
        config->ns_model_name = nullptr;
        config->vad_init = false;
        config->wakenet_init = false;
        config->se_init = false;
        config->agc_init = false;
        config->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;
        config->afe_perferred_core = 1;
        config->afe_perferred_priority = 3;

        config = afe_config_check(config);

        _afeHandle = esp_afe_handle_from_config(config);
        if (_afeHandle != nullptr) {
            _afeData = _afeHandle->create_from_config(config);
        }

        afe_config_free(config);
        return _afeData != nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Pousse un bloc entrelacé [mic0, ref0, mic1, ref1, ...] dans ESP-AFE.
    void feed(const int16_t *interleaved) {
        if (_afeData == nullptr || interleaved == nullptr) return;

        _afeHandle->feed(_afeData, interleaved);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Attend et récupère un bloc audio nettoyé (1 canal) dans outBuffer.
    // Retourne le nombre d'échantillons copiés, ou 0 en cas d'erreur/timeout.
    size_t fetch(int16_t *outBuffer, size_t maxSamples) {
        if (_afeData == nullptr || outBuffer == nullptr || maxSamples == 0) {
            return 0;
        }

        afe_fetch_result_t *res = _afeHandle->fetch(_afeData);
        if (res == nullptr || res->ret_value != ESP_OK || res->data == nullptr || res->data_size <= 0) {
            return 0;
        }

        size_t sampleCount = static_cast<size_t>(res->data_size) / sizeof(int16_t);
        size_t toCopy = std::min(sampleCount, maxSamples);
        memcpy(outBuffer, res->data, toCopy * sizeof(int16_t));
        return toCopy;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Retourne la taille d'un bloc d'entrée (en échantillons par canal).
    size_t getFeedChunkSize() const {
        if (_afeData == nullptr) return 0;

        return static_cast<size_t>(_afeHandle->get_feed_chunksize(_afeData));
    }

    ////////////////////////////////////////////////////////////////////////////
    // Retourne la taille d'un bloc de sortie nettoyé (en échantillons mono).
    size_t getFetchChunkSize() const {
        if (_afeData == nullptr) return 0;

        return static_cast<size_t>(_afeHandle->get_fetch_chunksize(_afeData));
    }

    ////////////////////////////////////////////////////////////////////////////
    // Retourne le nombre de canaux attendus en entrée de feed() (2 pour "MR").
    size_t getFeedChannelNum() const {
        if (_afeData == nullptr) return 0;

        return static_cast<size_t>(_afeHandle->get_feed_channel_num(_afeData));
    }

    ////////////////////////////////////////////////////////////////////////////
    // Vide les tampons internes d'ESP-AFE (ex. réinitialisation de session).
    void reset() {
        if (_afeData == nullptr) return;

        _afeHandle->reset_buffer(_afeData);
    }

    ////////////////////////////////////////////////////////////////////////////
    // Affiche sur le port série le pipeline actif et les tailles de blocs.
    void printInfo() const {
        if (_afeData == nullptr) {
            Serial.println("[AFE] Non initialisé");
            return;
        }

        _afeHandle->print_pipeline(_afeData);
        Serial.printf(
            "[AFE] feed=%u samples x %u ch | fetch=%u samples\n",
            static_cast<unsigned>(getFeedChunkSize()),
            static_cast<unsigned>(getFeedChannelNum()),
            static_cast<unsigned>(getFetchChunkSize())
        );
    }
};
