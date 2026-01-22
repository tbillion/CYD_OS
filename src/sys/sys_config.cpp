#include "sys_config.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <string.h>

static const char* kCfgPath = "/config.json";

const char* SysConfigStore::path() { return kCfgPath; }

bool SysConfigStore::exists() {
  return LittleFS.exists(kCfgPath);
}

void SysConfigStore::applyPreset(SysConfig& cfg, const BoardPreset& p) {
  cfg.version = SysConfig::kVersion;
  cfg.board_id = p.id;
  strlcpy(cfg.board_name, p.name, sizeof(cfg.board_name));
  cfg.width = p.width;
  cfg.height = p.height;
  cfg.touch = p.touch;
  cfg.display_bus = p.bus;
  cfg.display_driver = p.driver;
  cfg.i2c_sda = p.i2c_sda;
  cfg.i2c_scl = p.i2c_scl;
}

void SysConfigStore::toJson(const SysConfig& c, JsonDocument& doc) {
  doc["version"] = c.version;
  doc["board_id"] = (uint8_t)c.board_id;
  doc["board_name"] = c.board_name;
  doc["width"] = c.width;
  doc["height"] = c.height;
  doc["rotation"] = c.rotation;
  doc["touch"] = (uint8_t)c.touch;
  doc["display_bus"] = (uint8_t)c.display_bus;
  doc["display_driver"] = (uint8_t)c.display_driver;
  doc["invert"] = c.invert;
  doc["bgr"] = c.bgr;
  doc["madctl_xflip"] = c.madctl_xflip;
  doc["madctl_yflip"] = c.madctl_yflip;
  doc["psram_hint"] = c.psram_hint;
  doc["psram_available"] = c.psram_available;

  JsonObject i2c = doc["i2c"].to<JsonObject>();
  i2c["sda"] = c.i2c_sda;
  i2c["scl"] = c.i2c_scl;

  JsonObject spi = doc["spi"].to<JsonObject>();
  spi["mosi"] = c.pin_spi_mosi;
  spi["miso"] = c.pin_spi_miso;
  spi["sclk"] = c.pin_spi_sclk;
  spi["host"] = c.spi_host;
  spi["freq_write_hz"] = c.spi_freq_write_hz;
  spi["freq_read_hz"] = c.spi_freq_read_hz;
  spi["tft_cs"] = c.pin_tft_cs;
  spi["tft_dc"] = c.pin_tft_dc;
  spi["tft_rst"] = c.pin_tft_rst;
  spi["tft_bl"] = c.pin_tft_bl;
  spi["lvgl_buf_pct"] = c.lvgl_buf_pct;
  spi["lvgl_buf_px"] = c.lvgl_buf_pixels;
  spi["lvgl_double"] = c.lvgl_double_buffer;

  JsonObject touch = doc["touch_pins"].to<JsonObject>();
  touch["cs"] = c.pin_touch_cs;
  touch["irq"] = c.pin_touch_irq;
  touch["sclk"] = c.pin_touch_sclk;
  touch["mosi"] = c.pin_touch_mosi;
  touch["miso"] = c.pin_touch_miso;

  JsonObject rgb = doc["rgb"].to<JsonObject>();
  rgb["pclk"] = c.pin_rgb_pclk;
  rgb["vsync"] = c.pin_rgb_vsync;
  rgb["hsync"] = c.pin_rgb_hsync;
  rgb["de"] = c.pin_rgb_de;
  rgb["disp_en"] = c.pin_rgb_disp_en;
  rgb["pclk_hz"] = c.rgb_pclk_hz;
  rgb["hsync_pulse"] = c.rgb_hsync_pulse;
  rgb["hsync_back_porch"] = c.rgb_hsync_back_porch;
  rgb["hsync_front_porch"] = c.rgb_hsync_front_porch;
  rgb["vsync_pulse"] = c.rgb_vsync_pulse;
  rgb["vsync_back_porch"] = c.rgb_vsync_back_porch;
  rgb["vsync_front_porch"] = c.rgb_vsync_front_porch;
  rgb["hsync_polarity"] = c.rgb_hsync_polarity;
  rgb["vsync_polarity"] = c.rgb_vsync_polarity;
  rgb["pclk_active_neg"] = c.rgb_pclk_active_neg;
  rgb["pclk_idle_high"] = c.rgb_pclk_idle_high;
  rgb["de_idle_high"] = c.rgb_de_idle_high;

  JsonArray d = rgb["data"].to<JsonArray>();
  for (int i = 0; i < 16; i++) d.add(c.pin_rgb_data[i]);
}

