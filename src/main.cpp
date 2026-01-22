#include <Arduino.h>
#include <LittleFS.h>
#include <strings.h>
#include <Wire.h>
#if __has_include(<driver/spi_common.h>)
  #include <driver/spi_common.h>
#endif
#include <SPI.h>
#ifndef VSPI_HOST
  #define VSPI_HOST ((spi_host_device_t)2)
#endif
#ifndef SPI3_HOST
  #define SPI3_HOST ((spi_host_device_t)2)
#endif
#ifndef HSPI_HOST
  #define HSPI_HOST ((spi_host_device_t)1)
#endif
#ifndef FSPI_HOST
  #define FSPI_HOST SPI3_HOST
#endif
#if __has_include(<esp_heap_caps.h>)
  #include <esp_heap_caps.h>
#endif

#include "../include/config_features.h"

#include "sys/sys_lvgl_port.h"
#include "sys/sys_config.h"
#include "sys/sys_wifi_status.h"
#include "sys/sys_i2c_monitor.h"
#include "sys/sys_battery.h"
#include "sys/sys_clock.h"
#include "sys/boot_recovery.h"
#include "sys/profile_ini.h"
#include "sys/profile_select_serial.h"
#include "sys/sys_lfs_utils.h"
#include "sys/sys_display.h"

#include "hal/hal_manager.h"
#include "hal/hal_variants.h"
#include "hal/touch/touch_hal.h"
#include "hal/led/led_hal.h"
#include "hal/battery/battery_hal.h"
#include "hal/sd/SDHal.h"
#include "diag/sd_diag/SdDiag.h"

#include "ui/ui_density.h"
#include "ui/ui_boot.h"
#include "ui/ui_select.h"
#include "ui/ui_home.h"

#include "diagnostics/diag_common.h"
#include "diagnostics/diag_tft.h"
#include "diagnostics/diag_lvgl.h"

static SysConfig g_cfg;
static UiDensity g_den;
static HomeScreenHandles g_home;
static LedConfig g_led_cfg;
static bool g_led_boot_active = false;
static uint32_t g_led_boot_end_ms = 0;

static void validateConfig(SysConfig& cfg) {
  // Clamp rotation 0-3
  cfg.rotation = cfg.rotation % 4;

  // Clamp dimensions to sane bounds
  if (cfg.width < 100 || cfg.width > 1200) cfg.width = 320;
  if (cfg.height < 100 || cfg.height > 1200) cfg.height = 240;

  // If width/height swapped and rotation suggests portrait, keep as-is; otherwise nothing more.

  // Display driver fallback
  if (cfg.display_driver == DisplayDriver::UNKNOWN) {
    cfg.display_driver = DisplayDriver::ILI9341;
  }

  // SPI freq guard
  if (cfg.spi_freq_write_hz <= 0 || cfg.spi_freq_write_hz > 80000000) cfg.spi_freq_write_hz = 27000000;
  if (cfg.spi_freq_read_hz <= 0 || cfg.spi_freq_read_hz > 80000000) cfg.spi_freq_read_hz = 16000000;

  // LVGL buffer sizing guard
  if (cfg.lvgl_buf_pct < 0 || cfg.lvgl_buf_pct > 80) cfg.lvgl_buf_pct = 10;
  if (cfg.lvgl_buf_pixels < 0) cfg.lvgl_buf_pixels = 0;

  // PSRAM hint guard
  if (cfg.psram_hint < -1 || cfg.psram_hint > 1) cfg.psram_hint = -1;
}

static const BoardPreset* findPresetForVariant(const char* variantId, const char* label) {
  size_t n = 0;
  const BoardPreset* table = hal_getPresetTable(&n);
  if (!table || n == 0) return nullptr;

  auto matches = [](const char* needle, const char* haystack) {
    if (!needle || !haystack) return false;
    String nstr = needle; nstr.toLowerCase();
    String hstr = haystack; hstr.toLowerCase();
    return hstr.indexOf(nstr) >= 0;
  };

  for (size_t i = 0; i < n; i++) {
    if (matches(variantId, table[i].name) || matches(label, table[i].name)) {
      return &table[i];
    }
  }
  return nullptr;
}

