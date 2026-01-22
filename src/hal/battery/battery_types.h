#pragma once
#include <stdint.h>
#include <math.h>
#include <Wire.h>
#include "config_features.h"

#ifndef HAL_BATTERY
#define HAL_BATTERY 1
#endif
#ifndef DIAG_BATTERY
#define DIAG_BATTERY 0
#endif

// Compile-time driver flags defaulted in config_features.h
#ifndef HAL_BATTERY_DRIVER_MAX1704X
#define HAL_BATTERY_DRIVER_MAX1704X 0
#endif
#ifndef HAL_BATTERY_DRIVER_BQ27441
#define HAL_BATTERY_DRIVER_BQ27441 0
#endif
#ifndef HAL_BATTERY_DRIVER_INA219
#define HAL_BATTERY_DRIVER_INA219 0
#endif
#ifndef HAL_BATTERY_DRIVER_INA226
#define HAL_BATTERY_DRIVER_INA226 0
#endif
#ifndef HAL_BATTERY_DRIVER_LC709203F
#define HAL_BATTERY_DRIVER_LC709203F 0
#endif
#ifndef HAL_BATTERY_DRIVER_AXP192
#define HAL_BATTERY_DRIVER_AXP192 0
#endif
#ifndef HAL_BATTERY_DRIVER_AXP2101
#define HAL_BATTERY_DRIVER_AXP2101 0
#endif

enum class BatteryBackend : uint8_t {
  NONE = 0,
  ADC_DIVIDER,
  I2C_GAUGE,
};

enum class BatteryChip : uint8_t {
  UNKNOWN = 0,
  MAX1704X,
  BQ27441,
  LC709203F,
  INA219,
  INA226,
  AXP192,
  AXP2101,
};

enum class BatteryHealth : uint8_t {
  UNKNOWN = 0,
  OK,
  WARN,
  FAULT,
};

struct BatteryStatus {
  BatteryHealth health = BatteryHealth::UNKNOWN;
  char last_error[64] = {0};
};

struct BatteryReadings {
  float voltage_v = NAN;
  float soc_pct = -1.0f;
  float current_a = NAN;
  float power_w = NAN;
  bool has_battery = false;
  bool charging_known = false;
  bool charging = false;
};

struct BatteryConfig {
  BatteryBackend backend = BatteryBackend::NONE;
  BatteryChip chip = BatteryChip::UNKNOWN;
  bool enabled = false;

  // ADC
  int adc_pin = -1;
  int adc_atten = 3;
  float divider_ratio = 2.0f;
  float v_min = 3.2f;
  float v_max = 4.2f;
  uint8_t samples = 15;
  float ema_alpha = 0.15f;
  uint16_t update_ms = 500;

  // I2C
  int i2c_addr = 0x36;
  int i2c_sda = -1;
  int i2c_scl = -1;
  uint32_t i2c_freq = 400000;
  float shunt_ohms = 0.1f;
  float sense_mv_fullscale = 100.0f;
  bool soc_from_voltage = false;
  bool i2c_reinit = false;
  TwoWire* wire = nullptr; // shared bus handle (not owned)
};
