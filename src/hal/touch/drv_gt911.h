#pragma once
#include "touch_driver_base.h"

#ifndef TOUCH_GT911
#define TOUCH_GT911 0
#endif

#if TOUCH_GT911
class DrvGt911 : public ITouchDriver {
public:
  bool begin(const TouchConfig& cfg, const TouchCalibration& cal) override;
  bool readRaw(TouchPoint& p) override;
  bool probe(String& detail) override;
  void stop() override {}
private:
  TouchConfig _cfg;
  TouchCalibration _cal;
  bool _present = false;
};
#endif
