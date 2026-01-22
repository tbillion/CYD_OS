#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include "../hal/hal_types.h"
#include "../hal/led/led_types.h"
#include "../hal/battery/battery_types.h"
#include "../hal/sd/SDHal.h"

// =============================
// Persistent config model (LittleFS: /config.json)
// =============================

struct SysConfig {
  static constexpr uint32_t kVersion = 1;

  uint32_t version = kVersion;
  BoardId board_id = BoardId::UNKNOWN;
  char board_name[32] = {0};
  uint16_t width = 320;
  uint16_t height = 240;
  uint8_t rotation = 0;
  TouchType touch = TouchType::NONE;
  DisplayBusType display_bus = DisplayBusType::SPI;
  DisplayDriver display_driver = DisplayDriver::ILI9341;
  int8_t psram_hint = -1; // -1 unknown/auto, 0 none, 1 present
  bool invert = false;
  bool bgr = false;
  bool madctl_xflip = false;
  bool madctl_yflip = false;
  int i2c_sda = 21;
  int i2c_scl = 22;
  bool psram_available = false;

  // Display SPI defaults (common CYD wiring; override per board if needed)
  int pin_spi_mosi = 13;
  int pin_spi_miso = 12;
  int pin_spi_sclk = 14;
  int spi_host = -1; // -1 = default host (VSPI/SPI3)
  uint32_t spi_freq_write_hz = 40000000;
  uint32_t spi_freq_read_hz = 16000000;
  int pin_tft_cs = 15;
  int pin_tft_dc = 2;
  int pin_tft_rst = -1;
  int pin_tft_bl = 21; // Many CYD boards use a transistor + PWM-capable pin; adjust per your board
  // Display transfer tuning
  uint8_t lvgl_buf_pct = 0; // 0 = auto (~10%)
  uint32_t lvgl_buf_pixels = 0; // 0 = auto
  bool lvgl_double_buffer = false;

  // Touch pins (resistive uses XPT2046; capacitive often GT911/FT6x36 - board-dependent)
  int pin_touch_cs = 33; // Resistive (XPT2046) placeholder
  int pin_touch_irq = 36;
  int pin_touch_sclk = -1;
  int pin_touch_mosi = -1;
  int pin_touch_miso = -1;
  uint32_t touch_spi_freq_hz = 2500000;
  uint8_t touch_rotation = 0;
  bool touch_swap_xy = false;
  bool touch_invert_x = false;
  bool touch_invert_y = false;
  int16_t touch_x_min = -1;
  int16_t touch_x_max = -1;
  int16_t touch_y_min = -1;
  int16_t touch_y_max = -1;
  int16_t touch_z_min = 50;
  bool touch_irq_active_low = true;
  uint8_t touch_i2c_addr = 0x38;

  // RGB panel pins and timing (ESP32-S3 RGB).
  int pin_rgb_pclk = -1;
  int pin_rgb_vsync = -1;
  int pin_rgb_hsync = -1;
  int pin_rgb_de = -1;      // Data enable
  int pin_rgb_disp_en = -1; // Optional display enable
  int pin_rgb_data[16] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
  uint32_t rgb_pclk_hz = 16000000;
  int8_t rgb_hsync_pulse = 4;
  int8_t rgb_hsync_back_porch = 8;
  int8_t rgb_hsync_front_porch = 8;
  int8_t rgb_vsync_pulse = 4;
  int8_t rgb_vsync_back_porch = 8;
  int8_t rgb_vsync_front_porch = 8;
  bool rgb_hsync_polarity = false;
  bool rgb_vsync_polarity = false;
  bool rgb_pclk_active_neg = true;
  bool rgb_pclk_idle_high = false;
  bool rgb_de_idle_high = false;

  // RGB panel pins are highly board-specific; intentionally left sparse.
  // You should fill these in for your exact S3/RGB kit.
  int pin_rgb_dummy = -1;

  // Status LED (single or RGB)
  LedType status_led_type = LedType::NONE;
  bool status_led_enabled = false;
  bool status_led_active_low = false;
  bool status_led_pwm = true;
  uint32_t status_led_pwm_freq_hz = 5000;
  uint8_t status_led_pwm_res_bits = 8;
  uint8_t status_led_default_brightness = 255;
  int status_led_pin = -1;
  int status_led_pin_r = -1;
  int status_led_pin_g = -1;
  int status_led_pin_b = -1;
  bool status_led_invert_r = false;
  bool status_led_invert_g = false;
  bool status_led_invert_b = false;
  int status_led_channel_r = -1;
  int status_led_channel_g = -1;
  int status_led_channel_b = -1;
  float status_led_gamma = 1.0f;
  bool status_led_boot_enabled = true;

  // Battery
  BatteryBackend battery_backend = BatteryBackend::NONE;
  BatteryChip battery_chip = BatteryChip::UNKNOWN;
  bool battery_enabled = false;
  int battery_adc_pin = -1;
  int battery_adc_atten = 3;
  float battery_divider_ratio = 2.0f;
  float battery_v_min = 3.2f;
  float battery_v_max = 4.2f;
  uint8_t battery_samples = 15;
  float battery_ema_alpha = 0.15f;
  uint16_t battery_update_ms = 500;
  int battery_i2c_addr = 0x36;
  int battery_i2c_sda = -1;
  int battery_i2c_scl = -1;
  uint32_t battery_i2c_freq = 400000;
  float battery_shunt_ohms = 0.1f;
  float battery_sense_mv_fullscale = 100.0f;
  bool battery_soc_from_voltage = false;
  bool battery_i2c_reinit = false;

  // SD card
  bool sd_enable = false;
  SdMode sd_mode = SdMode::SPI;
  char sd_mount_path[16] = "/sd";
  bool sd_auto_mount = true;
    int sd_spi_host =
  #if defined(SPI3_HOST)
    SPI3_HOST;
  #elif defined(FSPI_HOST)
    FSPI_HOST;
  #elif defined(VSPI_HOST)
    VSPI_HOST;
  #else
    0;
  #endif
  int sd_pin_cs = -1;
  int sd_pin_sclk = -1;
  int sd_pin_mosi = -1;
  int sd_pin_miso = -1;
  uint32_t sd_freq_hz = 20000000;
  int sd_pin_cd = -1;
  bool sd_cd_active_low = true;
  bool sd_mmc_1bit = true;
};

class SysConfigStore {
public:
  static const char* path();
  static bool load(SysConfig& out);
  static bool save(const SysConfig& cfg);
  static bool exists();
  static void applyPreset(SysConfig& cfg, const BoardPreset& preset);

  // JSON conversion helpers
  static void toJson(const SysConfig& cfg, JsonDocument& doc);
  static bool fromJson(SysConfig& cfg, const JsonDocument& doc);
};
