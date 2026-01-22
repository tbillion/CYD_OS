#include "drv_xpt2046.h"
#if TOUCH_XPT2046
#include <SPI.h>
#include <driver/spi_common.h>
#include "touch_hal.h"

static constexpr uint8_t CMD_X = 0xD0; // 12-bit X
static constexpr uint8_t CMD_Y = 0x90; // 12-bit Y
static constexpr uint8_t CMD_Z1 = 0xB0;
static constexpr uint8_t CMD_Z2 = 0xC0;

bool DrvXpt2046::begin(const TouchConfig& cfg, const TouchCalibration& cal) {
  _cfg = cfg;
  _cal = cal;
  if (_cfg.pin_cs >= 0) {
    pinMode(_cfg.pin_cs, OUTPUT);
    digitalWrite(_cfg.pin_cs, HIGH);
  }
  spi_host_device_t host = HSPI_HOST;
  if (_cfg.spi_host == VSPI_HOST) host = VSPI_HOST;
  _spi = new SPIClass(host);
  int sclk = _cfg.pin_sclk;
  int mosi = _cfg.pin_mosi;
  int miso = _cfg.pin_miso;
  _spi->begin(sclk, miso, mosi, _cfg.pin_cs);
  cs(true);
  return true;
}

bool DrvXpt2046::probe(String& detail) {
  TouchPoint p;
  uint16_t px=0, py=0, pz=0;
  bool pass = false;
  for (int i = 0; i < 10; i++) {
    if (sample(px, py, pz)) { pass = true; break; }
    delay(25);
    yield();
  }
  if (pass) {
    detail = String("raw x=") + px + " y=" + py + " z=" + pz;
  } else {
    detail = "no response";
  }
  return pass;
}

bool DrvXpt2046::readRaw(TouchPoint& p) {
  uint16_t x=0, y=0, z=0;
  if (!sample(x, y, z)) {
    p.down = false;
    return true;
  }
  p.x = (int16_t)x;
  p.y = (int16_t)y;
  p.z = (int16_t)z;
  p.down = (z >= (_cal.z_min > 0 ? _cal.z_min : _cfg.z_min));
  return true;
}

bool DrvXpt2046::sample(uint16_t& x, uint16_t& y, uint16_t& z) {
  if (!_spi) return false;
  SemaphoreHandle_t m = touch_hal_spi_mutex();
  if (m) xSemaphoreTake(m, portMAX_DELAY);
  _spi->beginTransaction(SPISettings(_cfg.spi_freq_hz, MSBFIRST, SPI_MODE0));
  cs(false);
  z = readCmd(CMD_Z1);
  z = (z + readCmd(CMD_Z2)) / 2;
  x = readCmd(CMD_X);
  y = readCmd(CMD_Y);
  cs(true);
  _spi->endTransaction();
  if (m) xSemaphoreGive(m);
  return true;
}

uint16_t DrvXpt2046::readCmd(uint8_t cmd) {
  _spi->transfer(cmd);
  uint8_t b1 = _spi->transfer(0x00);
  uint8_t b2 = _spi->transfer(0x00);
  return ((uint16_t)(b1 << 8 | b2)) >> 3;
}

void DrvXpt2046::cs(bool high) {
  if (_cfg.pin_cs >= 0) digitalWrite(_cfg.pin_cs, high ? HIGH : LOW);
}
#endif
