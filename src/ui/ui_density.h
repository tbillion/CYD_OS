#pragma once
#include <stdint.h>

struct UiDensity {
  uint8_t pad;
  uint8_t gap;
  uint16_t status_h;
  uint16_t font;
};

UiDensity ui_density_for(uint16_t w, uint16_t h);
