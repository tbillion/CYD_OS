#include "driver_lc709203f.h"

#if HAL_BATTERY_DRIVER_LC709203F
#include <Arduino.h>
#include <math.h>
#include <string.h>

bool Lc709203fDriver::init(const BatteryConfig& cfg, BatteryStatus& status) {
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
  return true;
}

bool Lc709203fDriver::readReg16(uint8_t reg, uint16_t& val) {
  _wire->beginTransmission(_cfg.i2c_addr);
  _wire->write(reg);
  if (_wire->endTransmission(false) != 0) return false;
  if (_wire->requestFrom(_cfg.i2c_addr, 2u) != 2) return false;
  uint8_t lsb = _wire->read();
  uint8_t msb = _wire->read();
  val = (uint16_t(msb) << 8) | lsb;
  return true;
}

void Lc709203fDriver::setError(const char* msg) {
  if (_status) {
    _status->health = BatteryHealth::FAULT;
    strlcpy(_status->last_error, msg, sizeof(_status->last_error));
  }
  _last.has_battery = false;
}

void Lc709203fDriver::tick(uint32_t now_ms) {
  if (now_ms < _next_ms || !_wire) return;
  _next_ms = now_ms + (_cfg.update_ms ? _cfg.update_ms : 500);

  uint16_t vraw = 0, socraw = 0;
  if (!readReg16(0x09, vraw) || !readReg16(0x0F, socraw)) {
    if (++_fail >= 3) setError("i2c rd fail");
    return;
  }
  _fail = 0;

  float voltage = vraw / 1000.0f;   // Approx: register in millivolts
  float soc = socraw / 512.0f;      // Approx: RSOC register, 0.01% units
  if (_cfg.soc_from_voltage && _cfg.v_max > _cfg.v_min) {
    soc = (voltage - _cfg.v_min) / (_cfg.v_max - _cfg.v_min);
    if (soc < 0) soc = 0;
    if (soc > 1) soc = 1;
    soc *= 100.0f;
  }

  _last.voltage_v = voltage;
  _last.soc_pct = soc;
  _last.current_a = NAN;
  _last.power_w = NAN;
  _last.charging_known = false;
  _last.charging = false;
  _last.has_battery = true;
  _status->health = BatteryHealth::OK;
  _status->last_error[0] = '\0';
}

void Lc709203fDriver::read(BatteryReadings& out) {
  out = _last;
}

#endif
