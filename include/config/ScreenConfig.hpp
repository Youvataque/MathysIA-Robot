#pragma once

#include <LovyanGFX.hpp>
#include "config/Pins.hpp"

////////////////////////////////////////////////////////////////////////////////
// Configuration matérielle LovyanGFX pour l'écran TFT SPI ST7789 1.9" 170x320
// IPS couleur (monté en paysage 320x170) avec rétroéclairage PWM sur BLK.
class LinnDisplay : public lgfx::LGFX_Device {
private:
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI _bus;
    lgfx::Light_PWM _light;

public:
    ////////////////////////////////////////////////////////////////////////////
    // Configure le bus SPI DMA, le contrôleur ST7789 (offset X=35, IPS invert)
    // et le rétroéclairage PWM à partir des broches définies dans Pins.hpp.
    LinnDisplay() {
        {
            auto cfg = _bus.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = true;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = Pins::SCREEN_SCL;
            cfg.pin_mosi = Pins::SCREEN_SDA;
            cfg.pin_miso = -1;
            cfg.pin_dc = Pins::SCREEN_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }

        {
            auto cfg = _panel.config();
            cfg.pin_cs = Pins::SCREEN_CS;
            cfg.pin_rst = Pins::SCREEN_RES;
            cfg.pin_busy = -1;
            cfg.panel_width = 170;
            cfg.panel_height = 320;
            cfg.offset_x = 35;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = false;
            cfg.invert = true;
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = false;
            _panel.config(cfg);
        }

        {
            auto cfg = _light.config();
            cfg.pin_bl = Pins::SCREEN_BLK;
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }

        setPanel(&_panel);
    }
};
