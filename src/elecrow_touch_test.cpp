#include <Arduino.h>
#include <esp_system.h>
#include <soc/lcd_cam_struct.h>
#include "elecrow_display.h"
#include "elecrow_hardware.h"
#include "touch.h"

namespace {

ElecrowDisplay display;
constexpr int kWidth = ElecrowDisplay::kWidth;
constexpr int kHeight = ElecrowDisplay::kHeight;
constexpr uint16_t kBackground = 0x10A3;
constexpr uint16_t kButton = 0x29C9;
constexpr uint16_t kAccent = TFT_CYAN;
constexpr int kButtonY = 83;
constexpr int kButtonWidth = 122;
constexpr int kButtonHeight = 56;
constexpr int kButtonSpacing = 136;
constexpr int kFirstButtonX = (kWidth - (4 * kButtonSpacing + kButtonWidth)) / 2;
constexpr uint8_t kBrightnessLevels[] = {10, 25, 50, 75, 100};
constexpr int kTargetRadius = 27;
constexpr int kTargetInset = 34;
constexpr int kCursorRadius = 12;

struct Target {
  int x;
  int y;
  const char* label;
  const char* name;
  bool hit = false;
};

Target targets[] = {
    {kTargetInset, kTargetInset, "OL", "oben-links"},
    {kWidth - 1 - kTargetInset, kTargetInset, "OR", "oben-rechts"},
    {kTargetInset, kHeight - 1 - kTargetInset, "UL", "unten-links"},
    {kWidth - 1 - kTargetInset, kHeight - 1 - kTargetInset, "UR", "unten-rechts"},
    {kWidth / 2, kHeight / 2, "M", "Mitte"},
};

bool displayReady = false;
bool touchReady = false;
bool pwmReady = false;
bool contact = false;
uint8_t brightness = 100;
int lastX = -1;
int lastY = -1;
int cursorX = 0;
int cursorY = 0;
int cursorWidth = 0;
int cursorHeight = 0;
lgfx::rgb565_t cursorBackground[(2 * kCursorRadius + 1) * (2 * kCursorRadius + 1)];

void printStatus() {
  const auto& id = touch_identity();
  Serial.printf("DIAG ready reset=%d lcd=%u psram=%u pwm=%u gt911=0x%02X product=%s\n",
                static_cast<int>(esp_reset_reason()), static_cast<unsigned>(displayReady),
                static_cast<unsigned>(ESP.getPsramSize()), static_cast<unsigned>(pwmReady),
                id.address, touchReady ? id.productId : "none");
  if (displayReady) {
    Serial.printf("LCD_CAM PCLK: configured=%d Hz negedge=%u idle_high=%u\n",
                  ElecrowDisplay::kPixelClockHz, static_cast<unsigned>(LCD_CAM.lcd_clock.lcd_ck_out_edge),
                  static_cast<unsigned>(LCD_CAM.lcd_clock.lcd_ck_idle_edge));
  }
}

void drawTarget(const Target& target) {
  const uint16_t color = target.hit ? TFT_GREEN : kAccent;
  display.fillCircle(target.x, target.y, kTargetRadius, kBackground);
  display.drawCircle(target.x, target.y, kTargetRadius, color);
  display.setTextSize(2);
  display.setTextColor(color, kBackground);
  display.drawString(target.label, target.x, target.y);
}

void drawButtons() {
  for (size_t i = 0; i < sizeof(kBrightnessLevels); ++i) {
    const int x = kFirstButtonX + static_cast<int>(i) * kButtonSpacing;
    const bool selected = brightness == kBrightnessLevels[i];
    const uint16_t fill = selected ? kAccent : kButton;
    display.fillRoundRect(x, kButtonY, kButtonWidth, kButtonHeight, 9, fill);
    display.setTextColor(selected ? TFT_BLACK : TFT_WHITE, fill);
    display.setTextSize(3);
    char label[8];
    snprintf(label, sizeof(label), "%u%%", kBrightnessLevels[i]);
    display.drawString(label, x + kButtonWidth / 2, kButtonY + kButtonHeight / 2);
  }
}

void drawContact() {
  display.fillRect(100, 154, kWidth - 200, 46, kBackground);
  display.setTextSize(2);
  display.setTextColor(contact ? kAccent : TFT_WHITE, kBackground);
  char line[56];
  if (lastX < 0) {
    snprintf(line, sizeof(line), "X ---   Y ---   %s", touchReady ? "Freigegeben" : "GT911 fehlt");
  } else {
    snprintf(line, sizeof(line), "X %3d   Y %3d   %s", lastX, lastY, contact ? "Kontakt" : "Freigegeben");
  }
  display.drawString(line, kWidth / 2, 177);
}

void drawScreen() {
  display.fillScreen(kBackground);
  display.setTextDatum(middle_center);
  display.setTextColor(TFT_WHITE, kBackground);
  display.setTextSize(3);
  display.drawString("Backlight und Touch", kWidth / 2, 37);
  drawButtons();
  for (const Target& target : targets) drawTarget(target);
  drawContact();

  display.setTextSize(2);
  display.setTextColor(TFT_WHITE, kBackground);
  display.drawString("Ecken und Mitte antippen, dann abheben", kWidth / 2, 342);
  const auto& id = touch_identity();
  char line[70];
  snprintf(line, sizeof(line), "GT911 %s 0x%02X  |  PWM %s",
           touchReady ? id.productId : "fehlt", id.address, pwmReady ? "bereit" : "Fehler");
  display.drawString(line, kWidth / 2, 398);
}

void eraseCursor() {
  if (cursorWidth == 0) return;
  display.pushImage(cursorX, cursorY, cursorWidth, cursorHeight, cursorBackground);
  cursorWidth = 0;
}

void drawCursor(int x, int y) {
  cursorX = max(0, x - kCursorRadius);
  cursorY = max(0, y - kCursorRadius);
  cursorWidth = min(kWidth - 1, x + kCursorRadius) - cursorX + 1;
  cursorHeight = min(kHeight - 1, y + kCursorRadius) - cursorY + 1;
  display.readRect(cursorX, cursorY, cursorWidth, cursorHeight, cursorBackground);
  display.drawFastHLine(cursorX, y, cursorWidth, TFT_YELLOW);
  display.drawFastVLine(x, cursorY, cursorHeight, TFT_YELLOW);
}

void handlePress(int x, int y) {
  Serial.printf("TOUCH DOWN x=%d y=%d\n", x, y);
  if (y >= kButtonY && y < kButtonY + kButtonHeight) {
    for (size_t i = 0; i < sizeof(kBrightnessLevels); ++i) {
      const int left = kFirstButtonX + static_cast<int>(i) * kButtonSpacing;
      if (x >= left && x < left + kButtonWidth && pwmReady && elecrow::setBacklightPercent(kBrightnessLevels[i])) {
        brightness = kBrightnessLevels[i];
        drawButtons();
        break;
      }
    }
  }
  for (Target& target : targets) {
    const int dx = x - target.x;
    const int dy = y - target.y;
    if (dx * dx + dy * dy > kTargetRadius * kTargetRadius) continue;
    target.hit = true;
    drawTarget(target);
    Serial.printf("TOUCH TARGET %s x=%d y=%d\n", target.name, x, y);
    break;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("CrowPanel DIS08070H V3.0 backlight and touch test, reset=%d\n", static_cast<int>(esp_reset_reason()));
  pinMode(ElecrowDisplay::kBacklightPin, OUTPUT);
  digitalWrite(ElecrowDisplay::kBacklightPin, LOW);
  if (!psramFound() || !display.init()) {
    Serial.println("ERROR: LCD or PSRAM initialization failed");
    printStatus();
    return;
  }
  displayReady = true;
  display.setColorDepth(16);
  touch_init();
  touchReady = touch_has_signal();
  pwmReady = elecrow::startBacklight() && elecrow::setBacklightPercent(brightness);
  drawScreen();
  if (!pwmReady) {
    pinMode(ElecrowDisplay::kBacklightPin, OUTPUT);
    digitalWrite(ElecrowDisplay::kBacklightPin, HIGH);
  }
  printStatus();
}

void loop() {
  while (Serial.available()) {
    const int command = Serial.read();
    if (command == '?') printStatus();
    if (command == 'r') {
      Serial.println("DIAG restart requested");
      Serial.flush();
      ESP.restart();
    }
  }
  if (touchReady) {
    const bool pressed = touch_touched();
    if (pressed != contact || (pressed && (touch_last_x != lastX || touch_last_y != lastY))) {
      eraseCursor();
      if (pressed) {
        lastX = touch_last_x;
        lastY = touch_last_y;
        if (!contact) handlePress(lastX, lastY);
      } else {
        Serial.printf("TOUCH UP x=%d y=%d\n", lastX, lastY);
      }
      contact = pressed;
      drawContact();
      if (contact) drawCursor(lastX, lastY);
    }
  }
  delay(5);
}
