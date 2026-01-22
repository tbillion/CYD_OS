#pragma once
#include <Arduino.h>

// Touch driver types recognized at runtime
enum class TouchDriverType : uint8_t {
  NONE = 0,
  XPT2046,
  GT911,
  FT6X36,
  STMPE610,
  NS2009,
  ADC_RESISTIVE
};

struct TouchPoint {
  int16_t x = 0;
  int16_t y = 0;
  int16_t z = 0;   // pressure if available; 0 if not provided
  bool down = false;
};

struct TouchConfig {
  String  type;          // as provided by INI (lower/upper agnostic)
  bool    enabled = false;
  // SPI
  int     spi_host = -1;
  int     pin_sclk = -1;
  int     pin_mosi = -1;
  int     pin_miso = -1;
  int     pin_cs   = -1;
  int     pin_irq  = -1;
  uint32_t spi_freq_hz = 2500000;
  // I2C
  int     pin_sda = -1;
  int     pin_scl = -1;
  uint8_t i2c_addr = 0x38; // common default for FT6X36
  // transforms
  uint8_t rotation = 0;      // 0..3
  bool    swap_xy = false;
  bool    invert_x = false;
  bool    invert_y = false;
  // calibration
  int16_t x_min = -1;
  int16_t x_max = -1;
  int16_t y_min = -1;
  int16_t y_max = -1;
  int16_t z_min = 50;
  bool    irq_active_low = true;
  // display logical geometry for mapping
  uint16_t logical_w = 320;
  uint16_t logical_h = 240;
};
