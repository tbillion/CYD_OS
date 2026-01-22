#include "battery_hal.h"

#if HAL_BATTERY
#include <Arduino.h>
#include <memory>
#include <string.h>
#include "drivers/driver_base.h"
#include "drivers/driver_adc.h"
#if HAL_BATTERY_DRIVER_MAX1704X
#include "drivers/driver_max17048.h"
#endif
#if HAL_BATTERY_DRIVER_LC709203F
#include "drivers/driver_lc709203f.h"
#endif
#if HAL_BATTERY_DRIVER_INA219
#include "drivers/driver_ina219.h"
#endif

static BatteryConfig g_cfg;
static BatteryStatus g_status;
static BatteryReadings g_readings;
static std::unique_ptr<BatteryDriver> g_drv;

static BatteryDriver* makeDriver(const BatteryConfig& cfg) {
  if (!cfg.enabled || cfg.backend == BatteryBackend::NONE) return nullptr;
  if (cfg.backend == BatteryBackend::ADC_DIVIDER) {
    return new AdcDividerDriver();
  }
  if (cfg.backend == BatteryBackend::I2C_GAUGE) {
    switch (cfg.chip) {
      case BatteryChip::MAX1704X:
      #if HAL_BATTERY_DRIVER_MAX1704X
        return new Max17048Driver();
      #else
        log_w("Battery: MAX1704X driver disabled at build");
        return nullptr;
      #endif
      case BatteryChip::LC709203F:
      #if HAL_BATTERY_DRIVER_LC709203F
        return new Lc709203fDriver();
      #else
        log_w("Battery: LC709203F driver disabled at build");
        return nullptr;
      #endif
      case BatteryChip::INA219:
      #if HAL_BATTERY_DRIVER_INA219
        return new Ina219Driver();
      #else
        log_w("Battery: INA219 driver disabled at build");
        return nullptr;
      #endif
      case BatteryChip::BQ27441:
      case BatteryChip::INA226:
      case BatteryChip::AXP192:
      case BatteryChip::AXP2101:
        log_w("Battery: driver not implemented");
        return nullptr;
      default:
        return nullptr;
    }
  }
  return nullptr;
}

bool battery_init(const BatteryConfig& cfg) {
  g_cfg = cfg;
  g_status = BatteryStatus{};
  g_readings = BatteryReadings{};
  g_drv.reset();

  if (!cfg.enabled || cfg.backend == BatteryBackend::NONE) {
    g_status.health = BatteryHealth::UNKNOWN;
    strlcpy(g_status.last_error, "disabled", sizeof(g_status.last_error));
    return false;
  }

  g_drv.reset(makeDriver(cfg));
  if (!g_drv) {
    g_status.health = BatteryHealth::FAULT;
    strlcpy(g_status.last_error, "no driver", sizeof(g_status.last_error));
    return false;
  }
  bool ok = g_drv->init(cfg, g_status);
  if (!ok) {
    if (g_status.last_error[0] == '\0') strlcpy(g_status.last_error, "init fail", sizeof(g_status.last_error));
    return false;
  }
  Serial.printf("[Battery] backend=%s chip=%d update=%ums i2c=0x%02X/%d/%d freq=%uHz divider=%.2f\n",
                battery_backend_name(), (int)cfg.chip, (unsigned)cfg.update_ms,
                cfg.i2c_addr, cfg.i2c_sda, cfg.i2c_scl, (unsigned)cfg.i2c_freq,
                cfg.divider_ratio);
  return true;
}

void battery_tick(uint32_t now_ms) {
  if (!g_drv) return;
  g_drv->tick(now_ms);
  g_drv->read(g_readings);
}

bool battery_has_battery() { return g_readings.has_battery; }
float battery_voltage_v() { return g_readings.voltage_v; }
float battery_soc_pct() { return g_readings.soc_pct; }
float battery_current_a() { return g_readings.current_a; }
float battery_power_w() { return g_readings.power_w; }
bool battery_charging() { return g_readings.charging_known && g_readings.charging; }
const char* battery_backend_name() {
  if (!g_drv) return "none";
  return g_drv->name();
}
BatteryStatus battery_status() { return g_status; }

#if DIAG_BATTERY
void battery_diag_run(uint32_t ms) {
  const uint32_t end_at = millis() + ms;
  while (millis() < end_at) {
    battery_tick(millis());
    BatteryStatus st = battery_status();
    if (st.health == BatteryHealth::FAULT) {
      Serial.printf("[BATT] FAULT %s backend=%s\n", st.last_error, battery_backend_name());
    } else {
      Serial.printf("[BATT] V=%.3fV SOC=%.1f%% I=%.3fA CHG=%d backend=%s\n",
                    battery_voltage_v(), battery_soc_pct(),
                    battery_current_a(), battery_charging() ? 1 : 0,
                    battery_backend_name());
    }
    delay(200);
    yield();
  }
}
#endif

#endif
