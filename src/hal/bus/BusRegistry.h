#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

// Provide fallbacks so builds don't fail if specific host macros are absent on a given core.
#ifndef SPI3_HOST
  #define SPI3_HOST 3
#endif
#ifndef FSPI_HOST
  #define FSPI_HOST SPI3_HOST
#endif
#ifndef VSPI_HOST
  #define VSPI_HOST FSPI_HOST
#endif
#ifndef HSPI_HOST
  #define HSPI_HOST 2
#endif
#ifndef SPI2_HOST
  #define SPI2_HOST HSPI_HOST
#endif

struct SpiRequest {
#if defined(SPI3_HOST)
  int host = SPI3_HOST;
#elif defined(FSPI_HOST)
  int host = FSPI_HOST;
#elif defined(VSPI_HOST)
  int host = VSPI_HOST;
#else
  int host = 0;
#endif
  int pin_sclk = -1;
  int pin_miso = -1;
  int pin_mosi = -1;
  int pin_cs = -1;
};

class BusRegistry {
public:
  BusRegistry() = default;
  static BusRegistry& instance();
  SPIClass* getSpi(const SpiRequest& req);
  TwoWire* getI2c(int sda, int scl, uint32_t freq);

private:
  bool _vspiBegun = false;
  bool _hspiBegun = false;
  bool _i2cBegun = false;
};
