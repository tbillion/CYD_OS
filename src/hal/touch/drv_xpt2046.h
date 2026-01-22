#pragma once
#include "touch_driver_base.h"
#include <SPI.h>

#ifndef TOUCH_XPT2046
#define TOUCH_XPT2046 0
#endif

#if TOUCH_XPT2046
class DrvXpt2046 : public ITouchDriver {
public:
  bool begin(const TouchConfig& cfg, const TouchCalibration& cal) override;
  bool readRaw(TouchPoint& p) override;
  bool probe(String& detail) override;
  void stop() override {}
private:
  bool sample(uint16_t& x, uint16_t& y, uint16_t& z);
  uint16_t readCmd(uint8_t cmd);
  void cs(bool high);

  TouchConfig _cfg;
  TouchCalibration _cal;
  SPIClass* _spi = nullptr;
};
#endif
