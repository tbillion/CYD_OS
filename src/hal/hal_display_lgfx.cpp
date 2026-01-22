#include "hal_display_lgfx.h"

#include <Arduino.h>
#include "../diagnostics/diag_lvgl.h"

DisplayLGFX::RuntimeLGFX::RuntimeLGFX() {
  // No default panel set here; applyConfig() will set one based on config
}

bool DisplayLGFX::RuntimeLGFX::applyConfig(const SysConfig& cfg, const char** outError) {
  // Force touch CS high to avoid bus contention when touch is absent or idle.
  if (cfg.pin_touch_cs >= 0) {
    pinMode(cfg.pin_touch_cs, OUTPUT);
    digitalWrite(cfg.pin_touch_cs, HIGH);
    Serial.printf("[BUS] touch_cs=%d forced HIGH\n", cfg.pin_touch_cs);
  }
  if (cfg.pin_tft_cs >= 0) {
    pinMode(cfg.pin_tft_cs, OUTPUT);
    digitalWrite(cfg.pin_tft_cs, HIGH);
  }

  // Configure SPI bus (used by most SPI-based drivers)
  {
    auto c = _bus_spi.config();
    if (cfg.spi_host >= 0) {
      c.spi_host = static_cast<spi_host_device_t>(cfg.spi_host);
    } else {
      #if defined(SPI3_HOST)
        c.spi_host = static_cast<spi_host_device_t>(SPI3_HOST);
      #elif defined(FSPI_HOST)
        c.spi_host = static_cast<spi_host_device_t>(FSPI_HOST);
      #elif defined(VSPI_HOST)
        c.spi_host = static_cast<spi_host_device_t>(VSPI_HOST);
      #else
        c.spi_host = static_cast<spi_host_device_t>(0);
      #endif
    }
    c.spi_mode = 0;
    c.freq_write = cfg.spi_freq_write_hz ? cfg.spi_freq_write_hz : 40000000;
    c.freq_read = cfg.spi_freq_read_hz ? cfg.spi_freq_read_hz : 16000000;
    c.pin_sclk = cfg.pin_spi_sclk;
    c.pin_mosi = cfg.pin_spi_mosi;
    c.pin_miso = cfg.pin_spi_miso;
    c.pin_dc = cfg.pin_tft_dc;
    _bus_spi.config(c);
  }

  // Select and configure panel based on display_driver
  switch (cfg.display_driver) {
    #if FEATURE_PANEL_ILI9341
    case DisplayDriver::ILI9341: {
      auto pc = _panel_ili.config();
      pc.pin_cs = cfg.pin_tft_cs;
      pc.pin_rst = cfg.pin_tft_rst;
      pc.pin_busy = -1;
      pc.panel_width = cfg.width;
      pc.panel_height = cfg.height;
      pc.offset_x = 0;
      pc.offset_y = 0;
      pc.readable = true;
      pc.invert = cfg.invert;
      pc.rgb_order = cfg.bgr;
      pc.dlen_16bit = false;
      pc.bus_shared = true;
      _panel_ili.config(pc);
      _panel_ili.setBus(&_bus_spi);
      setPanel(&_panel_ili);
      break;
    }
    #endif

    #if FEATURE_PANEL_ST7789
    case DisplayDriver::ST7789: {
      auto pc = _panel_st7789.config();
      pc.pin_cs = cfg.pin_tft_cs;
      pc.pin_rst = cfg.pin_tft_rst;
      pc.pin_busy = -1;
      pc.panel_width = cfg.width;
      pc.panel_height = cfg.height;
      pc.offset_x = 0;
      pc.offset_y = 0;
      pc.readable = true;
      pc.invert = cfg.invert;
      pc.rgb_order = cfg.bgr;
      pc.dlen_16bit = false;
      pc.bus_shared = true;
      _panel_st7789.config(pc);
      _panel_st7789.setBus(&_bus_spi);
      setPanel(&_panel_st7789);
      break;
    }
    #endif

    #if FEATURE_PANEL_ST7796
    case DisplayDriver::ST7796: {
      auto pc = _panel_st7796.config();
      pc.pin_cs = cfg.pin_tft_cs;
      pc.pin_rst = cfg.pin_tft_rst;
      pc.pin_busy = -1;
      pc.panel_width = cfg.width;
      pc.panel_height = cfg.height;
      pc.memory_width = cfg.width;
      pc.memory_height = cfg.height;
      pc.offset_x = 0;
      pc.offset_y = 0;
      pc.readable = true;
      pc.invert = cfg.invert;
      pc.rgb_order = cfg.bgr;
      pc.dlen_16bit = false;
      pc.bus_shared = true;
      _panel_st7796.config(pc);
      _panel_st7796.setBus(&_bus_spi);
      setPanel(&_panel_st7796);
      break;
    }
    #endif

    #if LGFX_HAS_NV3047
    case DisplayDriver::NV3047: {
      auto pc = _panel_nv3047.config();
      pc.pin_cs = cfg.pin_tft_cs;
      pc.pin_rst = cfg.pin_tft_rst;
      pc.pin_busy = -1;
      pc.panel_width = cfg.width;
      pc.panel_height = cfg.height;
      pc.offset_x = 0;
      pc.offset_y = 0;
      pc.readable = false;
      pc.invert = cfg.invert;
      pc.rgb_order = cfg.bgr;
      pc.dlen_16bit = false;
      pc.bus_shared = true;
      _panel_nv3047.config(pc);
      _panel_nv3047.setBus(&_bus_spi);
      setPanel(&_panel_nv3047);
      break;
    }
    #elif FEATURE_PANEL_NV3047
    case DisplayDriver::NV3047: {
      if (outError) *outError = "NV3047 panel not supported by this toolchain";
      return false;
    }
    #endif

    #if LGFX_HAS_RGB
    case DisplayDriver::RGB_PANEL: {
      auto pc = _panel_rgb.config();
      pc.memory_width = cfg.width;
      pc.memory_height = cfg.height;
      pc.panel_width = cfg.width;
      pc.panel_height = cfg.height;
      pc.offset_x = 0;
      pc.offset_y = 0;
      _panel_rgb.config(pc);

      auto pd = _panel_rgb.config_detail();
      pd.use_psram = cfg.psram_available ? 2 : 0;
      _panel_rgb.config_detail(pd);

      auto bc = _bus_rgb.config();
      bc.panel = &_panel_rgb;
      bc.freq_write = cfg.rgb_pclk_hz;
      bc.pin_pclk = cfg.pin_rgb_pclk;
      bc.pin_vsync = cfg.pin_rgb_vsync;
      bc.pin_hsync = cfg.pin_rgb_hsync;
      bc.pin_henable = cfg.pin_rgb_de;
      bc.hsync_polarity = cfg.rgb_hsync_polarity;
      bc.vsync_polarity = cfg.rgb_vsync_polarity;
      bc.pclk_active_neg = cfg.rgb_pclk_active_neg;
      bc.pclk_idle_high = cfg.rgb_pclk_idle_high;
      bc.de_idle_high = cfg.rgb_de_idle_high;
      bc.hsync_pulse_width = cfg.rgb_hsync_pulse;
      bc.hsync_back_porch = cfg.rgb_hsync_back_porch;
      bc.hsync_front_porch = cfg.rgb_hsync_front_porch;
      bc.vsync_pulse_width = cfg.rgb_vsync_pulse;
      bc.vsync_back_porch = cfg.rgb_vsync_back_porch;
      bc.vsync_front_porch = cfg.rgb_vsync_front_porch;
      bc.pin_d0 = cfg.pin_rgb_data[0];
      bc.pin_d1 = cfg.pin_rgb_data[1];
      bc.pin_d2 = cfg.pin_rgb_data[2];
      bc.pin_d3 = cfg.pin_rgb_data[3];
      bc.pin_d4 = cfg.pin_rgb_data[4];
      bc.pin_d5 = cfg.pin_rgb_data[5];
      bc.pin_d6 = cfg.pin_rgb_data[6];
      bc.pin_d7 = cfg.pin_rgb_data[7];
      bc.pin_d8 = cfg.pin_rgb_data[8];
      bc.pin_d9 = cfg.pin_rgb_data[9];
      bc.pin_d10 = cfg.pin_rgb_data[10];
      bc.pin_d11 = cfg.pin_rgb_data[11];
      bc.pin_d12 = cfg.pin_rgb_data[12];
      bc.pin_d13 = cfg.pin_rgb_data[13];
      bc.pin_d14 = cfg.pin_rgb_data[14];
      bc.pin_d15 = cfg.pin_rgb_data[15];
      _bus_rgb.config(bc);
      _panel_rgb.setBus(&_bus_rgb);
      setPanel(&_panel_rgb);
      break;
    }
    #elif FEATURE_PANEL_RGB
    case DisplayDriver::RGB_PANEL: {
      if (outError) *outError = "RGB panel not supported on this target/toolchain";
      return false;
    }
    #endif

    default: {
      // Driver is not compiled in
      if (outError) {
        *outError = "Display driver not supported in this build";
      }
      return false;
    }
  }

  // Configure backlight PWM (optional; pin -1 means ignored)
  {
    auto lc = _light.config();
    lc.pin_bl = cfg.pin_tft_bl;
    lc.invert = false;
    lc.freq = 44100;
    lc.pwm_channel = 7;
    _light.config(lc);
    if (getPanel()) {
      getPanel()->setLight(&_light);
    }
  }

  return true;
}