static void applyProfileToConfig(const ProfileINI& ini, SysConfig& cfg) {
  const char* variant = ini.get("meta", "variant_id", nullptr);
  const char* label = ini.get("meta", "label", nullptr);
  const char* psram = ini.get("meta", "psram", nullptr);

  // Start from a matching preset when available to ensure sane pins.
  if (const BoardPreset* p = findPresetForVariant(variant, label)) {
    SysConfigStore::applyPreset(cfg, *p);
  }

  if (label && label[0]) {
    strlcpy(cfg.board_name, label, sizeof(cfg.board_name));
  } else if (variant && variant[0]) {
    strlcpy(cfg.board_name, variant, sizeof(cfg.board_name));
  }

  if (psram && psram[0]) {
    if (strcasecmp(psram, "yes") == 0 || strcasecmp(psram, "present") == 0) cfg.psram_hint = 1;
    else if (strcasecmp(psram, "no") == 0 || strcasecmp(psram, "absent") == 0) cfg.psram_hint = 0;
    else cfg.psram_hint = -1;
  }

  // Display section
  const char* bus = ini.get("display", "bus", "spi");
  cfg.display_bus = (strcmp(bus, "rgb") == 0) ? DisplayBusType::RGB : DisplayBusType::SPI;

  const char* driver = ini.get("display", "driver", "ili9341");
  if      (strcmp(driver, "ili9341") == 0) cfg.display_driver = DisplayDriver::ILI9341;
  else if (strcmp(driver, "st7789") == 0)  cfg.display_driver = DisplayDriver::ST7789;
  else if (strcmp(driver, "st7796") == 0)  cfg.display_driver = DisplayDriver::ST7796;
  else if (strcmp(driver, "nv3047") == 0)  cfg.display_driver = DisplayDriver::NV3047;
  else if (strcmp(driver, "rgb") == 0 || strcmp(driver, "rgb_panel") == 0) cfg.display_driver = DisplayDriver::RGB_PANEL;
  else                                      cfg.display_driver = DisplayDriver::UNKNOWN;

  cfg.width  = ini.getInt("display", "width", cfg.width);
  cfg.height = ini.getInt("display", "height", cfg.height);
  cfg.rotation = ini.getInt("display", "rotation", cfg.rotation);
  cfg.invert = ini.getInt("display", "invert", cfg.invert ? 1 : 0) != 0;
  cfg.bgr = ini.getInt("display", "bgr", cfg.bgr ? 1 : 0) != 0;
  cfg.madctl_xflip = ini.getInt("display", "madctl_xflip", cfg.madctl_xflip ? 1 : 0) != 0;
  cfg.madctl_yflip = ini.getInt("display", "madctl_yflip", cfg.madctl_yflip ? 1 : 0) != 0;

  cfg.pin_spi_sclk = ini.getInt("display", "pin_sclk", cfg.pin_spi_sclk);
  cfg.pin_spi_mosi = ini.getInt("display", "pin_mosi", cfg.pin_spi_mosi);
  cfg.pin_spi_miso = ini.getInt("display", "pin_miso", cfg.pin_spi_miso);
  cfg.pin_tft_dc   = ini.getInt("display", "pin_dc",   cfg.pin_tft_dc);
  cfg.pin_tft_cs   = ini.getInt("display", "pin_cs",   cfg.pin_tft_cs);
  cfg.pin_tft_rst  = ini.getInt("display", "pin_rst",  cfg.pin_tft_rst);
  cfg.pin_tft_bl   = ini.getInt("display", "pin_bl",   cfg.pin_tft_bl);
  cfg.lvgl_buf_pct = ini.getInt("display", "lvgl_buf_pct", cfg.lvgl_buf_pct);
  cfg.lvgl_buf_pixels = ini.getInt("display", "lvgl_buf_px", cfg.lvgl_buf_pixels);
  cfg.lvgl_double_buffer = ini.getInt("display", "lvgl_double_buffer", cfg.lvgl_double_buffer ? 1 : 0) != 0;
  cfg.spi_freq_write_hz = ini.getInt("display", "freq_hz", cfg.spi_freq_write_hz);
  cfg.spi_freq_read_hz = ini.getInt("display", "freq_read_hz", cfg.spi_freq_read_hz);
  const char* host = ini.get("display", "spi_host", nullptr);
  if (host && host[0]) {
    if (strcasecmp(host, "hspi") == 0 || strcasecmp(host, "spi2") == 0) cfg.spi_host = HSPI_HOST;
    else if (strcasecmp(host, "vspi") == 0 || strcasecmp(host, "spi3") == 0 || strcasecmp(host, "fspi") == 0) cfg.spi_host = VSPI_HOST;
  }

  // RGB pins (ESP32-S3)
  cfg.pin_rgb_pclk = ini.getInt("display", "pclk_pin", cfg.pin_rgb_pclk);
  cfg.pin_rgb_vsync = ini.getInt("display", "vsync_pin", cfg.pin_rgb_vsync);
  cfg.pin_rgb_hsync = ini.getInt("display", "hsync_pin", cfg.pin_rgb_hsync);
  cfg.pin_rgb_de = ini.getInt("display", "de_pin", cfg.pin_rgb_de);
  cfg.pin_rgb_disp_en = ini.getInt("display", "disp_en_pin", cfg.pin_rgb_disp_en);
  cfg.rgb_pclk_hz = ini.getInt("display", "pclk_frequency", cfg.rgb_pclk_hz);
  cfg.rgb_hsync_polarity = ini.getInt("display", "hsync_polarity", cfg.rgb_hsync_polarity ? 1 : 0) != 0;
  cfg.rgb_vsync_polarity = ini.getInt("display", "vsync_polarity", cfg.rgb_vsync_polarity ? 1 : 0) != 0;
  cfg.rgb_pclk_active_neg = ini.getInt("display", "pclk_active_neg", cfg.rgb_pclk_active_neg ? 1 : 0) != 0;
  cfg.rgb_pclk_idle_high = ini.getInt("display", "pclk_idle_high", cfg.rgb_pclk_idle_high ? 1 : 0) != 0;
  cfg.rgb_de_idle_high = ini.getInt("display", "de_polarity", cfg.rgb_de_idle_high ? 1 : 0) != 0;
  for (int i = 0; i < 16; i++) {
    char key[16];
    snprintf(key, sizeof(key), "data%d_pin", i);
    cfg.pin_rgb_data[i] = ini.getInt("display", key, cfg.pin_rgb_data[i]);
  }

  // Touch section
  const char* t = ini.get("touch", "type", "none");
  if      (strstr(t, "xpt2046")) cfg.touch = TouchType::XPT2046;
  else if (strstr(t, "gt911")) cfg.touch = TouchType::GT911;
  else if (strstr(t, "ft6")) cfg.touch = TouchType::FT6X36;
  else if (strstr(t, "stmpe610")) cfg.touch = TouchType::STMPE610;
  else if (strstr(t, "ns2009")) cfg.touch = TouchType::NS2009;
  else if (strstr(t, "adc")) cfg.touch = TouchType::ADC_RESISTIVE;
  else if (strstr(t, "resistive")) cfg.touch = TouchType::RESISTIVE;
  else if (strstr(t, "capacitive")) cfg.touch = TouchType::CAPACITIVE;
  else cfg.touch = TouchType::NONE;

  cfg.pin_touch_cs  = ini.getInt("touch", "pin_cs",  cfg.pin_touch_cs);
  cfg.pin_touch_irq = ini.getInt("touch", "pin_irq", cfg.pin_touch_irq);
  cfg.pin_touch_sclk = ini.getInt("touch", "pin_sclk", cfg.pin_touch_sclk);
  cfg.pin_touch_mosi = ini.getInt("touch", "pin_mosi", cfg.pin_touch_mosi);
  cfg.pin_touch_miso = ini.getInt("touch", "pin_miso", cfg.pin_touch_miso);
  cfg.touch_spi_freq_hz = ini.getInt("touch", "freq_hz", cfg.touch_spi_freq_hz);
  cfg.touch_rotation = ini.getInt("touch", "rotation", cfg.touch_rotation);
  cfg.touch_swap_xy = ini.getInt("touch", "swap_xy", cfg.touch_swap_xy ? 1 : 0) != 0;
  cfg.touch_invert_x = ini.getInt("touch", "invert_x", cfg.touch_invert_x ? 1 : 0) != 0;
  cfg.touch_invert_y = ini.getInt("touch", "invert_y", cfg.touch_invert_y ? 1 : 0) != 0;
  cfg.touch_x_min = ini.getInt("touch", "x_min", cfg.touch_x_min);
  cfg.touch_x_max = ini.getInt("touch", "x_max", cfg.touch_x_max);
  cfg.touch_y_min = ini.getInt("touch", "y_min", cfg.touch_y_min);
  cfg.touch_y_max = ini.getInt("touch", "y_max", cfg.touch_y_max);
  cfg.touch_z_min = ini.getInt("touch", "z_min", cfg.touch_z_min);
  cfg.touch_irq_active_low = ini.getInt("touch", "irq_active_low", cfg.touch_irq_active_low ? 1 : 0) != 0;
  cfg.touch_i2c_addr = ini.getInt("touch", "i2c_addr", cfg.touch_i2c_addr);

  // I2C defaults then allow touch overrides if specified
  cfg.i2c_sda = ini.getInt("i2c", "default_sda", cfg.i2c_sda);
  cfg.i2c_scl = ini.getInt("i2c", "default_scl", cfg.i2c_scl);
  cfg.i2c_sda = ini.getInt("touch", "i2c_sda", cfg.i2c_sda);
  cfg.i2c_scl = ini.getInt("touch", "i2c_scl", cfg.i2c_scl);

  // SD section
  cfg.sd_enable = ini.getInt("sd", "enable", cfg.sd_enable ? 1 : 0) != 0;
  const char* sd_mode = ini.get("sd", "mode", "spi");
  cfg.sd_mode = (strcasecmp(sd_mode, "mmc") == 0) ? SdMode::MMC : SdMode::SPI;
  const char* mount = ini.get("sd", "mount_path", cfg.sd_mount_path);
  if (mount && mount[0]) strlcpy(cfg.sd_mount_path, mount, sizeof(cfg.sd_mount_path));
  cfg.sd_auto_mount = ini.getInt("sd", "auto_mount", cfg.sd_auto_mount ? 1 : 0) != 0;
  const char* sd_host = ini.get("sd", "spi_host", "VSPI");
  if      (strcasecmp(sd_host, "HSPI") == 0 || strcasecmp(sd_host, "SPI2") == 0) cfg.sd_spi_host = HSPI_HOST;
  else if (strcasecmp(sd_host, "SPI3") == 0 || strcasecmp(sd_host, "FSPI") == 0 || strcasecmp(sd_host, "VSPI") == 0) cfg.sd_spi_host = VSPI_HOST;
  else cfg.sd_spi_host = VSPI_HOST;
  cfg.sd_pin_cs = ini.getInt("sd", "pin_cs", cfg.sd_pin_cs);
  cfg.sd_pin_sclk = ini.getInt("sd", "pin_sclk", cfg.sd_pin_sclk);
  cfg.sd_pin_mosi = ini.getInt("sd", "pin_mosi", cfg.sd_pin_mosi);
  cfg.sd_pin_miso = ini.getInt("sd", "pin_miso", cfg.sd_pin_miso);
  cfg.sd_freq_hz = ini.getInt("sd", "freq_hz", cfg.sd_freq_hz);
  cfg.sd_pin_cd = ini.getInt("sd", "pin_cd", cfg.sd_pin_cd);
  cfg.sd_cd_active_low = ini.getInt("sd", "cd_active_low", cfg.sd_cd_active_low ? 1 : 0) != 0;
  cfg.sd_mmc_1bit = ini.getInt("sd", "mmc_1bit", cfg.sd_mmc_1bit ? 1 : 0) != 0;

  // Battery section
  const char* batt_type = ini.get("battery", "type", "none");
  if (strcasecmp(batt_type, "adc_divider") == 0) cfg.battery_backend = BatteryBackend::ADC_DIVIDER;
  else if (strcasecmp(batt_type, "i2c_gauge") == 0) cfg.battery_backend = BatteryBackend::I2C_GAUGE;
  else cfg.battery_backend = BatteryBackend::NONE;

  cfg.battery_enabled = (cfg.battery_backend != BatteryBackend::NONE);
  cfg.battery_adc_pin = ini.getInt("battery", "adc_pin", cfg.battery_adc_pin);
  cfg.battery_adc_atten = ini.getInt("battery", "adc_atten", cfg.battery_adc_atten);
  cfg.battery_divider_ratio = ini.getFloat("battery", "divider_ratio", cfg.battery_divider_ratio);
  cfg.battery_v_min = ini.getFloat("battery", "v_min", cfg.battery_v_min);
  cfg.battery_v_max = ini.getFloat("battery", "v_max", cfg.battery_v_max);
  cfg.battery_samples = ini.getInt("battery", "samples", cfg.battery_samples);
  cfg.battery_ema_alpha = ini.getFloat("battery", "ema_alpha", cfg.battery_ema_alpha);
  cfg.battery_update_ms = ini.getInt("battery", "update_ms", cfg.battery_update_ms);
  cfg.battery_i2c_addr = ini.getInt("battery", "i2c_addr", cfg.battery_i2c_addr);
  cfg.battery_i2c_sda = ini.getInt("battery", "i2c_sda", cfg.i2c_sda);
  cfg.battery_i2c_scl = ini.getInt("battery", "i2c_scl", cfg.i2c_scl);
  cfg.battery_i2c_freq = ini.getInt("battery", "i2c_freq", cfg.battery_i2c_freq);
  cfg.battery_shunt_ohms = ini.getFloat("battery", "shunt_ohms", cfg.battery_shunt_ohms);
  cfg.battery_sense_mv_fullscale = ini.getFloat("battery", "sense_mv_fullscale", cfg.battery_sense_mv_fullscale);
  const char* soc_source = ini.get("battery", "soc_source", cfg.battery_soc_from_voltage ? "voltage" : "native");
  cfg.battery_soc_from_voltage = (strcasecmp(soc_source, "voltage") == 0);
  cfg.battery_i2c_reinit = ini.getInt("battery", "i2c_reinit", cfg.battery_i2c_reinit ? 1 : 0) != 0;
  const char* chip = ini.get("battery", "chip", "max17048");
  if      (strcasecmp(chip, "max17048") == 0 || strcasecmp(chip, "max17049") == 0) cfg.battery_chip = BatteryChip::MAX1704X;
  else if (strcasecmp(chip, "bq27441") == 0) cfg.battery_chip = BatteryChip::BQ27441;
  else if (strcasecmp(chip, "lc709203f") == 0) cfg.battery_chip = BatteryChip::LC709203F;
  else if (strcasecmp(chip, "ina219") == 0) cfg.battery_chip = BatteryChip::INA219;
  else if (strcasecmp(chip, "ina226") == 0) cfg.battery_chip = BatteryChip::INA226;
  else if (strcasecmp(chip, "axp192") == 0) cfg.battery_chip = BatteryChip::AXP192;
  else if (strcasecmp(chip, "axp2101") == 0) cfg.battery_chip = BatteryChip::AXP2101;
  else cfg.battery_chip = BatteryChip::UNKNOWN;

  // Status LED section
  const char* led_type = ini.get("status_led", "type", "none");
  if (strstr(led_type, "rgb")) cfg.status_led_type = LedType::RGB;
  else if (strstr(led_type, "single")) cfg.status_led_type = LedType::SINGLE;
  else cfg.status_led_type = LedType::NONE;

  cfg.status_led_enabled = ini.getInt("status_led", "enabled", cfg.status_led_enabled ? 1 : 0) != 0;
  cfg.status_led_active_low = ini.getInt("status_led", "active_low", cfg.status_led_active_low ? 1 : 0) != 0;
  cfg.status_led_pwm = ini.getInt("status_led", "pwm", cfg.status_led_pwm ? 1 : 0) != 0;
  cfg.status_led_pwm_freq_hz = ini.getInt("status_led", "pwm_freq_hz", cfg.status_led_pwm_freq_hz);
  cfg.status_led_pwm_res_bits = ini.getInt("status_led", "pwm_res_bits", cfg.status_led_pwm_res_bits);
  cfg.status_led_default_brightness = ini.getInt("status_led", "brightness", cfg.status_led_default_brightness);
  cfg.status_led_pin = ini.getInt("status_led", "pin", cfg.status_led_pin);
  cfg.status_led_pin_r = ini.getInt("status_led", "pin_r", cfg.status_led_pin_r);
  cfg.status_led_pin_g = ini.getInt("status_led", "pin_g", cfg.status_led_pin_g);
  cfg.status_led_pin_b = ini.getInt("status_led", "pin_b", cfg.status_led_pin_b);
  cfg.status_led_invert_r = ini.getInt("status_led", "invert_r", cfg.status_led_invert_r ? 1 : 0) != 0;
  cfg.status_led_invert_g = ini.getInt("status_led", "invert_g", cfg.status_led_invert_g ? 1 : 0) != 0;
  cfg.status_led_invert_b = ini.getInt("status_led", "invert_b", cfg.status_led_invert_b ? 1 : 0) != 0;
  cfg.status_led_channel_r = ini.getInt("status_led", "channel_r", cfg.status_led_channel_r);
  cfg.status_led_channel_g = ini.getInt("status_led", "channel_g", cfg.status_led_channel_g);
  cfg.status_led_channel_b = ini.getInt("status_led", "channel_b", cfg.status_led_channel_b);
  cfg.status_led_gamma = ini.getFloat("status_led", "gamma", cfg.status_led_gamma);
  cfg.status_led_boot_enabled = ini.getInt("status_led", "boot_enabled", cfg.status_led_boot_enabled ? 1 : 0) != 0;
}

