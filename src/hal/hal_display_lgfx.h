#pragma once
#include <stdint.h>
#include <lvgl.h>
#include <LovyanGFX.hpp>
#include "../sys/sys_config.h"
#include "../../include/config_features.h"

// Optional panel headers (some are platform-specific)
#if FEATURE_PANEL_NV3047 && __has_include(<lgfx/v1/panel/Panel_NV3047.hpp>)
  #include <lgfx/v1/panel/Panel_NV3047.hpp>
  #define LGFX_HAS_NV3047 1
#else
  #define LGFX_HAS_NV3047 0
#endif

#if FEATURE_PANEL_RGB && (defined(ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S3)) && __has_include(<lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>) && __has_include(<lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>)
  #include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
  #include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
  #define LGFX_HAS_RGB 1
#else
  #define LGFX_HAS_RGB 0
#endif

// LovyanGFX-backed display implementation with compile-time driver selection.
// Feature flags in include/config_features.h control which panel drivers
// are compiled in. Selecting an unsupported driver returns an error at runtime.

class DisplayLGFX {
public:
  bool begin(const SysConfig& cfg);
  void setRotation(uint8_t rot);
  void setColorSwap(bool enable);
  void setColorOrder(bool bgr);
  void setInvert(bool enable);
  void setSwapXY(bool enable);
  void writeWindowInclusive(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const uint16_t* data, uint32_t px_count);
  uint16_t width() const;
  uint16_t height() const;
  void flush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p);

  // Diagnostic helpers
  bool applySt7796Init();
  uint8_t lastMadctl() const { return _lastMadctl; }
  const SysConfig& cfg() const { return _cfg; }

  lgfx::LGFX_Device& device() { return _gfx; }

  // Returns error message if last begin() failed due to unsupported driver
  const char* getLastError() const { return _lastError; }

private:
  // Custom LGFX device per run-time config
  class RuntimeLGFX : public lgfx::LGFX_Device {
  public:
    RuntimeLGFX();
    
    // Returns true on success; error message available via parent getLastError()
    bool applyConfig(const SysConfig& cfg, const char** outError);

  private:
    // Conditionally compiled panel members based on feature flags
    #if FEATURE_PANEL_ILI9341
      lgfx::Panel_ILI9341 _panel_ili;
    #endif

    #if FEATURE_PANEL_ST7789
      lgfx::Panel_ST7789 _panel_st7789;
    #endif

    #if FEATURE_PANEL_ST7796
      lgfx::Panel_ST7796 _panel_st7796;
    #endif

    #if LGFX_HAS_NV3047
      lgfx::Panel_Nv3047 _panel_nv3047;
    #endif

    // Note: RGB panel support requires custom panel implementation matching your hardware
    #if LGFX_HAS_RGB
      lgfx::Panel_RGB _panel_rgb;
      lgfx::Bus_RGB _bus_rgb;
    #endif

    lgfx::Bus_SPI _bus_spi;
    lgfx::Light_PWM _light;
  };

  RuntimeLGFX _gfx;
  bool _begun = false;
  const char* _lastError = nullptr;
  SysConfig _cfg{};
  uint8_t _lastMadctl = 0;
  bool _swapXY = false;
};

