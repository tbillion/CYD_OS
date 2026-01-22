#pragma once
#include "../battery_types.h"

class BatteryDriver {
public:
  virtual ~BatteryDriver() = default;
  virtual const char* name() const = 0;
  virtual bool init(const BatteryConfig& cfg, BatteryStatus& status) = 0;
  virtual void tick(uint32_t now_ms) = 0;
  virtual void read(BatteryReadings& out) = 0;
};
