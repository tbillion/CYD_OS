#pragma once
#include <Arduino.h>
#include "../../../include/config_features.h"

// Default LED feature flags (can be overridden via config_features or build flags)
#ifndef LED_HAL
#define LED_HAL 1
#endif
#ifndef LED_RGB
#define LED_RGB 1
#endif

enum class LedType : uint8_t {
  NONE = 0,
  SINGLE,
  RGB
};

struct Rgb8 {
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  constexpr Rgb8() = default;
  constexpr Rgb8(uint8_t rr, uint8_t gg, uint8_t bb) : r(rr), g(gg), b(bb) {}
};

struct LedConfig {
  LedType type = LedType::NONE;
  bool enabled = false;
  bool active_low = false;
  bool pwm = false;
  uint32_t pwm_freq_hz = 5000;
  uint8_t pwm_res_bits = 8;
  uint8_t default_brightness = 255;

  int pin = -1;            // single
  int pin_r = -1;          // rgb
  int pin_g = -1;
  int pin_b = -1;
  bool invert_r = false;
  bool invert_g = false;
  bool invert_b = false;
  int channel_r = -1;
  int channel_g = -1;
  int channel_b = -1;

  float gamma = 1.0f;
  bool boot_enabled = true;
};
