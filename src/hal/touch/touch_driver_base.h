#pragma once
#include "touch_types.h"
#include "touch_calibration.h"

class ITouchDriver {
public:
  virtual ~ITouchDriver() = default;
  virtual bool begin(const TouchConfig& cfg, const TouchCalibration& cal) = 0;
  virtual bool readRaw(TouchPoint& p) = 0; // p.down=false when not pressed
  virtual bool probe(String& detail) = 0;
  virtual void stop() {}
};
