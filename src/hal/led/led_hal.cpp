#include "led_hal.h"
#include "../../../include/config_features.h"

#if LED_HAL

#include <algorithm>
#include <math.h>

static LedConfig g_cfg;
static LedPatternState g_state;
static uint32_t g_last_ms = 0;
static float g_phase = 0.0f;

static uint8_t applyGamma(uint8_t v) {
  if (g_cfg.gamma <= 0.0f) return v;
  float norm = static_cast<float>(v) / 255.0f;
  float corrected = pow(norm, g_cfg.gamma);
  int res = static_cast<int>(corrected * 255.0f + 0.5f);
  if (res < 0) res = 0;
  else if (res > 255) res = 255;
  return static_cast<uint8_t>(res);
}

static uint8_t toLevel(uint8_t brightness) {
  uint8_t v = applyGamma(brightness);
  return g_cfg.active_low ? 255 - v : v;
}

static void writeSingle(uint8_t level) {
  level = toLevel(level);
  if (g_cfg.pwm && g_cfg.channel_r >= 0) {
    ledcWrite(g_cfg.channel_r, level);
  } else if (g_cfg.pin >= 0) {
    bool on = level >= 128;
    digitalWrite(g_cfg.pin, on ? HIGH : LOW);
  }
}

static void writeRgb(const Rgb8 &rgb, uint8_t brightness) {
  auto scale = [&](uint8_t c) {
    uint32_t v = static_cast<uint32_t>(c) * brightness / 255;
    return static_cast<uint8_t>(v & 0xFF);
  };
  uint8_t r = applyGamma(scale(rgb.r));
  uint8_t g = applyGamma(scale(rgb.g));
  uint8_t b = applyGamma(scale(rgb.b));
  if (g_cfg.invert_r) r = 255 - r;
  if (g_cfg.invert_g) g = 255 - g;
  if (g_cfg.invert_b) b = 255 - b;
  if (g_cfg.active_low) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  if (g_cfg.pwm) {
    if (g_cfg.channel_r >= 0) ledcWrite(g_cfg.channel_r, r);
    if (g_cfg.channel_g >= 0) ledcWrite(g_cfg.channel_g, g);
    if (g_cfg.channel_b >= 0) ledcWrite(g_cfg.channel_b, b);
  } else {
    if (g_cfg.pin_r >= 0) digitalWrite(g_cfg.pin_r, r >= 128 ? HIGH : LOW);
    if (g_cfg.pin_g >= 0) digitalWrite(g_cfg.pin_g, g >= 128 ? HIGH : LOW);
    if (g_cfg.pin_b >= 0) digitalWrite(g_cfg.pin_b, b >= 128 ? HIGH : LOW);
  }
}

static Rgb8 unpack(uint32_t color) {
  Rgb8 rgb{};
  rgb.r = (color >> 16) & 0xFF;
  rgb.g = (color >> 8) & 0xFF;
  rgb.b = color & 0xFF;
  return rgb;
}

static void solid(uint32_t color, uint8_t brightness) {
  if (g_cfg.type == LedType::SINGLE) {
    writeSingle(brightness);
  } else if (g_cfg.type == LedType::RGB) {
    writeRgb(unpack(color), brightness);
  }
}

