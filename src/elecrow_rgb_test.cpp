#include <Arduino.h>
#include <esp_heap_caps.h>
#include <soc/lcd_cam_struct.h>
#include "elecrow_display.h"

namespace {

ElecrowDisplay display;
const char* initializationError = nullptr;
constexpr unsigned long kPatternDurationMs = 3000;
constexpr size_t kFramebufferBytes = ElecrowDisplay::kWidth * ElecrowDisplay::kHeight * sizeof(uint16_t);

void drawGradients() {
  const int width = display.width();
  const int bandHeight = display.height() / 4;
  display.startWrite();
  for (int x = 0; x < width; ++x) {
    const uint8_t level = x * 255 / (width - 1);
    display.drawFastVLine(x, 0, bandHeight, display.color565(level, 0, 0));
    display.drawFastVLine(x, bandHeight, bandHeight, display.color565(0, level, 0));
    display.drawFastVLine(x, 2 * bandHeight, bandHeight, display.color565(0, 0, level));
    display.drawFastVLine(x, 3 * bandHeight, bandHeight, display.color565(level, level, level));
  }
  display.endWrite();
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(ElecrowDisplay::kBacklightPin, OUTPUT);
  digitalWrite(ElecrowDisplay::kBacklightPin, LOW);
  Serial.println("CrowPanel DIS08070H V3.0 RGB test");
  const size_t largestPsramBlock = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  Serial.printf("PSRAM: detected=%u bytes, largest free block=%u bytes, RGB565 framebuffer=%u bytes\n",
                static_cast<unsigned>(ESP.getPsramSize()), static_cast<unsigned>(largestPsramBlock),
                static_cast<unsigned>(kFramebufferBytes));
  if (!psramFound() || largestPsramBlock < kFramebufferBytes) {
    initializationError = "PSRAM unavailable or framebuffer does not fit";
    return;
  }

  Serial.printf("Initializing %dx%d RGB565 panel, PCLK=%d Hz\n",
                ElecrowDisplay::kWidth, ElecrowDisplay::kHeight, ElecrowDisplay::kPixelClockHz);
  if (!display.init()) {
    initializationError = "LCD initialization failed";
    return;
  }
  display.setColorDepth(16);
  display.fillScreen(static_cast<uint16_t>(0x0000));
  digitalWrite(ElecrowDisplay::kBacklightPin, HIGH);
}

void loop() {
  if (initializationError) {
    Serial.printf("ERROR: %s\n", initializationError);
    delay(kPatternDurationMs);
    return;
  }

  Serial.printf("LCD initialized, PSRAM=%u bytes (%u free), backlight GPIO%d HIGH\n",
                static_cast<unsigned>(ESP.getPsramSize()), static_cast<unsigned>(ESP.getFreePsram()),
                ElecrowDisplay::kBacklightPin);
  Serial.printf("LCD_CAM PCLK: negedge=%u, idle_high=%u\n",
                static_cast<unsigned>(LCD_CAM.lcd_clock.lcd_ck_out_edge),
                static_cast<unsigned>(LCD_CAM.lcd_clock.lcd_ck_idle_edge));
  constexpr struct {
    const char* name;
    uint16_t color;
  } patterns[] = {
      {"Black", 0x0000}, {"White", 0xFFFF}, {"Red", 0xF800},
      {"Green", 0x07E0}, {"Blue", 0x001F},
  };
  for (const auto& pattern : patterns) {
    Serial.println(pattern.name);
    display.fillScreen(pattern.color);
    delay(kPatternDurationMs);
  }
  Serial.println("Gradients from top: red, green, blue, grayscale");
  drawGradients();
  delay(kPatternDurationMs);
}
