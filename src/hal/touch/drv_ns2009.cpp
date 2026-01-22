#include "drv_ns2009.h"
#if TOUCH_NS2009

bool DrvNs2009::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg; _cal = cal;
  Serial.println("[Touch][NS2009] driver stub: not implemented");
  return false;
}

bool DrvNs2009::probe(String& detail) {
  detail = "not implemented";
  return false;
}

bool DrvNs2009::readRaw(TouchPoint& p) {
  (void)p;
  return false;
}
#endif
