#include "driver_ina219.h"

#if HAL_BATTERY_DRIVER_INA219
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <algorithm>

bool Ina219Driver::init(const BatteryConfig& cfg, BatteryStatus& status) {
  _cfg = cfg;
  _status = &status;
  _wire = cfg.wire ? cfg.wire : &Wire;
  if (!_wire) {
    setError("no wire");
    return false;
  }
  if (_cfg.i2c_reinit) {
    _wire->begin(_cfg.i2c_sda, _cfg.i2c_scl, (uint32_t)_cfg.i2c_freq);
  }
  _wire->setClock(_cfg.i2c_freq);
  _next_ms = millis();
  _last.has_battery = true;
  _status->health = BatteryHealth::OK;
  _status->last_error[0] = '\0';

  // Basic config: reset then bus/shunt conversion defaults
  _wire->beginTransmission(_cfg.i2c_addr);
  _wire->write(0x00);
  _wire->write(0x80); // reset bit
  _wire->write(0x00);
  _wire->endTransmission();
  delay(1);

  // Minimal calibration not applied; current derived from shunt voltage
  return true;
}

bool Ina219Driver::readReg16(uint8_t reg, int16_t& val) {
  _wire->beginTransmission(_cfg.i2c_addr);
  _wire->write(reg);
  if (_wire->endTransmission(false) != 0) return false;
  if (_wire->requestFrom(_cfg.i2c_addr, 2u) != 2) return false;
  uint8_t msb = _wire->read();
  uint8_t lsb = _wire->read();
  val = (int16_t)((msb << 8) | lsb);
  return true;
}

void Ina219Driver::setError(const char* msg) {
  if (_status) {
    _status->health = BatteryHealth::FAULT;
    strlcpy(_status->last_error, msg, sizeof(_status->last_error));
  }
  _last.has_battery = false;
}

void Ina219Driver::tick(uint32_t now_ms) {
  if (now_ms < _next_ms || !_wire) return;
  _next_ms = now_ms + (_cfg.update_ms ? _cfg.update_ms : 500);

  int16_t vbus_raw = 0;
  int16_t vsh_raw = 0;
  if (!readReg16(0x02, vbus_raw) || !readReg16(0x01, vsh_raw)) {
    if (++_fail >= 3) setError("i2c rd fail");
    return;
  }
  _fail = 0;

  float vbus = ((vbus_raw >> 3) * 4.0f) / 1000.0f; // 4mV LSB
  float vshunt = (vsh_raw * 10.0f) / 1000000.0f;   // 10uV LSB -> V
  float current = NAN;
  if (_cfg.shunt_ohms > 0.0f) {
    current = vshunt / _cfg.shunt_ohms;
  }
  float power = (isfinite(current) ? current : 0.0f) * vbus;

  _last.voltage_v = vbus;
  _last.soc_pct = _cfg.soc_from_voltage && _cfg.v_max > _cfg.v_min
                    ? (std::max(0.0f, std::min(1.0f, (vbus - _cfg.v_min) / (_cfg.v_max - _cfg.v_min))) * 100.0f)
                    : -1.0f;
  _last.current_a = current;
  _last.power_w = power;
  _last.charging_known = false;
  _last.charging = false;
  _last.has_battery = true;
  _status->health = BatteryHealth::OK;
  _status->last_error[0] = '\0';
}

void Ina219Driver::read(BatteryReadings& out) {
  out = _last;
}

#endif
