#pragma once
#include <stdint.h>

// =============================
// Model-level configuration defaults
// =============================
// Keep this header "application-facing". HAL reads these defaults unless overridden
// by config.json.

// Battery monitoring (optional)
namespace BatteryModel {
  // Set to -1 to disable at runtime even if FEATURE_BATTERY_MONITOR=1.
  static constexpr int ADC_PIN = 34;
  // Voltage divider: Vbat -> (R1 to VBAT, R2 to GND) -> ADC
  static constexpr float R1_OHMS = 100000.0f;
  static constexpr float R2_OHMS = 100000.0f;
  // ADC reference correction (board-specific). Adjust after calibration.
  static constexpr float ADC_SCALE = 1.0f;
  // Li-ion typical range
  static constexpr float V_MIN = 3.20f;
  static constexpr float V_MAX = 4.20f;
}

// Clock / time
namespace ClockModel {
  // If true, will attempt SNTP time sync (requires WiFi connection handled by user code).
  static constexpr bool ENABLE_NTP_SYNC = false;
  static constexpr const char* TZ = "CST6CDT,M3.2.0/2,M11.1.0/2"; // America/Chicago
  static constexpr bool SHOW_SECONDS = false;
}

// I2C defaults if user code doesn't change it
namespace I2CModel {
  static constexpr uint32_t FREQ_HZ = 400000;
}
