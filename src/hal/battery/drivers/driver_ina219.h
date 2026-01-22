#pragma once
#include "driver_base.h"

#if HAL_BATTERY_DRIVER_INA219
class Ina219Driver : public BatteryDriver {
public:
  bool init(const BatteryConfig& cfg, BatteryStatus& status) override;
  void tick(uint32_t now_ms) override;
  void read(BatteryReadings& out) override;
  const char* name() const override { return "ina219"; }

private:
  BatteryConfig _cfg{};
  BatteryStatus* _status = nullptr;
  BatteryReadings _last{};
  TwoWire* _wire = nullptr;
  uint8_t _fail = 0;
  uint32_t _next_ms = 0;

  bool readReg16(uint8_t reg, int16_t& val);
  void setError(const char* msg);
};
#endif
