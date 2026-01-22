#pragma once
#include "driver_base.h"

class AdcDividerDriver : public BatteryDriver {
public:
  bool init(const BatteryConfig& cfg, BatteryStatus& status) override;
  void tick(uint32_t now_ms) override;
  void read(BatteryReadings& out) override;
  const char* name() const override;

private:
  BatteryConfig _cfg{};
  BatteryStatus* _status = nullptr;
  BatteryReadings _last{};
  uint32_t _last_ms = 0;
  uint32_t _next_sample_ms = 0;
  bool _have_sample = false;

  float sampleVoltageRaw();
  float estimateSoc(float v) const;
};