bool DisplayLGFX::begin(const SysConfig& cfg) {
  if (_begun) return true;

  _cfg = cfg;

  // Apply config and check for errors
  const char* error = nullptr;
  if (!_gfx.applyConfig(cfg, &error)) {
    _lastError = error ? error : "Unknown display error";
    return false;
  }

  _gfx.begin();
  _gfx.setRotation(cfg.rotation % 4);
  if (cfg.display_driver == DisplayDriver::ST7796) {
    applySt7796Init();
  }
  setRotation(cfg.rotation % 4);
  _gfx.setBrightness(255);
  Serial.printf("[PANEL] begin drv=%d rot=%d panel=%dx%d mem=%dx%d logical=%dx%d\n",
                (int)cfg.display_driver, (int)(cfg.rotation % 4),
                (int)_gfx.getPanel()->config().panel_width,
                (int)_gfx.getPanel()->config().panel_height,
                (int)_gfx.getPanel()->config().memory_width,
                (int)_gfx.getPanel()->config().memory_height,
                (int)_gfx.width(), (int)_gfx.height());
  _begun = true;
  return true;
}

void DisplayLGFX::setColorSwap(bool enable) {
  // Byte swap for 16-bit color
  _gfx.setSwapBytes(enable);
  Serial.printf("[PANEL] color_swap=%d\n", enable ? 1 : 0);
}

