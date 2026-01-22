#include "drv_stmpe610.h"
#if TOUCH_STMPE610

bool DrvStmpe610::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg; _cal = cal;
  Serial.println("[Touch][STMPE610] driver stub: not implemented");
  return false;
}

bool DrvStmpe610::probe(String& detail) {
  detail = "not implemented";
  return false;
}

bool DrvStmpe610::readRaw(TouchPoint& p) {
  (void)p;
  return false;
}
#endif
