#pragma once
#include <Arduino.h>
#include "led_types.h"
#include "led_patterns.h"
#include "../../../include/config_features.h"

#if LED_HAL

namespace LedHal {
void init(const LedConfig &cfg);
void setPattern(const LedPatternState &state);
void setSolid(uint32_t color, uint8_t brightness = 255);
void off();
void loop();
}  // namespace LedHal

#else
// Compile-out stubs
namespace LedHal {
inline void init(const LedConfig &) {}
inline void setPattern(const LedPatternState &) {}
inline void setSolid(uint32_t, uint8_t = 255) {}
inline void off() {}
inline void loop() {}
}  // namespace LedHal
#endif
