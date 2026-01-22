#include "ui_density.h"

UiDensity ui_density_for(uint16_t w, uint16_t h) {
  const uint32_t area = (uint32_t)w * (uint32_t)h;
  // Compact presets
  if (area <= (320*240u) || area <= (240*320u)) {
    return { 4, 4, 24, 14 };
  }
  if (area <= (480*320u)) {
    return { 6, 6, 28, 16 };
  }
  // Large
  return { 10, 10, 36, 18 };
}
