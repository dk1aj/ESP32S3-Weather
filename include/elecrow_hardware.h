#pragma once

#include <stdint.h>

namespace elecrow {

bool startBacklight();
bool setBacklightLevel(uint8_t level);
bool setBacklightPercent(uint8_t percent);
bool resetTouchController();

}  // namespace elecrow
