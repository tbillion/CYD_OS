#pragma once

// =============================
// Compile-time feature flags
// =============================
// Set to 0 to remove code at build time.
// Hard rule: project MUST compile with ONLY FEATURE_LVGL enabled.

#ifndef FEATURE_LVGL
  #define FEATURE_LVGL 1
#endif

#ifndef FEATURE_TOUCH
  #define FEATURE_TOUCH 1
#endif

#ifndef LED_HAL
  #define LED_HAL 1
#endif

#ifndef LED_RGB
  #define LED_RGB 1
#endif

#ifndef FEATURE_FIRST_RUN_SELECT
  #define FEATURE_FIRST_RUN_SELECT 1
#endif

#ifndef FEATURE_BOOT_PROGRESS
  #define FEATURE_BOOT_PROGRESS 1
#endif

#ifndef FEATURE_STATUS_BAR
  #define FEATURE_STATUS_BAR 1
#endif

#ifndef FEATURE_WIFI_STATUS
  #define FEATURE_WIFI_STATUS 1
#endif

#ifndef FEATURE_I2C_MONITOR
  #define FEATURE_I2C_MONITOR 1
#endif

#ifndef FEATURE_BATTERY_MONITOR
  #define FEATURE_BATTERY_MONITOR 1
#endif

#ifndef HAL_BATTERY
  #define HAL_BATTERY 1
#endif

#ifndef HAL_BATTERY_DRIVER_MAX1704X
  #define HAL_BATTERY_DRIVER_MAX1704X 1
#endif

#ifndef HAL_BATTERY_DRIVER_BQ27441
  #define HAL_BATTERY_DRIVER_BQ27441 0
#endif

#ifndef HAL_BATTERY_DRIVER_INA219
  #define HAL_BATTERY_DRIVER_INA219 1
#endif

#ifndef HAL_BATTERY_DRIVER_INA226
  #define HAL_BATTERY_DRIVER_INA226 0
#endif

#ifndef HAL_BATTERY_DRIVER_LC709203F
  #define HAL_BATTERY_DRIVER_LC709203F 1
#endif

#ifndef HAL_BATTERY_DRIVER_AXP192
  #define HAL_BATTERY_DRIVER_AXP192 0
#endif

#ifndef HAL_BATTERY_DRIVER_AXP2101
  #define HAL_BATTERY_DRIVER_AXP2101 0
#endif

#ifndef DIAG_BATTERY
  #define DIAG_BATTERY 0
#endif

#ifndef HAL_SD_ENABLED
  #define HAL_SD_ENABLED 1
#endif

#ifndef DEBUG_SD
  #define DEBUG_SD 0
#endif

#ifndef DEBUG_SD_DIAG
  #define DEBUG_SD_DIAG 0
#endif

#ifndef FEATURE_CLOCK
  #define FEATURE_CLOCK 1
#endif

// HAL enable gates (compile-out heavy deps)
#ifndef HAL_DISPLAY_ENABLED
  #define HAL_DISPLAY_ENABLED FEATURE_LVGL
#endif
#ifndef HAL_TOUCH_ENABLED
  #define HAL_TOUCH_ENABLED FEATURE_TOUCH
#endif
#ifndef HAL_LED_ENABLED
  #define HAL_LED_ENABLED 1
#endif
#ifndef HAL_SD_ENABLED
  #define HAL_SD_ENABLED 1
#endif
#ifndef HAL_POWER_ENABLED
  #define HAL_POWER_ENABLED 1
#endif

// Graphics diagnostics (default off unless explicitly enabled per-env)
#ifndef DIAG_LVGL
  #define DIAG_LVGL 0
#endif
#ifndef DIAG_TFT
  #define DIAG_TFT 0
#endif

// Diag gates
#ifndef DEBUG_DISPLAY_DIAG
  #define DEBUG_DISPLAY_DIAG DIAG_TFT
#endif
#ifndef DEBUG_TOUCH_DIAG
  #define DEBUG_TOUCH_DIAG 0
#endif
#ifndef DEBUG_SD_DIAG
  #define DEBUG_SD_DIAG 0
#endif
#ifndef DEBUG_SYSTEM_DIAG
  #define DEBUG_SYSTEM_DIAG 0
#endif
// =============================
// Display Driver Support (compile-time gating)
// =============================
// Only enable drivers that match your hardware.
// The project MUST compile with at least one panel enabled.

#ifndef FEATURE_PANEL_ILI9341
  #define FEATURE_PANEL_ILI9341 1
#endif

#ifndef FEATURE_PANEL_ST7789
  #define FEATURE_PANEL_ST7789 1
#endif

#ifndef FEATURE_PANEL_ST7796
  #define FEATURE_PANEL_ST7796 1
#endif

#ifndef FEATURE_PANEL_NV3047
  #define FEATURE_PANEL_NV3047 1
#endif

#ifndef FEATURE_PANEL_RGB
  #define FEATURE_PANEL_RGB 1
#endif