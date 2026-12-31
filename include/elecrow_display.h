#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>

// Wiring and timing from Mirko Pavleski's sketch and the V3.0 schematic in SPEC.md.
class ElecrowDisplay : public lgfx::LGFX_Device {
 public:
  static constexpr int kWidth = 800;
  static constexpr int kHeight = 480;
  static constexpr int kBacklightPin = 2;
  static constexpr int kPixelClockHz = 12000000;

  ElecrowDisplay() {
    auto panel = panel_.config();
    panel.memory_width = panel.panel_width = kWidth;
    panel.memory_height = panel.panel_height = kHeight;
    panel_.config(panel);

    auto detail = panel_.config_detail();
    detail.use_psram = 1;
    panel_.config_detail(detail);

    auto rgb = bus_.config();
    rgb.panel = &panel_;
    rgb.freq_write = kPixelClockHz;
    const int8_t dataPins[] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
    for (int i = 0; i < 16; ++i) {
      rgb.pin_data[i] = dataPins[i];
    }
    rgb.pin_henable = 41;
    rgb.pin_vsync = 40;
    rgb.pin_hsync = 39;
    rgb.pin_pclk = 0;
    rgb.hsync_front_porch = 40;
    rgb.hsync_pulse_width = 48;
    rgb.hsync_back_porch = 40;
    rgb.vsync_front_porch = 1;
    rgb.vsync_pulse_width = 31;
    rgb.vsync_back_porch = 13;
    rgb.hsync_polarity = 0;
    rgb.vsync_polarity = 0;
    rgb.de_idle_high = false;
    // At d504ab7, Bus_RGB keeps PCLK idle low and uses this field for the output edge.
    rgb.pclk_idle_high = true;  // Falling edge (LCD_CAM.lcd_ck_out_edge = 1).
    bus_.config(rgb);
    panel_.setBus(&bus_);
    setPanel(&panel_);
  }

 private:
  lgfx::Panel_RGB panel_;
  lgfx::Bus_RGB bus_;
};
