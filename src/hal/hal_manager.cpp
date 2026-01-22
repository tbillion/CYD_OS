#include "hal_manager.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <Wire.h>
#include <LovyanGFX.hpp>
#include "touch/touch_hal.h"

// Guarded includes for PSRAM support (Arduino-ESP32 framework)
#if __has_include(<esp_heap_caps.h>)
  #include <esp_heap_caps.h>
#endif

#if __has_include("esp32-hal-psram.h")
  #include "esp32-hal-psram.h"
#endif

#include "../../include/config_model.h"
#if __has_include(<lgfx/v1_touch/Touch_XPT2046.hpp>)
  #include <lgfx/v1_touch/Touch_XPT2046.hpp>
  #define HAS_XPT2046 1
#else
  #define HAS_XPT2046 0
#endif

HalManager& HalManager::instance() {
  static HalManager inst;
  return inst;
}

bool HalManager::cpuInit() {
  // Detect PSRAM using Arduino-core APIs
  // psramInit() initializes if available; psramFound() reports status
  #if defined(ESP32) || defined(ESP32_S3)
    // Arduino-ESP32 provides psramFound() if PSRAM is available
    _psram = psramFound();
  #else
    _psram = false;
  #endif
  return true;
}

bool HalManager::fsInit() {
  return LittleFS.begin(true);
}


bool HalManager::touchInit(const SysConfig& cfg) {
  (void)cfg;
  Serial.println("[Touch] handled by touch_hal");
  return true;
}

bool HalManager::wifiInit() {
  // No web services. RSSI only.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  return true;
}

bool HalManager::i2cInit(const SysConfig& cfg) {
  Wire.begin(cfg.i2c_sda, cfg.i2c_scl, I2CModel::FREQ_HZ);
  return true;
}

int HalManager::wifiRssi() const {
  if (WiFi.status() == WL_CONNECTED) return WiFi.RSSI();
  return -127;
}

void HalManager::i2cOnTx(uint32_t /*bytes*/) {}
void HalManager::i2cOnRx(uint32_t /*bytes*/) {}

