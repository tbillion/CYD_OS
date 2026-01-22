#include "hal_variants.h"
#include <string.h>

static const BoardPreset kPresets[] = {
  { BoardId::CYD_2432S028R, "ESP32-2432S028R", 320, 240, TouchType::RESISTIVE, DisplayBusType::SPI, DisplayDriver::ILI9341, 21, 22 },
  { BoardId::CYD_2432S028C, "ESP32-2432S028C", 320, 240, TouchType::CAPACITIVE, DisplayBusType::SPI, DisplayDriver::ILI9341, 21, 22 },
  { BoardId::CYD_2432S022C, "ESP32-2432S022C", 240, 320, TouchType::CAPACITIVE, DisplayBusType::SPI, DisplayDriver::ST7789, 21, 22 },
  { BoardId::CYD_2432S032,  "ESP32-2432S032",  320, 240, TouchType::CAPACITIVE, DisplayBusType::SPI, DisplayDriver::ILI9341, 21, 22 },
  { BoardId::CYD_3248S035,  "ESP32-3248S035",  480, 320, TouchType::CAPACITIVE, DisplayBusType::SPI, DisplayDriver::ST7796, 21, 22 },
  // LCDwiki 3.5" ESP32-32E (E32R35T/N35T): ST7796 + XPT2046 on HSPI, default I2C on 32/25
  { BoardId::CYD_ESP32_32E_35, "ESP32-32E-3.5", 480, 320, TouchType::RESISTIVE, DisplayBusType::SPI, DisplayDriver::ST7796, 32, 25 },
  // Waveshare ESP32-S3 Touch LCD 7" (RGB, GT911). Backlight/reset via CH422G expander (not GPIO-controlled here).
  { BoardId::CYD_WAVESHARE_S3_LCD7, "Waveshare-ESP32S3-LCD7", 800, 480, TouchType::CAPACITIVE, DisplayBusType::RGB, DisplayDriver::RGB_PANEL, 8, 9 },
  { BoardId::CYD_4827S043,  "ESP32-4827S043",  480, 272, TouchType::CAPACITIVE, DisplayBusType::SPI, DisplayDriver::NV3047, 17, 18 },
  { BoardId::CYD_8048S050,  "ESP32-8048S050",  800, 480, TouchType::CAPACITIVE, DisplayBusType::RGB, DisplayDriver::RGB_PANEL, 19, 20 },
  { BoardId::CYD_8048S070,  "ESP32-8048S070",  800, 480, TouchType::CAPACITIVE, DisplayBusType::RGB, DisplayDriver::RGB_PANEL, 19, 20 },
  { BoardId::CYD_S3_VARIANT,"ESP32-S3 CYD variants", 800, 480, TouchType::CAPACITIVE, DisplayBusType::RGB, DisplayDriver::RGB_PANEL, 4, 5 },
};

const BoardPreset* hal_getPresetTable(size_t* outCount) {
  if (outCount) *outCount = sizeof(kPresets) / sizeof(kPresets[0]);
  return kPresets;
}

const BoardPreset* hal_findPresetById(BoardId id) {
  for (size_t i = 0; i < sizeof(kPresets) / sizeof(kPresets[0]); i++) {
    if (kPresets[i].id == id) return &kPresets[i];
  }
  return nullptr;
}

const BoardPreset* hal_findPresetByName(const char* name) {
  if (!name) return nullptr;
  for (size_t i = 0; i < sizeof(kPresets) / sizeof(kPresets[0]); i++) {
    if (strcmp(kPresets[i].name, name) == 0) return &kPresets[i];
  }
  return nullptr;
}
