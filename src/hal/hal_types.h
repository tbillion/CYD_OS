#pragma once
#include <stdint.h>

enum class BoardId : uint8_t {
  UNKNOWN = 0,
  CYD_2432S028R,
  CYD_2432S028C,
  CYD_2432S022C,
  CYD_2432S032,
  CYD_3248S035,
  CYD_ESP32_32E_35,
  CYD_4827S043,
  CYD_8048S050,
  CYD_8048S070,
  CYD_WAVESHARE_S3_LCD7,
  CYD_S3_VARIANT
};

enum class TouchType : uint8_t {
  NONE = 0,
  RESISTIVE,
  CAPACITIVE,
  XPT2046,
  GT911,
  FT6X36,
  STMPE610,
  NS2009,
  ADC_RESISTIVE
};

enum class DisplayBusType : uint8_t {
  SPI = 0,
  RGB = 1
};

enum class DisplayDriver : uint8_t {
  UNKNOWN = 0,
  ILI9341,
  ST7789,
  ST7796,
  NV3047,
  RGB_PANEL
};

struct BoardPreset {
  BoardId id;
  const char* name;
  uint16_t width;
  uint16_t height;
  TouchType touch;
  DisplayBusType bus;
  DisplayDriver driver;
  int i2c_sda;
  int i2c_scl;
};