void DisplayLGFX::setColorOrder(bool bgr) {
  _cfg.bgr = bgr;
  setRotation(_cfg.rotation % 4); // reapply MADCTL with current rotation
  Serial.printf("[PANEL] color_order bgr=%d (MADCTL reapplied)\n", bgr ? 1 : 0);
}

void DisplayLGFX::setInvert(bool enable) {
  _gfx.invertDisplay(enable);
  Serial.printf("[PANEL] invert=%d\n", enable ? 1 : 0);
}

void DisplayLGFX::setSwapXY(bool enable) {
  _swapXY = enable;
  Serial.printf("[PANEL] swapXY=%d\n", enable ? 1 : 0);
}

void DisplayLGFX::writeWindowInclusive(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const uint16_t* data, uint32_t px_count) {
  const uint16_t w = (x2 - x1 + 1);
  const uint16_t h = (y2 - y1 + 1);
  const uint32_t expected = (uint32_t)w * (uint32_t)h;
  const uint32_t bytes = expected * 2;
  Serial.printf("[WIN] x1=%u x2=%u y1=%u y2=%u w=%u h=%u px_exp=%lu px_push=%lu bytes=%lu\n",
                (unsigned)x1, (unsigned)x2, (unsigned)y1, (unsigned)y2,
                (unsigned)w, (unsigned)h, (unsigned long)expected, (unsigned long)px_count, (unsigned long)bytes);
  if (px_count != expected) {
    Serial.printf("[WIN][WARN] pixel count mismatch: expected=%lu push=%lu\n", (unsigned long)expected, (unsigned long)px_count);
  }
  uint16_t cas[2] = { x1, x2 };
  uint16_t pas[2] = { y1, y2 };
  Serial.printf("[CASET] %02X %02X %02X %02X  [PASET] %02X %02X %02X %02X\n",
                (cas[0] >> 8) & 0xFF, cas[0] & 0xFF, (cas[1] >> 8) & 0xFF, cas[1] & 0xFF,
                (pas[0] >> 8) & 0xFF, pas[0] & 0xFF, (pas[1] >> 8) & 0xFF, pas[1] & 0xFF);
  _gfx.startWrite();
  _gfx.setAddrWindow(x1, y1, w, h);
  _gfx.pushPixels((const lgfx::rgb565_t*)data, px_count);
  _gfx.endWrite();
}

