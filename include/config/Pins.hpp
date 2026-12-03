#pragma once
#include <cstdint>

namespace Pins {
    constexpr uint8_t SWITCH   = 18;

    constexpr uint8_t OLED_SDA  = 2;
    constexpr uint8_t OLED_SCL  = 1;
    constexpr uint8_t OLED_ADDR = 0x3C;

    constexpr uint8_t HP_LRC  = 15;
    constexpr uint8_t HP_BCLK = 16;
    constexpr uint8_t HP_DIN  = 17;

    constexpr uint8_t MIC_SD = 4;
    constexpr uint8_t MIC_SCK = 5;
    constexpr uint8_t MIC_WS = 6;
}