bool SysConfigStore::fromJson(SysConfig& c, const JsonDocument& doc) {
  if (!doc["version"].is<uint32_t>()) return false;
  c.version = doc["version"].as<uint32_t>();
  c.board_id = (BoardId)doc["board_id"].as<uint8_t>();
  const char* bn = doc["board_name"] | "";
  strlcpy(c.board_name, bn, sizeof(c.board_name));
  c.width = doc["width"] | c.width;
  c.height = doc["height"] | c.height;
  c.rotation = doc["rotation"] | c.rotation;
  c.touch = (TouchType)(doc["touch"] | (uint8_t)c.touch);
  c.display_bus = (DisplayBusType)(doc["display_bus"] | (uint8_t)c.display_bus);
  c.display_driver = (DisplayDriver)(doc["display_driver"] | (uint8_t)c.display_driver);
  c.invert = doc["invert"] | c.invert;
  c.bgr = doc["bgr"] | c.bgr;
  c.madctl_xflip = doc["madctl_xflip"] | c.madctl_xflip;
  c.madctl_yflip = doc["madctl_yflip"] | c.madctl_yflip;
  c.psram_hint = doc["psram_hint"] | c.psram_hint;
  c.psram_available = doc["psram_available"] | c.psram_available;

  if (doc["i2c"].is<JsonObject>()) {
    c.i2c_sda = doc["i2c"]["sda"] | c.i2c_sda;
    c.i2c_scl = doc["i2c"]["scl"] | c.i2c_scl;
  }

  if (doc["spi"].is<JsonObject>()) {
    c.pin_spi_mosi = doc["spi"]["mosi"] | c.pin_spi_mosi;
    c.pin_spi_miso = doc["spi"]["miso"] | c.pin_spi_miso;
    c.pin_spi_sclk = doc["spi"]["sclk"] | c.pin_spi_sclk;
    c.spi_host = doc["spi"]["host"] | c.spi_host;
    c.spi_freq_write_hz = doc["spi"]["freq_write_hz"] | c.spi_freq_write_hz;
    c.spi_freq_read_hz = doc["spi"]["freq_read_hz"] | c.spi_freq_read_hz;
    c.pin_tft_cs = doc["spi"]["tft_cs"] | c.pin_tft_cs;
    c.pin_tft_dc = doc["spi"]["tft_dc"] | c.pin_tft_dc;
    c.pin_tft_rst = doc["spi"]["tft_rst"] | c.pin_tft_rst;
    c.pin_tft_bl = doc["spi"]["tft_bl"] | c.pin_tft_bl;
    c.lvgl_buf_pct = doc["spi"]["lvgl_buf_pct"] | c.lvgl_buf_pct;
    c.lvgl_buf_pixels = doc["spi"]["lvgl_buf_px"] | c.lvgl_buf_pixels;
    c.lvgl_double_buffer = doc["spi"]["lvgl_double"] | c.lvgl_double_buffer;
  }

  if (doc["touch_pins"].is<JsonObject>()) {
    c.pin_touch_cs = doc["touch_pins"]["cs"] | c.pin_touch_cs;
    c.pin_touch_irq = doc["touch_pins"]["irq"] | c.pin_touch_irq;
    c.pin_touch_sclk = doc["touch_pins"]["sclk"] | c.pin_touch_sclk;
    c.pin_touch_mosi = doc["touch_pins"]["mosi"] | c.pin_touch_mosi;
    c.pin_touch_miso = doc["touch_pins"]["miso"] | c.pin_touch_miso;
  }

  if (doc["rgb"].is<JsonObjectConst>()) {
    JsonObjectConst rgb = doc["rgb"].as<JsonObjectConst>();
    c.pin_rgb_pclk = rgb["pclk"] | c.pin_rgb_pclk;
    c.pin_rgb_vsync = rgb["vsync"] | c.pin_rgb_vsync;
    c.pin_rgb_hsync = rgb["hsync"] | c.pin_rgb_hsync;
    c.pin_rgb_de = rgb["de"] | c.pin_rgb_de;
    c.pin_rgb_disp_en = rgb["disp_en"] | c.pin_rgb_disp_en;
    c.rgb_pclk_hz = rgb["pclk_hz"] | c.rgb_pclk_hz;
    c.rgb_hsync_pulse = rgb["hsync_pulse"] | c.rgb_hsync_pulse;
    c.rgb_hsync_back_porch = rgb["hsync_back_porch"] | c.rgb_hsync_back_porch;
    c.rgb_hsync_front_porch = rgb["hsync_front_porch"] | c.rgb_hsync_front_porch;
    c.rgb_vsync_pulse = rgb["vsync_pulse"] | c.rgb_vsync_pulse;
    c.rgb_vsync_back_porch = rgb["vsync_back_porch"] | c.rgb_vsync_back_porch;
    c.rgb_vsync_front_porch = rgb["vsync_front_porch"] | c.rgb_vsync_front_porch;
    c.rgb_hsync_polarity = rgb["hsync_polarity"] | c.rgb_hsync_polarity;
    c.rgb_vsync_polarity = rgb["vsync_polarity"] | c.rgb_vsync_polarity;
    c.rgb_pclk_active_neg = rgb["pclk_active_neg"] | c.rgb_pclk_active_neg;
    c.rgb_pclk_idle_high = rgb["pclk_idle_high"] | c.rgb_pclk_idle_high;
    c.rgb_de_idle_high = rgb["de_idle_high"] | c.rgb_de_idle_high;

    if (rgb["data"].is<JsonArrayConst>()) {
      JsonArrayConst d = rgb["data"].as<JsonArrayConst>();
      for (int i = 0; i < 16 && i < (int)d.size(); i++) {
        c.pin_rgb_data[i] = d[i] | c.pin_rgb_data[i];
      }
    }
  }

  return true;
}

bool SysConfigStore::load(SysConfig& out) {
  File f = LittleFS.open(kCfgPath, "r");
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  SysConfig tmp = out;
  if (!fromJson(tmp, doc)) return false;

  // Versioning hook: future migrations go here.
  if (tmp.version != SysConfig::kVersion) {
    // For now, accept older versions if fields exist.
  }

  out = tmp;
  return true;
}

bool SysConfigStore::save(const SysConfig& cfg) {
  File f = LittleFS.open(kCfgPath, "w");
  if (!f) return false;

  JsonDocument doc;
  toJson(cfg, doc);
  if (serializeJsonPretty(doc, f) == 0) {
    f.close();
    return false;
  }
  f.close();
  return true;
}