static void tickPattern(uint32_t now) {
  uint32_t elapsed = now - g_last_ms;
  g_last_ms = now;
  switch (g_state.pattern) {
    case LedPattern::NONE:
      return;
    case LedPattern::SOLID:
      solid(g_state.color, g_state.brightness);
      return;
    case LedPattern::FAST_BLINK: {
      uint16_t period = g_state.period_ms ? g_state.period_ms : 200;
      bool on = (now / period) % 2 == 0;
      solid(g_state.color, on ? g_state.brightness : 0);
      return;
    }
    case LedPattern::SLOW_BLINK: {
      uint16_t period = g_state.period_ms ? g_state.period_ms : 800;
      bool on = (now / period) % 2 == 0;
      solid(g_state.color, on ? g_state.brightness : 0);
      return;
    }
    case LedPattern::ERROR_BURST: {
      uint16_t period = g_state.period_ms ? g_state.period_ms : 150;
      bool on = (now / period) % 2 == 0;
      solid(g_state.color ? g_state.color : 0xFF0000, on ? g_state.brightness : 0);
      return;
    }
    case LedPattern::BREATH: {
      uint16_t period = g_state.period_ms ? g_state.period_ms : 2000;
      g_phase += static_cast<float>(elapsed) / static_cast<float>(period);
      if (g_phase > 1.0f) g_phase -= 1.0f;
      float s = (1.0f - cosf(2.0f * PI * g_phase)) * 0.5f;
      uint8_t level = static_cast<uint8_t>(s * g_state.brightness);
      solid(g_state.color, level);
      return;
    }
    case LedPattern::RAINBOW: {
      if (g_cfg.type != LedType::RGB) {
        solid(g_state.color, g_state.brightness);
        return;
      }
      uint16_t period = g_state.period_ms ? g_state.period_ms : 3000;
      g_phase += static_cast<float>(elapsed) / static_cast<float>(period);
      if (g_phase > 1.0f) g_phase -= 1.0f;
      float t = g_phase;
      float r = sinf(2.0f * PI * t) * 127 + 128;
      float g = sinf(2.0f * PI * (t + 0.333f)) * 127 + 128;
      float b = sinf(2.0f * PI * (t + 0.666f)) * 127 + 128;
      Rgb8 rgb{static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)};
      writeRgb(rgb, g_state.brightness);
      return;
    }
  }
}

void LedHal::init(const LedConfig &cfg) {
  g_cfg = cfg;
  if (!g_cfg.enabled) return;
  if (g_cfg.type == LedType::SINGLE) {
    if (g_cfg.pin < 0) {
      log_w("Status LED: single pin invalid");
      g_cfg.enabled = false;
      return;
    }
    if (g_cfg.pwm) {
      if (g_cfg.channel_r < 0) g_cfg.channel_r = 0;
      ledcSetup(g_cfg.channel_r, g_cfg.pwm_freq_hz, g_cfg.pwm_res_bits);
      ledcAttachPin(g_cfg.pin, g_cfg.channel_r);
    } else {
      pinMode(g_cfg.pin, OUTPUT);
    }
  } else if (g_cfg.type == LedType::RGB) {
    if (g_cfg.pin_r < 0 || g_cfg.pin_g < 0 || g_cfg.pin_b < 0) {
      log_w("Status LED: rgb pins invalid");
      g_cfg.enabled = false;
      return;
    }
    if (g_cfg.pwm) {
      if (g_cfg.channel_r < 0) g_cfg.channel_r = 0;
      if (g_cfg.channel_g < 0) g_cfg.channel_g = 1;
      if (g_cfg.channel_b < 0) g_cfg.channel_b = 2;
      ledcSetup(g_cfg.channel_r, g_cfg.pwm_freq_hz, g_cfg.pwm_res_bits);
      ledcSetup(g_cfg.channel_g, g_cfg.pwm_freq_hz, g_cfg.pwm_res_bits);
      ledcSetup(g_cfg.channel_b, g_cfg.pwm_freq_hz, g_cfg.pwm_res_bits);
      ledcAttachPin(g_cfg.pin_r, g_cfg.channel_r);
      ledcAttachPin(g_cfg.pin_g, g_cfg.channel_g);
      ledcAttachPin(g_cfg.pin_b, g_cfg.channel_b);
    } else {
      pinMode(g_cfg.pin_r, OUTPUT);
      pinMode(g_cfg.pin_g, OUTPUT);
      pinMode(g_cfg.pin_b, OUTPUT);
    }
  }
  g_state.pattern = LedPattern::SOLID;
  g_state.color = 0x00FF00;
  g_state.brightness = g_cfg.default_brightness;
  g_last_ms = millis();
  g_phase = 0.0f;
  solid(g_state.color, g_state.brightness);
}

void LedHal::setPattern(const LedPatternState &state) {
  if (!g_cfg.enabled) return;
  g_state = state;
  g_last_ms = millis();
}

void LedHal::setSolid(uint32_t color, uint8_t brightness) {
  if (!g_cfg.enabled) return;
  g_state.pattern = LedPattern::SOLID;
  g_state.color = color;
  g_state.brightness = brightness;
  solid(color, brightness);
}

void LedHal::off() {
  if (!g_cfg.enabled) return;
  g_state.pattern = LedPattern::SOLID;
  g_state.brightness = 0;
  solid(0, 0);
}

void LedHal::loop() {
  if (!g_cfg.enabled) return;
  uint32_t now = millis();
  tickPattern(now);
}

#endif
