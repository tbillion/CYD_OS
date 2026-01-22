#include "drv_adc_resistive.h"
#if TOUCH_ADC_RESISTIVE

bool DrvAdcResistive::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg; _cal = cal;
  Serial.println("[Touch][ADC] driver stub: not implemented");
  return false;
}

bool DrvAdcResistive::probe(String& detail) {
  detail = "not implemented";
  return false;
}

bool DrvAdcResistive::readRaw(TouchPoint& p) {
  (void)p;
  return false;
}
#endif
