#pragma once

#include <Arduino.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <esp_heap_caps.h>
#include <frontend.h>
#include <frontend_util.h>
#include "assets/WakeWordModel.hpp"
#include "tensorflow/lite/micro/micro_allocator.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_resource_variable.h"
#include "tensorflow/lite/schema/schema_generated.h"

////////////////////////////////////////////////////////////////////////////////
// Service d'inférence locale microWakeWord v2 (esp-micro-speech-features +
// TFLite Micro / ESP-NN en PSRAM) détectant le mot de réveil "ok linn".
class WakeWordService {
private:
    static constexpr int SAMPLE_RATE = 16000;
    static constexpr size_t NUM_CHANNELS = 40;
    static constexpr size_t STRIDE = 3;
    static constexpr size_t TENSOR_ARENA_SIZE = 64 * 1024;
    static constexpr int MAX_RESOURCE_VARS = 20;

    FrontendState _frontendState{};
    tflite::MicroMutableOpResolver<13> _resolver{};
    tflite::MicroInterpreter *_interpreter = nullptr;
    TfLiteTensor *_inputTensor = nullptr;
    TfLiteTensor *_outputTensor = nullptr;

    size_t _sliceIndex = 0;
    float _probWindow[WakeWordModel::SLIDING_WINDOW_SIZE]{};
    size_t _probIndex = 0;
    size_t _probCount = 0;
    bool _initialized = false;

    ////////////////////////////////////////////////////////////////////////////
    // Enregistre les 13 opérateurs TFLite utilisés par le modèle ok_linn.
    void registerOps() {
        _resolver.AddCallOnce();
        _resolver.AddVarHandle();
        _resolver.AddReadVariable();
        _resolver.AddAssignVariable();
        _resolver.AddConcatenation();
        _resolver.AddConv2D();
        _resolver.AddDepthwiseConv2D();
        _resolver.AddFullyConnected();
        _resolver.AddLogistic();
        _resolver.AddReshape();
        _resolver.AddStridedSlice();
        _resolver.AddSplitV();
        _resolver.AddQuantize();
    }

    ////////////////////////////////////////////////////////////////////////////
    // Quantifie une tranche de 40 bandes Mel (uint16) en int8 dans l'entrée.
    void writeSliceToInput(const uint16_t *values, size_t sliceIdx) {
        int8_t *dst = _inputTensor->data.int8 + sliceIdx * NUM_CHANNELS;
        for (size_t i = 0; i < NUM_CHANNELS; i++) {
            int32_t scaled = (static_cast<int32_t>(values[i]) * 256 + 333) / 666 - 128;
            dst[i] = static_cast<int8_t>(std::clamp<int32_t>(scaled, -128, 127));
        }
    }

    ////////////////////////////////////////////////////////////////////////////
    // Empile un score [0..1] dans la fenêtre glissante et teste le seuil.
    bool pushProbability(float prob) {
        _probWindow[_probIndex] = prob;
        _probIndex = (_probIndex + 1) % WakeWordModel::SLIDING_WINDOW_SIZE;
        if (_probCount < WakeWordModel::SLIDING_WINDOW_SIZE) {
            _probCount++;
            return false;
        }

        float sum = 0.0f;
        for (float p : _probWindow) sum += p;
        return (sum / WakeWordModel::SLIDING_WINDOW_SIZE) >= WakeWordModel::PROBABILITY_CUTOFF;
    }

public:
    ////////////////////////////////////////////////////////////////////////////
    // Initialise le frontend Mel (30ms/10ms/40ch) et l'interpréteur en PSRAM.
    bool begin() {
        if (_initialized) return true;

        FrontendConfig cfg{};
        FrontendFillConfigWithDefaults(&cfg);
        cfg.window.size_ms = 30;
        cfg.filterbank.num_channels = NUM_CHANNELS;
        cfg.pcan_gain_control.enable_pcan = 1;
        if (!FrontendPopulateState(&cfg, &_frontendState, SAMPLE_RATE)) return false;

        registerOps();

        const tflite::Model *model = tflite::GetModel(WakeWordModel::DATA);
        uint8_t *arena = static_cast<uint8_t *>(
            heap_caps_aligned_alloc(16, TENSOR_ARENA_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
        );
        if (model == nullptr || arena == nullptr) return false;

        auto *allocator = tflite::MicroAllocator::Create(arena, TENSOR_ARENA_SIZE);
        auto *vars = tflite::MicroResourceVariables::Create(allocator, MAX_RESOURCE_VARS);
        _interpreter = new tflite::MicroInterpreter(model, _resolver, allocator, vars);
        if (_interpreter->AllocateTensors() != kTfLiteOk) return false;

        _inputTensor = _interpreter->input(0);
        _outputTensor = _interpreter->output(0);
        _initialized = (_inputTensor != nullptr && _outputTensor != nullptr);

        if (_initialized) {
            Serial.printf("[WakeWord] Ready (arena=%u/%u B)\n",
                static_cast<unsigned>(_interpreter->arena_used_bytes()),
                static_cast<unsigned>(TENSOR_ARENA_SIZE));
        }
        return _initialized;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Traite un bloc PCM 16 kHz mono et retourne true si "ok linn" est détecté.
    bool detect(const int16_t *samples, size_t count) {
        if (!_initialized || samples == nullptr || count == 0) return false;

        size_t offset = 0;
        while (offset < count) {
            size_t read = 0;
            FrontendOutput out = FrontendProcessSamples(
                &_frontendState, samples + offset, count - offset, &read
            );
            offset += read;

            if (out.size == NUM_CHANNELS && out.values != nullptr) {
                writeSliceToInput(out.values, _sliceIndex++);
                if (_sliceIndex >= STRIDE) {
                    _sliceIndex = 0;
                    if (_interpreter->Invoke() == kTfLiteOk) {
                        float prob = (static_cast<int32_t>(_outputTensor->data.uint8[0])
                            - _outputTensor->params.zero_point) * _outputTensor->params.scale;
                        if (pushProbability(prob)) return true;
                    }
                }
            }

            if (read == 0) break;
        }

        return false;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Réinitialise les états streaming TFLite, le frontend et la fenêtre.
    void reset() {
        if (!_initialized) return;

        FrontendReset(&_frontendState);
        _interpreter->Reset();
        _sliceIndex = 0;
        _probIndex = 0;
        _probCount = 0;
        memset(_probWindow, 0, sizeof(_probWindow));
    }
};
