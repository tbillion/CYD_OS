#include "sys_clock.h"
#include "../../include/config_features.h"
#include "../../include/config_model.h"

#if FEATURE_CLOCK
#include <Arduino.h>
#include <time.h>

namespace SysClock {
  static bool s_inited = false;
  void init() {
    setenv("TZ", ClockModel::TZ, 1);
    tzset();
    s_inited = true;
  }

  void tick() {
    // Hook for optional SNTP later.
  }

  void getHHMM(char out[6]) {
    if (!s_inited) init();
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(out, 6, "%02d:%02d", t.tm_hour, t.tm_min);
  }

  void getHHMMSS(char out[9]) {
    if (!s_inited) init();
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(out, 9, "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  }
}
#else
namespace SysClock {
  void init() {}
  void tick() {}
  void getHHMM(char out[6]) { out[0]='-'; out[1]='-'; out[2]=':'; out[3]='-'; out[4]='-'; out[5]=0; }
  void getHHMMSS(char out[9]) { out[0]='-'; out[1]='-'; out[2]=':'; out[3]='-'; out[4]='-'; out[5]=':'; out[6]='-'; out[7]='-'; out[8]=0; }
}
#endif
