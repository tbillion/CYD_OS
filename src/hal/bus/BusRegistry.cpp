#include "BusRegistry.h"

BusRegistry& BusRegistry::instance() {
  static BusRegistry g_bus;
  return g_bus;
}

SPIClass* BusRegistry::getSpi(const SpiRequest& req) {
  #if defined(HSPI_HOST) || defined(SPI2_HOST)
  if (
    #if defined(HSPI_HOST)
    req.host == HSPI_HOST
    #endif
    #if defined(HSPI_HOST) && defined(SPI2_HOST)
    ||
    #endif
    #if defined(SPI2_HOST)
    req.host == SPI2_HOST
    #endif
  ) {
#if defined(SPI1)
    SPIClass* bus = &SPI1;
#else
    static SPIClass hspi(HSPI);
    SPIClass* bus = &hspi;
#endif
    if (!_hspiBegun) {
      if (req.pin_sclk < 0 || req.pin_miso < 0 || req.pin_mosi < 0) bus->begin();
      else bus->begin(req.pin_sclk, req.pin_miso, req.pin_mosi, req.pin_cs);
      _hspiBegun = true;
    }
    return bus;
  }
  #endif

  // Default to VSPI/FSPI
  SPIClass* bus = &SPI;
  if (!_vspiBegun) {
    if (req.pin_sclk < 0 || req.pin_miso < 0 || req.pin_mosi < 0) bus->begin();
    else bus->begin(req.pin_sclk, req.pin_miso, req.pin_mosi, req.pin_cs);
    _vspiBegun = true;
  }
  return bus;
}

TwoWire* BusRegistry::getI2c(int sda, int scl, uint32_t freq) {
  if (!_i2cBegun) {
    Wire.begin(sda, scl, freq);
    _i2cBegun = true;
  }
  return &Wire;
}
