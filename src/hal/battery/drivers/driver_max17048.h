#pragma once
#include "driver_base.h"

#if HAL_BATTERY_DRIVER_MAX1704X
class Max17048Driver : public BatteryDriver {
public:
  bool init(const BatteryConfig& cfg, BatteryStatus& status) override;
  void tick(uint32_t now_ms) override;
  void read(BatteryReadings& out) override;
  const char* name() const override { return "max17048"; }

private:
  BatteryConfig _cfg{};
  BatteryStatus* _status = nullptr;
  BatteryReadings _last{};
  TwoWire* _wire = nullptr;
  uint8_t _fail_count = 0;
  uint32_t _next_ms = 0;

  bool readReg16(uint8_t reg, uint16_t& val);
  void setError(const char* msg);
};
#endif
