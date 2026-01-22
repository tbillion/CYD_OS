#pragma once
#include "touch_driver_base.h"

#ifndef TOUCH_STMPE610
#define TOUCH_STMPE610 0
#endif

#if TOUCH_STMPE610
class DrvStmpe610 : public ITouchDriver {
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
