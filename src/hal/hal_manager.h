#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "hal_types.h"
#include "../sys/sys_config.h"

class HalManager {
public:
  static HalManager& instance();

  bool cpuInit();
  bool fsInit();
  bool touchInit(const SysConfig& cfg);
  bool wifiInit();
  bool i2cInit(const SysConfig& cfg);

  bool psramAvailable() const { return _psram; }

  // WiFi RSSI (optional)
  int wifiRssi() const;

  // I2C hooks (optional)
  void i2cOnTx(uint32_t bytes);
  void i2cOnRx(uint32_t bytes);

private:
  HalManager() = default;

  bool _psram = false;
};
