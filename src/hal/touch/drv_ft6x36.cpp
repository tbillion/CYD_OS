#include "drv_ft6x36.h"
#if TOUCH_FT6X36
#include <Wire.h>

static constexpr uint8_t REG_TD_STATUS = 0x02;
static constexpr uint8_t REG_P1_XH = 0x03;

bool DrvFt6x36::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg; _cal = cal;
  Wire.begin(_cfg.pin_sda, _cfg.pin_scl);
  Wire.beginTransmission(_cfg.i2c_addr ? _cfg.i2c_addr : 0x38);
  _present = (Wire.endTransmission() == 0);
  return _present;
}

bool DrvFt6x36::probe(String& detail) {
  if (!_present) { detail = "not present"; return false; }
  detail = "FT6X36 ready";
  return true;
}

bool DrvFt6x36::readRaw(TouchPoint& p) {
  if (!_present) return false;
  Wire.beginTransmission(_cfg.i2c_addr ? _cfg.i2c_addr : 0x38);
  Wire.write(REG_TD_STATUS);
  if (Wire.endTransmission(false) != 0) { p.down = false; return true; }
  if (Wire.requestFrom((int)(_cfg.i2c_addr ? _cfg.i2c_addr : 0x38), 5) != 5) { p.down = false; return true; }
  uint8_t n = Wire.read() & 0x0F;
  if (n == 0) { p.down = false; return true; }
  uint16_t x = (Wire.read() & 0x0F) << 8; // P1_XH lower 4 bits of high byte
  x |= Wire.read();
  uint16_t y = (Wire.read() & 0x0F) << 8;
  y |= Wire.read();
  p.x = (int16_t)x; p.y = (int16_t)y; p.z = 0; p.down = true;
  return true;
}
#endif
