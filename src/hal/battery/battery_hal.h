#pragma once
#include "battery_types.h"

#if HAL_BATTERY
bool battery_init(const BatteryConfig& cfg);
void battery_tick(uint32_t now_ms);
bool battery_has_battery();
float battery_voltage_v();
float battery_soc_pct();
float battery_current_a();
float battery_power_w();
bool battery_charging();
const char* battery_backend_name();
BatteryStatus battery_status();
#if DIAG_BATTERY
void battery_diag_run(uint32_t ms = 2000);
#endif
#else
inline bool battery_init(const BatteryConfig&) { return false; }
inline void battery_tick(uint32_t) {}
inline bool battery_has_battery() { return false; }
inline float battery_voltage_v() { return 0.0f; }
inline float battery_soc_pct() { return -1.0f; }
inline float battery_current_a() { return NAN; }
inline float battery_power_w() { return NAN; }
inline bool battery_charging() { return false; }
inline const char* battery_backend_name() { return "disabled"; }
inline BatteryStatus battery_status() { return BatteryStatus{}; }
#endif
