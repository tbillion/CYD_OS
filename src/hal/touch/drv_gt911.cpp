#include "drv_gt911.h"
#if TOUCH_GT911
#include <Wire.h>
#if __has_include(<lgfx/v1_touch/Touch_GT911.hpp>)
  #include <lgfx/v1_touch/Touch_GT911.hpp>
  #define HAS_LGFX_GT911 1
#else
  #define HAS_LGFX_GT911 0
#endif

bool DrvGt911::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg; _cal = cal;
  if (!HAS_LGFX_GT911) {
    Serial.println("[Touch][GT911] driver not available in this build");
    return false;
  }
  Wire.begin(_cfg.pin_sda, _cfg.pin_scl);
  // Use LGFX helper to probe; actual read happens through Wire directly.
  lgfx::v1::Touch_GT911 gt;
  auto tcfg = gt.config();
  tcfg.i2c_port = 0;
  tcfg.i2c_addr = _cfg.i2c_addr ? _cfg.i2c_addr : 0x5D;
  tcfg.pin_sda = _cfg.pin_sda;
  tcfg.pin_scl = _cfg.pin_scl;
  tcfg.pin_int = _cfg.pin_irq;
  tcfg.pin_rst = _cfg.pin_cs; // some boards reuse CS as reset
  tcfg.bus_shared = false;
  tcfg.freq = 400000;
  tcfg.x_min = 0; tcfg.x_max = _cfg.logical_w - 1;
  tcfg.y_min = 0; tcfg.y_max = _cfg.logical_h - 1;
  gt.config(tcfg);
  _present = gt.init();
  return _present;
}

bool DrvGt911::probe(String& detail) {
  if (!_present) { detail = "not present"; return false; }
  detail = "GT911 ready";
  return true;
}

bool DrvGt911::readRaw(TouchPoint& p) {
  if (!_present) return false;
  // Simple poll: GT911 data register 0x814E
  Wire.beginTransmission(_cfg.i2c_addr ? _cfg.i2c_addr : 0x5D);
  Wire.write(0x81);
  Wire.write(0x4E);
  if (Wire.endTransmission(false) != 0) { p.down = false; return true; }
  if (Wire.requestFrom((int)(_cfg.i2c_addr ? _cfg.i2c_addr : 0x5D), 5) != 5) { p.down = false; return true; }
  uint8_t status = Wire.read();
  if ((status & 0x80) == 0) { p.down = false; return true; }
  uint8_t n = status & 0x0F;
  if (n == 0) { p.down = false; return true; }
  uint16_t x = Wire.read() | (Wire.read() << 8);
  uint16_t y = Wire.read() | (Wire.read() << 8);
  p.x = (int16_t)x; p.y = (int16_t)y; p.z = 0; p.down = true;
  return true;
}
#endif
