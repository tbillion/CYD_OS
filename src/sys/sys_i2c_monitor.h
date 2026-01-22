#pragma once
#include <stdint.h>

namespace SysI2CMon {
  void init();
  void onTx(uint32_t bytes);
  void onRx(uint32_t bytes);
  uint32_t txBytes();
  uint32_t rxBytes();
  uint16_t deviceCount();
  void setDeviceCount(uint16_t n);
  bool txPulse();
  bool rxPulse();
}