static LedConfig makeLedConfig(const SysConfig& cfg) {
  LedConfig led{};
  led.type = cfg.status_led_type;
  led.enabled = cfg.status_led_enabled && cfg.status_led_type != LedType::NONE;
  led.active_low = cfg.status_led_active_low;
  led.pwm = cfg.status_led_pwm || led.type == LedType::RGB;
  led.pwm_freq_hz = cfg.status_led_pwm_freq_hz;
  led.pwm_res_bits = cfg.status_led_pwm_res_bits;
  led.default_brightness = cfg.status_led_default_brightness;
  led.pin = cfg.status_led_pin;
  led.pin_r = cfg.status_led_pin_r;
  led.pin_g = cfg.status_led_pin_g;
  led.pin_b = cfg.status_led_pin_b;
  led.invert_r = cfg.status_led_invert_r;
  led.invert_g = cfg.status_led_invert_g;
  led.invert_b = cfg.status_led_invert_b;
  led.channel_r = cfg.status_led_channel_r;
  led.channel_g = cfg.status_led_channel_g;
  led.channel_b = cfg.status_led_channel_b;
  led.gamma = cfg.status_led_gamma;
  led.boot_enabled = cfg.status_led_boot_enabled;

#if !LED_RGB
  if (led.type == LedType::RGB) {
    log_w("LED_RGB disabled at compile-time; skipping RGB status LED");
    led.enabled = false;
  }
#endif

  if (led.default_brightness > 255) led.default_brightness = 255;
  return led;
}

