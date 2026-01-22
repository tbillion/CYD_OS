#pragma once
#include <stdint.h>

namespace SysClock {
  void init();
  void tick();
  void getHHMM(char out[6]);
  void getHHMMSS(char out[9]);
}
