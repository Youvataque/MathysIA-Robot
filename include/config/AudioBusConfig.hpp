#pragma once

#include <ESP_I2S.h>
#include "config/Pins.hpp"

////////////////////////////////////////////////////////////////////////////////
// Configuration matérielle du bus I2S unique full-duplex (16 kHz 32-bit mono
// Left) partagé entre le DAC MAX98357A (TX) et le micro INMP441 (RX).
namespace AudioBusConfig {
    ////////////////////////////////////////////////////////////////////////////
    // Configure les 4 broches I2S (BCLK/WS communs, DOUT/DIN séparés) et lance
    // les canaux DMA TX et RX synchronisés sur la même horloge matérielle.
    inline bool begin(I2SClass& i2s) {
        i2s.setPins(Pins::I2S_BCLK, Pins::I2S_WS, Pins::I2S_DOUT, Pins::I2S_DIN);
        return i2s.begin(
            I2S_MODE_STD,
            16000,
            I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_MONO,
            I2S_STD_SLOT_LEFT
        );
    }
}