static BatteryConfig makeBatteryConfig(const SysConfig& cfg) {
  BatteryConfig b{};
  b.backend = cfg.battery_backend;
  b.chip = cfg.battery_chip;
  b.enabled = cfg.battery_enabled && cfg.battery_backend != BatteryBackend::NONE;
  b.adc_pin = cfg.battery_adc_pin;
  b.adc_atten = cfg.battery_adc_atten;
  b.divider_ratio = cfg.battery_divider_ratio;
  b.v_min = cfg.battery_v_min;
  b.v_max = cfg.battery_v_max;
  b.samples = cfg.battery_samples;
  b.ema_alpha = cfg.battery_ema_alpha;
  b.update_ms = cfg.battery_update_ms;
  b.i2c_addr = cfg.battery_i2c_addr;
  b.i2c_sda = cfg.battery_i2c_sda >= 0 ? cfg.battery_i2c_sda : cfg.i2c_sda;
  b.i2c_scl = cfg.battery_i2c_scl >= 0 ? cfg.battery_i2c_scl : cfg.i2c_scl;
  b.i2c_freq = cfg.battery_i2c_freq;
  b.shunt_ohms = cfg.battery_shunt_ohms;
  b.sense_mv_fullscale = cfg.battery_sense_mv_fullscale;
  b.soc_from_voltage = cfg.battery_soc_from_voltage;
  b.i2c_reinit = cfg.battery_i2c_reinit;
  b.wire = &Wire;
  return b;
}

