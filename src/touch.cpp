#include "touch.h"

#include <Wire.h>
#include "config.h"
#include "debug.h"
#include "elecrow_hardware.h"

int touch_last_x = 0;
int touch_last_y = 0;

static bool touchReady = false;
static bool touchActive = false;
static uint32_t lastPollMs = 0;

static constexpr uint8_t kPrimaryGt911Address = 0x5D;
static constexpr uint8_t kAlternateGt911Address = 0x14;
static constexpr uint16_t kGt911Status = 0x814E;
static constexpr uint16_t kGt911FirstPoint = 0x814F;
static TouchIdentity identity{};
static uint8_t touchAddress = kPrimaryGt911Address;

static bool gt911WriteReg(uint16_t reg, uint8_t val) {
  Wire.beginTransmission(touchAddress);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool gt911ReadBytes(uint16_t reg, uint8_t* buf, size_t len) {
  Wire.beginTransmission(touchAddress);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  bool ok = Wire.endTransmission(false) == 0;
  if (ok) {
    ok = Wire.requestFrom(touchAddress, len) == len;
    if (ok) {
      for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
    }
  }
  return ok;
}

static void transformTouch(uint16_t rawX, uint16_t rawY) {
  touch_last_x = constrain(static_cast<int>(rawX), 0, cfg::kScreenWidth - 1);
  touch_last_y = constrain(static_cast<int>(rawY), 0, cfg::kScreenHeight - 1);
}

static void pollTouch() {
  if (!touchReady) return;
  uint32_t now = millis();
  if (now - lastPollMs < 20) return;
  lastPollMs = now;

  uint8_t status = 0;
  if (!gt911ReadBytes(kGt911Status, &status, 1)) {
    touchActive = false;
    return;
  }

  if (!(status & 0x80)) return;

  touchActive = false;
  const uint8_t count = status & 0x0F;
  uint8_t point[7];
  if (count > 0 && count <= 5 && gt911ReadBytes(kGt911FirstPoint, point, sizeof(point))) {
    // The full point starts with a tracking ID, followed by little-endian X and Y.
    const uint16_t x = point[1] | (point[2] << 8);
    const uint16_t y = point[3] | (point[4] << 8);
    if (x <= cfg::kScreenWidth && y <= cfg::kScreenHeight) {
      transformTouch(x, y);
      touchActive = true;
    } else {
      static uint32_t lastInvalidLog = 0;
      if (now - lastInvalidLog >= 1000) {
        DBG_WARN("GT911 out-of-range point x=%u y=%u", x, y);
        lastInvalidLog = now;
      }
    }
  }

  gt911WriteReg(kGt911Status, 0x00);
}

void touch_init() {
  if (!elecrow::resetTouchController()) return;

  for (const uint8_t address : {kPrimaryGt911Address, kAlternateGt911Address}) {
    touchAddress = address;
    uint8_t id[4];
    if (!gt911ReadBytes(0x8140, id, sizeof(id)) || memcmp(id, "911", 3) != 0) continue;
    identity.address = address;
    memcpy(identity.productId, id, sizeof(id));
    touchReady = true;
    DBG_INFO("GT911 address=0x%02X product=%s", identity.address, identity.productId);
    uint8_t resolution[4];
    if (gt911ReadBytes(0x8048, resolution, sizeof(resolution))) {
      const uint16_t width = resolution[0] | (resolution[1] << 8);
      const uint16_t height = resolution[2] | (resolution[3] << 8);
      DBG_INFO("GT911 configured resolution=%ux%u", width, height);
    }
    return;
  }
  DBG_ERROR("GT911 product ID missing at 0x%02X and 0x%02X", kPrimaryGt911Address, kAlternateGt911Address);
}

bool touch_has_signal() {
  pollTouch();
  return touchReady;
}

bool touch_touched() {
  pollTouch();
  return touchActive;
}

const TouchIdentity& touch_identity() {
  return identity;
}
