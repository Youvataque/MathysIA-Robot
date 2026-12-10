#pragma once

#include "ESP_I2S.h"
#include "config/Pins.hpp"
#include "hal/i2s_types.h"
#include <atomic>
#include <cstddef>
#include <cstdint>

////////////////////////////////////////////////////////////////////////////////
// Service gérant la sortie audio I2S (MAX98357A) et le volume logiciel.
// Convertit les échantillons PCM 16-bit mono vers le format I2S 32-bit.
class SpeakerService {
private:
    std::atomic<float> _volume = 0.5f;
    I2SClass& _i2s;

    ////////////////////////////////////////////////////////////////////////////
    // Applique le gain _volume sur chaque échantillon PCM 16-bit et le décale
    // sur les 16 bits de poids fort d'un tampon de sortie 32-bit.
    void _changeVolumeAndBit(int16_t *data, size_t size, int32_t *buffer, size_t bufferSize) {

        for (size_t x = 0; x < size && x < bufferSize; x++) {
            buffer[x] = static_cast<int32_t>((data[x] * _volume)) << 16;
        }
    }
public:
    ////////////////////////////////////////////////////////////////////////////
    // Initialise SpeakerService avec une référence vers l'interface I2SClass.
    SpeakerService(I2SClass& i2s): _i2s(i2s) {}

    ////////////////////////////////////////////////////////////////////////////
    // Configure les broches I2S et démarre le bus en 16 kHz 32-bit mono/both.
    void begin() {
        _i2s.setPins(Pins::HP_BCLK, Pins::HP_LRC, Pins::HP_DIN);
        _i2s.begin(
            I2S_MODE_STD,
            16000,
            I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_MONO,
            I2S_STD_SLOT_BOTH
        );
    }

    ////////////////////////////////////////////////////////////////////////////
    // Met à jour le volume logiciel s'il est compris entre 0.0 et 1.0.
    // Retourne true si appliqué, false si la valeur est hors bornes.
    bool setVolumeTo(float newValue) {
        if (newValue < 0.0f || newValue > 1.0f) {
            return false;
        }
        _volume = newValue;
        return true;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Retourne la valeur actuelle du volume logiciel (entre 0.0 et 1.0).
    float getVolume() {
        return _volume;
    }

    ////////////////////////////////////////////////////////////////////////////
    // Convertit un flux PCM 16-bit par lots de 256 échantillons et l'envoie
    // sur le bus I2S pour lecture sur le haut-parleur.
    void playSound(int16_t *data, size_t size) {
        const size_t bufferSize = 256;
        int32_t convertedTab[256];

        size_t nbOfCellul = ((size + bufferSize - 1) / bufferSize);
        for (size_t x = 0; x < nbOfCellul; x++) {
            size_t itemSize = x < nbOfCellul - 1 ? bufferSize : size - bufferSize * x;
            _changeVolumeAndBit(&data[x * bufferSize], itemSize, convertedTab, bufferSize);
            _i2s.write(convertedTab, itemSize * sizeof(int32_t));
        }
    }
};
