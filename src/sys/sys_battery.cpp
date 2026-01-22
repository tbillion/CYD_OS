#include "sys_battery.h"
#include "../../include/config_features.h"
#include "../hal/battery/battery_hal.h"
#include <math.h>

#if FEATURE_BATTERY_MONITOR && HAL_BATTERY
namespace SysBattery {
  void init() {}

  float voltage() {
    float v = battery_voltage_v();
    if (!isfinite(v)) return 0.0f;
    return v;
  }

  int percent() {
    float soc = battery_soc_pct();
    if (soc >= 0.0f && soc <= 100.0f) return (int)(soc + 0.5f);
    float v = voltage();
    if (v <= 0.01f) return 0;
    float p = (v - 3.2f) / (4.2f - 3.2f);
    if (p < 0) p = 0;
    if (p > 1) p = 1;
    return (int)(p * 100.0f + 0.5f);
  }
}
#else
namespace SysBattery {
  void init() {}
  float voltage() { return 0.0f; }
  int percent() { return 0; }
}
#endif
