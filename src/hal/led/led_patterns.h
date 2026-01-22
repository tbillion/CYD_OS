#pragma once
#include "led_types.h"

// Simple pattern identifiers for the status LED
enum class LedPattern : uint8_t {
  NONE = 0,
  FAST_BLINK,
  SLOW_BLINK,
  SOLID,
  RAINBOW,
  ERROR_BURST,
  BREATH
};

// Pattern instance state
struct LedPatternState {
  LedPattern pattern = LedPattern::NONE;
  uint32_t color = 0;     // packed RGB for single channel mapped as intensity or RGB
  uint16_t duration_ms = 0;
  uint16_t period_ms = 0;
  uint8_t brightness = 255;
};
