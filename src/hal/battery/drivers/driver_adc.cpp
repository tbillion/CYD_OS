#include "driver_adc.h"

#include <Arduino.h>
#include <string.h>

static float attenMaxVoltageMv(int atten) {
  switch (atten) {
    case 0: return 1100.0f;
    case 1: return 1500.0f;
    case 2: return 2200.0f;
    case 3: default: return 3900.0f;
  }
}

static float medianOfSamples(uint16_t* buf, size_t n) {
  // Simple insertion sort for small N
  for (size_t i = 1; i < n; i++) {
    uint16_t key = buf[i];
    int j = (int)i - 1;
    while (j >= 0 && buf[j] > key) {
      buf[j + 1] = buf[j];
      j--;
    }
    buf[j + 1] = key;
  }
  if (n == 0) return 0.0f;
  if (n % 2 == 1) return buf[n / 2];
  return (buf[n / 2 - 1] + buf[n / 2]) * 0.5f;
}

bool AdcDividerDriver::init(const BatteryConfig& cfg, BatteryStatus& status) {
  _cfg = cfg;
  _status = &status;
  if (_cfg.adc_pin < 0) {
    status.health = BatteryHealth::FAULT;
    strlcpy(status.last_error, "adc pin invalid", sizeof(status.last_error));
    return false;
  }
  analogReadResolution(12);
#if defined(analogSetPinAttenuation)
  analogSetPinAttenuation(_cfg.adc_pin, (adc_attenuation_t)_cfg.adc_atten);
#endif
  analogSetAttenuation((adc_attenuation_t)_cfg.adc_atten);
  _last_ms = millis();
  _next_sample_ms = _last_ms;
  _status->health = BatteryHealth::OK;
  _last.has_battery = true;
  return true;
}

float AdcDividerDriver::sampleVoltageRaw() {
  const uint8_t count = (_cfg.samples == 0) ? 1 : _cfg.samples;
  uint16_t tmp[32];
  const size_t n = min<size_t>(count, 32);
  for (size_t i = 0; i < n; i++) {
    tmp[i] = analogRead(_cfg.adc_pin);
    delayMicroseconds(200);
  }
  const float median = medianOfSamples(tmp, n);
  const float vmax = attenMaxVoltageMv(_cfg.adc_atten);
  float v_adc = (median / 4095.0f) * vmax; // mV
  float v_batt = (v_adc / 1000.0f) * _cfg.divider_ratio;
  return v_batt;
}

float AdcDividerDriver::estimateSoc(float v) const {
  if (_cfg.v_max <= _cfg.v_min) return -1.0f;
  float soc = (v - _cfg.v_min) / (_cfg.v_max - _cfg.v_min);
  if (soc < 0) soc = 0;
  if (soc > 1) soc = 1;
  return soc * 100.0f;
}

void AdcDividerDriver::tick(uint32_t now_ms) {
  if (!_status || now_ms < _next_sample_ms) return;
  _next_sample_ms = now_ms + (_cfg.update_ms ? _cfg.update_ms : 500);
  const float v = sampleVoltageRaw();
  if (!isfinite(v) || v < 2.5f || v > 5.5f) {
    _status->health = BatteryHealth::FAULT;
    strlcpy(_status->last_error, "adc out of range", sizeof(_status->last_error));
    _last.has_battery = false;
    return;
  }

  if (!_have_sample) {
    _last.voltage_v = v;
    _have_sample = true;
  } else {
    const float alpha = (_cfg.ema_alpha <= 0.0f || _cfg.ema_alpha > 1.0f) ? 0.15f : _cfg.ema_alpha;
    _last.voltage_v = alpha * v + (1.0f - alpha) * _last.voltage_v;
  }
  _last.has_battery = true;
  _last.soc_pct = estimateSoc(_last.voltage_v);
  _last.current_a = NAN;
  _last.power_w = NAN;
  _last.charging_known = false;
  _last.charging = false;
  _status->health = BatteryHealth::OK;
  _status->last_error[0] = '\0';
}

void AdcDividerDriver::read(BatteryReadings& out) {
  out = _last;
}

const char* AdcDividerDriver::name() const {
  return "adc_divider";
}
