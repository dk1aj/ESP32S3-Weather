#include "elecrow_hardware.h"

#include <Arduino.h>
#include <Wire.h>
#include <soc/usb_serial_jtag_reg.h>
#include "debug.h"
#include "elecrow_display.h"

namespace elecrow {
namespace {

constexpr int kTouchSda = 19;
constexpr int kTouchScl = 20;
constexpr uint32_t kTouchBusHz = 100000;
constexpr uint32_t kBacklightHz = 1220;
constexpr uint8_t kBacklightBits = 8;
constexpr uint32_t kDutySteps = 1u << kBacklightBits;

constexpr uint8_t kPca9557 = 0x18;
constexpr uint8_t kPcaOutputReg = 0x01;
constexpr uint8_t kPcaDirectionReg = 0x03;
constexpr uint8_t kTouchReset = 1u << 0;
constexpr uint8_t kTouchInterrupt = 1u << 1;
constexpr uint8_t kTouchPins = kTouchReset | kTouchInterrupt;

bool readExpander(uint8_t reg, uint8_t& value) {
  Wire.beginTransmission(kPca9557);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(kPca9557, size_t{1}) != 1) {
    DBG_ERROR("PCA9557 0x%02X read register 0x%02X failed", kPca9557, reg);
    return false;
  }
  value = Wire.read();
  return true;
}

bool writeExpander(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(kPca9557);
  Wire.write(reg);
  Wire.write(value);
  const uint8_t result = Wire.endTransmission();
  if (result != 0) {
    DBG_ERROR("PCA9557 0x%02X write register 0x%02X failed (I2C %u)", kPca9557, reg, result);
  }
  return result == 0;
}

}  // namespace

bool startBacklight() {
  if (!ledcAttach(ElecrowDisplay::kBacklightPin, kBacklightHz, kBacklightBits)) {
    DBG_ERROR("LEDC attach failed on GPIO%d", ElecrowDisplay::kBacklightPin);
    return false;
  }
  return true;
}

bool setBacklightLevel(uint8_t level) {
  const int pin = ElecrowDisplay::kBacklightPin;
  if (ledcWrite(pin, level)) return true;
  digitalWrite(pin, level > 0 ? HIGH : LOW);
  DBG_ERROR("LEDC write failed on GPIO%d (level %u)", pin, level);
  return false;
}

bool setBacklightPercent(uint8_t percent) {
  const int pin = ElecrowDisplay::kBacklightPin;
  // Arduino treats the maximum register value as full-on.
  const uint32_t duty = percent == 100 ? kDutySteps - 1 : (kDutySteps * percent + 50) / 100;
  if (percent > 100 || !setBacklightLevel(duty)) return false;
  DBG_INFO("Backlight GPIO%d: %u%%, duty=%lu/256, frequency=%lu Hz", pin, percent,
           static_cast<unsigned long>(ledcRead(pin)), static_cast<unsigned long>(ledcReadFreq(pin)));
  return true;
}

bool resetTouchController() {
  // GPIO19 and GPIO20 carry I2C on this board. UART0 is on the CH340 bridge.
  CLEAR_PERI_REG_MASK(USB_SERIAL_JTAG_CONF0_REG, USB_SERIAL_JTAG_USB_PAD_ENABLE | USB_SERIAL_JTAG_DP_PULLUP);
  if (!Wire.begin(kTouchSda, kTouchScl, kTouchBusHz)) {
    DBG_ERROR("Touch I2C initialization failed on SDA GPIO%d / SCL GPIO%d", kTouchSda, kTouchScl);
    return false;
  }
  DBG_INFO("Touch I2C: SDA=GPIO%d SCL=GPIO%d frequency=%lu Hz", kTouchSda, kTouchScl,
           static_cast<unsigned long>(Wire.getClock()));

  uint8_t direction;
  uint8_t outputs;
  if (!readExpander(kPcaDirectionReg, direction) || !readExpander(kPcaOutputReg, outputs)) {
    return false;
  }
  // Preload low before enabling the two output drivers. Leave the other pins alone.
  const uint8_t low = outputs & ~kTouchPins;
  const uint8_t drive = direction & ~kTouchPins;
  const bool resetAsserted = writeExpander(kPcaOutputReg, low) && writeExpander(kPcaDirectionReg, drive);
  if (!resetAsserted) return false;
  delay(20);
  if (!writeExpander(kPcaOutputReg, low | kTouchReset)) return false;
  delay(100);
  if (!writeExpander(kPcaDirectionReg, drive | kTouchInterrupt)) return false;
  DBG_INFO("PCA9557 0x%02X: GT911 reset complete, INT returned to input", kPca9557);
  return true;
}

}  // namespace elecrow
