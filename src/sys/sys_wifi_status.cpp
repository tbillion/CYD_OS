#include "sys_wifi_status.h"
#include "../../include/config_features.h"

#if FEATURE_WIFI_STATUS
#include <WiFi.h>

namespace SysWiFiStatus {
  void init() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
  }

  int rssi() {
    if (WiFi.status() == WL_CONNECTED) return WiFi.RSSI();
    return -127;
  }
}
#else
namespace SysWiFiStatus {
  void init() {}
  int rssi() { return -127; }
}
#endif
