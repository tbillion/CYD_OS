#pragma once
#include "touch_driver_base.h"

#ifndef TOUCH_FT6X36
#define TOUCH_FT6X36 0
#endif

#if TOUCH_FT6X36
class DrvFt6x36 : public ITouchDriver {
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