void DisplayLGFX::setRotation(uint8_t rot) {
  _cfg.rotation = rot % 4; // keep current rotation stored for subsequent reapply
  _gfx.setRotation(rot);

  // For ST7796, align MADCTL to TFT_eSPI truth table
  if (_cfg.display_driver == DisplayDriver::ST7796) {
    static const uint8_t madTable[4] = { 0x48, 0x28, 0x88, 0xE8 };
    uint8_t mad = madTable[_cfg.rotation];
    // If caller flips bgr off, clear bit 0x08; default stays on
    if (!_cfg.bgr) mad &= ~0x08;
    if (_cfg.madctl_xflip) mad ^= 0x40;
    if (_cfg.madctl_yflip) mad ^= 0x80;
    _lastMadctl = mad;
    _gfx.startWrite();
    _gfx.writeCommand(0x36);
    _gfx.writeData(mad);
    _gfx.endWrite();
  }
}

uint16_t DisplayLGFX::width() const { return _gfx.width(); }
uint16_t DisplayLGFX::height() const { return _gfx.height(); }

void DisplayLGFX::flush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
  if (!_begun) {
    lv_disp_flush_ready(disp);
    return;
  }

  const int32_t origW = area->x2 - area->x1 + 1;
  const int32_t origH = area->y2 - area->y1 + 1;

  int32_t x1 = area->x1;
  int32_t y1 = area->y1;
  int32_t x2 = area->x2;
  int32_t y2 = area->y2;

  if (origW <= 0 || origH <= 0) {
    lv_disp_flush_ready(disp);
    return;
  }

  const int32_t maxW = _gfx.width();
  const int32_t maxH = _gfx.height();
  if (x1 < 0) x1 = 0;
  if (y1 < 0) y1 = 0;
  if (x2 >= maxW) x2 = maxW - 1;
  if (y2 >= maxH) y2 = maxH - 1;

  int32_t w = x2 - x1 + 1;
  int32_t h = y2 - y1 + 1;

  if (w <= 0 || h <= 0) {
    lv_disp_flush_ready(disp);
    return;
  }

  // Adjust pixel pointer when the area was clipped.
  int32_t dx = x1 - area->x1;
  int32_t dy = y1 - area->y1;
  lv_color_t* px = color_p + (dy * origW + dx);

  static uint32_t logCount = 0;
  if (logCount < 6) {
    Serial.printf("[FLUSH] setAddrWindow x1=%ld y1=%ld w=%ld h=%ld origW=%ld origH=%ld\n", (long)x1, (long)y1, (long)w, (long)h, (long)origW, (long)origH);
    logCount++;
  }
  if (w == _gfx.width() && h == _gfx.height()) {
    uint16_t xs = (uint16_t)x1, xe = (uint16_t)(x1 + w - 1);
    uint16_t ys = (uint16_t)y1, ye = (uint16_t)(y1 + h - 1);
    if (w != 480 || h != 320) {
      Serial.printf("[CASET/RASET?] full-screen draw but w=%ld h=%ld (expected 480x320). CASET bytes: %02X %02X %02X %02X RASET: %02X %02X %02X %02X\n",
                    (long)w, (long)h,
                    (uint8_t)(xs >> 8), (uint8_t)(xs & 0xFF), (uint8_t)(xe >> 8), (uint8_t)(xe & 0xFF),
                    (uint8_t)(ys >> 8), (uint8_t)(ys & 0xFF), (uint8_t)(ye >> 8), (uint8_t)(ye & 0xFF));
    }
  }
  if (_swapXY) {
    // Rotate -90 deg: panel coords (Xp=Y, Yp=H-1-X)
    const int panelW = _gfx.width();
    const int panelH = _gfx.height();
    const int destW = h;
    const int destH = w;
    const int xp1 = y1;
    const int xp2 = y2;
    const int yp1 = panelH - 1 - x2;
    const int yp2 = panelH - 1 - x1;

    std::unique_ptr<lgfx::rgb565_t[]> tmp(new (std::nothrow) lgfx::rgb565_t[destW * destH]);
    if (tmp) {
      for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
          int srcIdx = dy * w + dx;
          int destX = dy;               // maps to Xp
          int destY = (w - 1 - dx);      // maps to Yp increasing
          int dstIdx = destY * destW + destX;
          tmp[dstIdx] = px[srcIdx].full;
        }
        if ((dy & 0x0F) == 0) yield(); // feed WDT while remapping large areas
      }
      uint32_t pxCount = (uint32_t)destW * (uint32_t)destH;
      Serial.printf("[CASET/RASET swapXY] xp1=%d xp2=%d yp1=%d yp2=%d (destW=%d destH=%d px=%lu)\n", xp1, xp2, yp1, yp2, destW, destH, (unsigned long)pxCount);
      writeWindowInclusive((uint16_t)xp1, (uint16_t)yp1, (uint16_t)xp2, (uint16_t)yp2, (uint16_t*)tmp.get(), pxCount);
    } else {
      Serial.println("[CASET/RASET swapXY] alloc failed; skipping flush");
    }
  } else {
    const uint16_t xs = (uint16_t)x1, xe = (uint16_t)(x1 + w - 1);
    const uint16_t ys = (uint16_t)y1, ye = (uint16_t)(y1 + h - 1);
    uint32_t pxCount = (uint32_t)w * (uint32_t)h;
    writeWindowInclusive(xs, ys, xe, ye, (uint16_t*)px, pxCount);
  }
  yield(); // allow other tasks and feed watchdog after large flush
  diag_lvgl_on_flush_ready();
  lv_disp_flush_ready(disp);
}

