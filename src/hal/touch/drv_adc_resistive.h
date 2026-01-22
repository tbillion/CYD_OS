#pragma once
#include "touch_driver_base.h"

#ifndef TOUCH_ADC_RESISTIVE
#define TOUCH_ADC_RESISTIVE 0
#endif

#if TOUCH_ADC_RESISTIVE
class DrvAdcResistive : public ITouchDriver {
public:
  bool begin(const TouchConfig& cfg, const TouchCalibration& cal) override;
  bool readRaw(TouchPoint& p) override;
  bool probe(String& detail) override;
  void stop() override {}
private:
  TouchConfig _cfg;
  TouchCalibration _cal;
};
#endif