static SdConfig makeSdConfig(const SysConfig& cfg) {
  SdConfig s{};
  s.enable = cfg.sd_enable;
  s.mode = cfg.sd_mode;
  s.mount_path = cfg.sd_mount_path;
  s.auto_mount = cfg.sd_auto_mount;
  s.spi_host = cfg.sd_spi_host;
  s.pin_cs = cfg.sd_pin_cs;
  s.pin_sclk = cfg.sd_pin_sclk;
  s.pin_mosi = cfg.sd_pin_mosi;
  s.pin_miso = cfg.sd_pin_miso;
  s.freq_hz = cfg.sd_freq_hz;
  s.pin_cd = cfg.sd_pin_cd;
  s.cd_active_low = cfg.sd_cd_active_low;
  s.mmc_1bit = cfg.sd_mmc_1bit;
  return s;
}

static void pump_for(uint32_t ms) {
  const uint32_t start = sys_lvgl_millis();
  while ((sys_lvgl_millis() - start) < ms) {
    sys_lvgl_pump();
    LedHal::loop();
    delay(2);
    yield();
  }
}

static void run_first_run_selector() {
#if FEATURE_FIRST_RUN_SELECT
  Serial.println("Starting first-run selector...");
  
  // Bring up display using a safe common SPI preset so we can show the selector.
  // After selection, we store the chosen preset and reboot.
  const BoardPreset* fallback = hal_findPresetById(BoardId::CYD_2432S028R);
  SysConfig tmp;
  if (fallback) SysConfigStore::applyPreset(tmp, *fallback);

  if (!sys_display_run_diagnostics(tmp, SysDisplayDiagMode::AUTO)) {
    Serial.println("Display init failed in selector, using headless mode");
    return;
  }

  sys_lvgl_attach_display(nullptr);

  SysConfig finalTmp = tmp;
  sys_display_get_final_config(finalTmp);
  g_den = ui_density_for(finalTmp.width, finalTmp.height);

  lv_obj_t* scr = lv_scr_act();
  lv_obj_clean(scr);
  SelectScreenHandles sel = ui_select_create(scr, g_den);
  ui_select_poll(sel);

  // Watchdog-safe loop with 30-second timeout
  const uint32_t selector_timeout_ms = 30000; // 30 seconds
  const uint32_t start_ms = sys_lvgl_millis();
  
  while (!sel.done) {
    // Feed watchdog and LVGL
    sys_lvgl_pump();
    lv_timer_handler_run_in_period(5); // Process any pending LVGL timers
    delay(2);
    yield();
    
    // Check timeout
    uint32_t elapsed = sys_lvgl_millis() - start_ms;
    if (elapsed >= selector_timeout_ms) {
      Serial.println("Selector timeout (30s), using fallback preset");
      sel.done = true; // Exit loop
      sel.selected_index = -1; // No selection, use fallback
      break;
    }
  }

  size_t n = 0;
  const BoardPreset* t = hal_getPresetTable(&n);
  if (sel.selected_index >= 0 && (size_t)sel.selected_index < n) {
    Serial.printf("Selector: user chose preset %d\n", sel.selected_index);
    SysConfig chosen;
    SysConfigStore::applyPreset(chosen, t[sel.selected_index]);
    // Persist and reboot
    SysConfigStore::save(chosen);
    pump_for(250);
    ESP.restart();
  } else {
    Serial.println("Selector: no selection or timeout, continuing with fallback");
    // Don't save config, continue to home screen with fallback preset
    return;
  }
#else
  // No selector: do nothing.
#endif
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n\n=== ESP32 CYD LVGL INI-Based Boot ===");

#if !FEATURE_LVGL
  Serial.println("LVGL disabled, halting");
  while (true) { delay(1000); }
#else
  Serial.println("Initializing LVGL...");
  sys_lvgl_init();
  Serial.println("[Debug] LVGL init done");

  HalManager& hal = HalManager::instance();

  // 1) CPU/PSRAM
  Serial.println("Initializing CPU...");
  bool ok_cpu = hal.cpuInit();
  g_cfg.psram_available = hal.psramAvailable();
  Serial.printf("CPU init: %d\n", ok_cpu);

  // 2) LittleFS
  Serial.println("Initializing filesystem...");
  bool ok_fs = hal.fsInit();
  Serial.printf("FS init: %d\n", ok_fs);

  if (!ok_fs) {
    Serial.println("FATAL: LittleFS failed, cannot continue");
    delay(2000);
    ESP.restart();
  }

  size_t fs_total = 0, fs_used = 0;
  if (SysLFS::fsInfo(fs_total, fs_used)) {
    Serial.printf("[LFS] total=%u used=%u bytes\n", (unsigned)fs_total, (unsigned)fs_used);
  }

  // Initialize boot recovery after FS is mounted
  BootRecovery::instance().init();

  if (BootRecovery::instance().isSafeMode()) {
    // SAFE MODE: Serial menu only
    Serial.println("\n[SAFE MODE] Entering recovery menu...");
    ProfileSelectSerial::printChipFamily();
    ProfileSelectSerial::listProfiles();
    ProfileSelectSerial::selectProfile();
    Serial.println("Rebooting...");
    delay(500);
    ESP.restart();
  }

  // Normal boot: increment counter
  BootRecovery::instance().markBootAttempt();

  // 3) Load/Select Profile INI
  Serial.println("Loading hardware profile...");
  char profilePath[128] = {0};
  ProfileINI profile;

  // Try to load previously selected profile
  if (ProfileSelectSerial::loadSelectedProfile(profilePath, sizeof(profilePath))) {
    String fullPath = "/profiles/";
    fullPath += profilePath;
    if (!profile.loadFromFile(fullPath.c_str())) {
      Serial.printf("[Profile] Failed to load %s, requiring selection\n", fullPath.c_str());
      profilePath[0] = '\0';
    } else {
      Serial.printf("[Profile] Loaded: %s\n", profilePath);
    }
  }

  // If no valid profile loaded, present serial menu
  if (profilePath[0] == '\0') {
    Serial.println("[Profile] No valid profile, showing selection menu");
    ProfileSelectSerial::printChipFamily();
    ProfileSelectSerial::listProfiles();
    
    if (!ProfileSelectSerial::selectProfile()) {
      Serial.println("User cancelled, using default");
      strcpy(profilePath, "2432S028R.ini");
    }

    // Reload the selected profile from saved file
    if (!ProfileSelectSerial::loadSelectedProfile(profilePath, sizeof(profilePath))) {
      Serial.println("FATAL: No profile persisted after selection");
      delay(2000);
      ESP.restart();
    }

    String fullPath = "/profiles/";
    fullPath += profilePath;
    if (!profile.loadFromFile(fullPath.c_str())) {
      Serial.printf("FATAL: Could not load selected profile at %s (exists=%d)\n", fullPath.c_str(), LittleFS.exists(fullPath));
      delay(2000);
      ESP.restart();
    }
  }

  // Show loaded profile info
  profile.print();

  // Build SysConfig from profile (seeded from matching preset when available)
  g_cfg = SysConfig{};
  applyProfileToConfig(profile, g_cfg);
  validateConfig(g_cfg);

  // Apply PSRAM hint from profile when provided
  if (g_cfg.psram_hint == 0) g_cfg.psram_available = false;
  else if (g_cfg.psram_hint == 1) g_cfg.psram_available = true;

  if (g_cfg.display_driver == DisplayDriver::UNKNOWN) {
    Serial.println("[Profile] Display driver not supported by current build flags");
  }

  // Status LED init
  g_led_cfg = makeLedConfig(g_cfg);
  LedHal::init(g_led_cfg);
  if (g_led_cfg.enabled && g_led_cfg.boot_enabled) {
    LedPatternState p{};
    p.pattern = (g_led_cfg.type == LedType::RGB) ? LedPattern::RAINBOW : LedPattern::BREATH;
    p.color = (g_led_cfg.type == LedType::RGB) ? 0 : 0x00FF00;
    p.period_ms = (g_led_cfg.type == LedType::RGB) ? 2000 : 1400;
    p.brightness = g_led_cfg.default_brightness;
    LedHal::setPattern(p);
    g_led_boot_active = true;
    g_led_boot_end_ms = millis() + 2000;
  }

  // 4) Display diagnostics and init
  Serial.println("Initializing display diagnostics...");
  sys_display_init_from_profile(g_cfg);
  bool ok_disp = sys_display_run_diagnostics(g_cfg, SysDisplayDiagMode::AUTO);
  SysConfig finalDisp = g_cfg;
  if (!sys_display_get_final_config(finalDisp)) {
    Serial.println("[Display] No final config resolved");
  } else {
    g_cfg = finalDisp;
  }
  Serial.printf("Display diagnostics: %d\n", ok_disp);
  if (!ok_disp) {
    Serial.println("Display diagnostics failed; entering safe mode (no LVGL)");
    ProfileSelectSerial::printChipFamily();
    ProfileSelectSerial::listProfiles();
    while (true) {
      delay(1000);
    }
  }

#if DIAG_TFT
  bool ok_diag_tft = diag_tft_run_if_enabled(g_cfg);
  Serial.printf("[TFTDIAG] %s\n", ok_diag_tft ? "PASS" : "FAIL");
  if (!ok_diag_tft && diag_halt_after()) {
    Serial.println("[TFTDIAG] Halting after diagnostic (DIAG_HALT_AFTER=1)");
    while (true) { delay(1000); }
  }
#endif
  Serial.println("[Debug] Attaching LVGL driver...");
  delay(10);
  yield();
  sys_lvgl_pump();
  sys_lvgl_attach_display(nullptr);
  Serial.println("[Debug] LVGL driver attached");

#if DIAG_LVGL
  bool ok_diag_lvgl = diag_lvgl_run_if_enabled(g_cfg);
  if (!ok_diag_lvgl) {
    Serial.println("[LVGLDIAG] FAIL");
    if (diag_halt_after()) {
      Serial.println("[LVGLDIAG] Halting after diagnostic (DIAG_HALT_AFTER=1)");
      while (true) { delay(1000); }
    }
  }
#endif

  g_den = ui_density_for(g_cfg.width, g_cfg.height);

  // Boot screen (optional)
  lv_obj_t* scr = lv_scr_act();
  lv_obj_clean(scr);
  Serial.println("[Debug] Creating boot screen...");

#if __has_include(<esp_heap_caps.h>)
  size_t heap_free = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  size_t heap_largest = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  Serial.printf("[Heap] 8bit free=%u largest=%u psram_free=%u psram_largest=%u\n",
                (unsigned)heap_free, (unsigned)heap_largest,
                (unsigned)psram_free, (unsigned)psram_largest);
#endif
  lv_mem_monitor_t mon;
  lv_mem_monitor(&mon);
  Serial.printf("[LVGL] total=%u free=%u biggest=%u frag=%u%% used=%u\n",
                (unsigned)mon.total_size, (unsigned)mon.free_size,
                (unsigned)mon.free_biggest_size, (unsigned)mon.frag_pct,
                (unsigned)mon.used_cnt);

  bootui_init("TBCC CYD LVGL");
  bootui_set_progress(0);

  bootui_set_step("CPU/PSRAM", "init");
  bootui_tick_running();
  bootui_set_step("CPU/PSRAM", ok_cpu ? "done" : "fail");
  ok_cpu ? bootui_tick_pass() : bootui_tick_fail();
  bootui_set_progress(10);

  bootui_set_step("LittleFS", "init");
  bootui_tick_running();
  bootui_set_step("LittleFS", ok_fs ? "done" : "fail");
  ok_fs ? bootui_tick_pass() : bootui_tick_fail();
  bootui_set_progress(20);

  bootui_set_step("Display", "init");
  bootui_tick_running();
  bootui_set_step("Display", ok_disp ? "done" : "fail");
  ok_disp ? bootui_tick_pass() : bootui_tick_fail();
  bootui_set_progress(30);
  bootui_pump();

  // 5) Touch
  bool ok_touch = true;
#if FEATURE_TOUCH
  const char* variant_id = profile.get("meta", "variant_id", g_cfg.board_name);
  const char* label = profile.get("meta", "label", g_cfg.board_name);
  const char* notes = profile.get("meta", "notes", "");
  const char* touchType = profile.get("touch", "type", "none");

  TouchConfig tcfg{};
  tcfg.type = touchType;
  tcfg.enabled = g_cfg.touch != TouchType::NONE;
  tcfg.spi_host = g_cfg.spi_host;
  tcfg.pin_sclk = (g_cfg.pin_touch_sclk >= 0) ? g_cfg.pin_touch_sclk : g_cfg.pin_spi_sclk;
  tcfg.pin_mosi = (g_cfg.pin_touch_mosi >= 0) ? g_cfg.pin_touch_mosi : g_cfg.pin_spi_mosi;
  tcfg.pin_miso = (g_cfg.pin_touch_miso >= 0) ? g_cfg.pin_touch_miso : g_cfg.pin_spi_miso;
  tcfg.pin_cs = g_cfg.pin_touch_cs;
  tcfg.pin_irq = g_cfg.pin_touch_irq;
  tcfg.spi_freq_hz = g_cfg.touch_spi_freq_hz;
  tcfg.pin_sda = g_cfg.i2c_sda;
  tcfg.pin_scl = g_cfg.i2c_scl;
  tcfg.i2c_addr = g_cfg.touch_i2c_addr;
  tcfg.rotation = g_cfg.touch_rotation;
  tcfg.swap_xy = g_cfg.touch_swap_xy;
  tcfg.invert_x = g_cfg.touch_invert_x;
  tcfg.invert_y = g_cfg.touch_invert_y;
  tcfg.x_min = g_cfg.touch_x_min;
  tcfg.x_max = g_cfg.touch_x_max;
  tcfg.y_min = g_cfg.touch_y_min;
  tcfg.y_max = g_cfg.touch_y_max;
  tcfg.z_min = g_cfg.touch_z_min;
  tcfg.irq_active_low = g_cfg.touch_irq_active_low;
  tcfg.logical_w = g_cfg.width;
  tcfg.logical_h = g_cfg.height;

  if (!tcfg.enabled) {
    Serial.println("[Touch] Skipped: profile touch.type=none");
    if (label && strstr(label, "XPT2046")) {
      Serial.println("[Touch][WARN] profile label mentions XPT2046 but touch.type=none");
    }
    if (notes && strstr(notes, "XPT2046")) {
      Serial.println("[Touch][WARN] profile notes mention XPT2046 but touch.type=none");
    }
    bootui_set_step("Touch", "skipped");
    bootui_tick_pass();
  } else {
    bootui_set_step("Touch", "init");
    bootui_tick_running();
    ok_touch = touch_hal_init(tcfg, variant_id);
    if (ok_touch) {
      String detail;
      if (touch_hal_probe(detail)) {
        Serial.printf("[Touch][PROBE] %s\n", detail.c_str());
      } else {
        Serial.println("[Touch][PROBE] probe failed");
      }
      const uint32_t t_end = millis() + 2000;
      while (millis() < t_end) {
        TouchPoint tp;
        if (touch_hal_read(tp) && tp.down) {
          Serial.printf("[Touch][RAW] x=%d y=%d z=%d\n", tp.x, tp.y, tp.z);
        }
        sys_lvgl_pump();
        delay(50);
        yield();
      }
      touch_hal_attach_lvgl(nullptr);
    }
    bootui_set_step("Touch", ok_touch ? "done" : "fail");
    ok_touch ? bootui_tick_pass() : bootui_tick_fail();
  }
#else
  bootui_set_step("Touch", "skipped");
  bootui_tick_pass();
#endif
  bootui_set_progress(45);

  // 6) WiFi RSSI
  bool ok_wifi = true;
#if FEATURE_WIFI_STATUS
  bootui_set_step("WiFi", "init");
  bootui_tick_running();
  ok_wifi = hal.wifiInit();
  SysWiFiStatus::init();
  bootui_set_step("WiFi", ok_wifi ? "done" : "fail");
  ok_wifi ? bootui_tick_pass() : bootui_tick_fail();
#else
  bootui_set_step("WiFi", "skipped");
  bootui_tick_pass();
#endif
  bootui_set_progress(60);

  // 7) I2C
  bool ok_i2c = true;
#if FEATURE_I2C_MONITOR
  SysI2CMon::init();
#endif
  bootui_set_step("I2C", "init");
  bootui_tick_running();
  ok_i2c = hal.i2cInit(g_cfg);
  bootui_set_step("I2C", ok_i2c ? "done" : "fail");
  ok_i2c ? bootui_tick_pass() : bootui_tick_fail();
  bootui_set_progress(80);

  // 8) SD card
  bool ok_sd = true;
#if HAL_SD_ENABLED
  SdConfig sdcfg = makeSdConfig(g_cfg);
  SDHal& sd = SDHal::instance();
  sd.initFromProfile(sdcfg);
  if (!sdcfg.enable) {
    bootui_set_step("SD", "skipped");
    bootui_tick_pass();
  } else {
    bootui_set_step("SD", "init");
    bootui_tick_running();
    ok_sd = sd.begin();
    if (ok_sd && sdcfg.auto_mount) ok_sd = sd.mount();
    if (!ok_sd) {
      Serial.printf("[SD][ERR] %s\n", sd.lastError());
    }
#if DEBUG_SD_DIAG
    if (ok_sd) SdDiag::run(sd);
#endif
    bootui_set_step("SD", ok_sd ? "done" : "fail");
    ok_sd ? bootui_tick_pass() : bootui_tick_fail();
  }
#else
  bootui_set_step("SD", "skipped");
  bootui_tick_pass();
#endif
  bootui_set_progress(82);

  // 8) Battery
  bool ok_batt = true;
#if FEATURE_BATTERY_MONITOR && HAL_BATTERY
  BatteryConfig bcfg = makeBatteryConfig(g_cfg);
  if (!bcfg.enabled) {
    bootui_set_step("Battery", "skipped");
    bootui_tick_pass();
  } else {
    bootui_set_step("Battery", "init");
    bootui_tick_running();
    ok_batt = battery_init(bcfg);
    if (ok_batt) {
      battery_tick(millis());
    } else {
      BatteryStatus st = battery_status();
      Serial.printf("[Battery] init failed: %s\n", st.last_error);
    }
#if DIAG_BATTERY
    if (ok_batt) battery_diag_run(2000);
#endif
    bootui_set_step("Battery", ok_batt ? "done" : "fail");
    ok_batt ? bootui_tick_pass() : bootui_tick_fail();
  }
#else
  bootui_set_step("Battery", "skipped");
  bootui_tick_pass();
#endif
  bootui_set_progress(85);

  // Battery + clock (optional services, but shown in status bar)
#if FEATURE_CLOCK
  SysClock::init();
#endif

  // 8) Mark boot as successful (reset failure counter)
  BootRecovery::instance().markBootSuccess();

  // UI Ready
  bootui_set_step("UI Ready", "done");
  bootui_tick_pass();
  bootui_set_progress(100);
  pump_for(350);

  // Home screen demo
  lv_obj_clean(scr);
  g_home = ui_home_create(scr, g_den);
  Serial.println("Setup complete!");
#endif
}

void loop() {
#if FEATURE_LVGL
  sys_lvgl_pump();
  LedHal::loop();

  if (g_led_boot_active && millis() > g_led_boot_end_ms) {
    g_led_boot_active = false;
    if (g_led_cfg.enabled) {
      LedHal::setSolid(0x00FF00, g_led_cfg.default_brightness);
    }
  }

  static uint32_t last = 0;
  const uint32_t now = sys_lvgl_millis();
  battery_tick(now);
  if (now - last >= 250) {
    last = now;
    ui_home_update(g_home);
  }
#else
  delay(1000);
#endif
}