bool DisplayLGFX::applySt7796Init() {
  // Apply manufacturer sequence from TFT_eSPI ST7796_Init.h
  static const uint8_t seq1[] = { 0x48 }; // MADCTL
  static const uint8_t seq2[] = { 0x55 }; // COLMOD 16-bit
  static const uint8_t seqF0a[] = { 0xC3 };
  static const uint8_t seqF0b[] = { 0x96 };
  static const uint8_t seqF0c[] = { 0x3C };
  static const uint8_t seqF0d[] = { 0x69 };
  static const uint8_t seqC0[] = { 0x80, 0x45 };
  static const uint8_t seqC1[] = { 0x13 };
  static const uint8_t seqC2[] = { 0xA7 };
  static const uint8_t seqC5[] = { 0x20 };
  static const uint8_t seqB4[] = { 0x01 };
  static const uint8_t seqB7[] = { 0xC6 };
  static const uint8_t seqE8[] = { 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33 };
  static const uint8_t seqE0[] = { 0xD0, 0x08, 0x0F, 0x06, 0x06, 0x33, 0x30, 0x33, 0x47, 0x17, 0x13, 0x13, 0x2B, 0x31 };
  static const uint8_t seqE1[] = { 0xD0, 0x0A, 0x11, 0x0B, 0x09, 0x07, 0x2F, 0x33, 0x47, 0x38, 0x15, 0x16, 0x2C, 0x32 };

  auto send = [&](uint8_t cmd, const uint8_t* data, size_t len) {
    Serial.printf("[ST7796 CMD] %02X len=%u", (unsigned)cmd, (unsigned)len);
    if (len) {
      Serial.print(" data=");
      for (size_t i = 0; i < len; i++) {
        Serial.printf("%02X", data[i]);
        if (i + 1 < len) Serial.print(" ");
      }
    }
    Serial.println();
    _gfx.writeCommand(cmd);
    if (data && len) {
      for (size_t i = 0; i < len; i++) {
        _gfx.writeData(data[i]);
      }
    }
  };

  _gfx.startWrite();
  _gfx.writeCommand(0x11);
  _gfx.endWrite();
  delay(120);
  Serial.println("[ST7796 DELAY] 120ms after sleep out");

  _gfx.startWrite();
  send(0x36, seq1, sizeof(seq1));
  send(0x3A, seq2, sizeof(seq2));
  send(0xF0, seqF0a, sizeof(seqF0a));
  send(0xF0, seqF0b, sizeof(seqF0b));
  send(0xB4, seqB4, sizeof(seqB4));
  send(0xB7, seqB7, sizeof(seqB7));
  send(0xC0, seqC0, sizeof(seqC0));
  send(0xC1, seqC1, sizeof(seqC1));
  send(0xC2, seqC2, sizeof(seqC2));
  send(0xC5, seqC5, sizeof(seqC5));
  send(0xE8, seqE8, sizeof(seqE8));
  send(0xE0, seqE0, sizeof(seqE0));
  send(0xE1, seqE1, sizeof(seqE1));
  send(0xF0, seqF0c, sizeof(seqF0c));
  send(0xF0, seqF0d, sizeof(seqF0d));
  _gfx.endWrite();
  delay(120);
  Serial.println("[ST7796 DELAY] 120ms before display on");
  _gfx.startWrite();
  _gfx.writeCommand(0x29);
  _gfx.endWrite();

  _lastMadctl = seq1[0];
  return true;
}
