#pragma once
#include "touch_driver_base.h"

#ifndef TOUCH_NS2009
#define TOUCH_NS2009 0
#endif

#if TOUCH_NS2009
class DrvNs2009 : public ITouchDriver {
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
