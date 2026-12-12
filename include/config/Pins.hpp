#pragma once
#include <cstdint>

namespace Pins {
    constexpr uint8_t SWITCH   = 18;

    constexpr uint8_t SCREEN_SDA = 2;
    constexpr uint8_t SCREEN_SCL = 1;
    constexpr uint8_t SCREEN_RES = 42;
    constexpr uint8_t SCREEN_DC  = 41;
    constexpr uint8_t SCREEN_CS  = 40;
    constexpr uint8_t SCREEN_BLK = 39;

    constexpr uint8_t HP_LRC  = 15;
    constexpr uint8_t HP_BCLK = 16;
    constexpr uint8_t HP_DIN  = 17;

    constexpr uint8_t MIC_SD = 4;
    constexpr uint8_t MIC_SCK = 5;
    constexpr uint8_t MIC_WS = 6;
}
