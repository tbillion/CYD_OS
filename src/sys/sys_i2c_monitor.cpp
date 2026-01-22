#include "sys_i2c_monitor.h"
#include "../../include/config_features.h"

#if FEATURE_I2C_MONITOR
#include <Arduino.h>

namespace SysI2CMon {
  static volatile uint32_t s_tx = 0;
  static volatile uint32_t s_rx = 0;
  static volatile uint16_t s_dev = 0;
  static volatile uint32_t s_txAt = 0;
  static volatile uint32_t s_rxAt = 0;

  void init() {}
  void onTx(uint32_t bytes) { s_tx += bytes; s_txAt = millis(); }
  void onRx(uint32_t bytes) { s_rx += bytes; s_rxAt = millis(); }
  uint32_t txBytes() { return s_tx; }
  uint32_t rxBytes() { return s_rx; }
  uint16_t deviceCount() { return s_dev; }
  void setDeviceCount(uint16_t n) { s_dev = n; }
  bool txPulse() { return (millis() - s_txAt) < 150; }
  bool rxPulse() { return (millis() - s_rxAt) < 150; }
}
#else
namespace SysI2CMon {
  void init() {}
  void onTx(uint32_t) {}
  void onRx(uint32_t) {}
  uint32_t txBytes() { return 0; }
  uint32_t rxBytes() { return 0; }
  uint16_t deviceCount() { return 0; }
  void setDeviceCount(uint16_t) {}
  bool txPulse() { return false; }
  bool rxPulse() { return false; }
}
#endif
