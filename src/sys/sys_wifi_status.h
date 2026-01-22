#pragma once
#include <stdint.h>

// RSSI provider (no web services)
namespace SysWiFiStatus {
  void init();
  int rssi();
}
