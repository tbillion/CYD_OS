#include "touch_hal.h"

#if TOUCH_HAL
#include <memory>
#include <algorithm>
#include <Arduino.h>
#include <Wire.h>
#include "touch_types.h"
#include "touch_driver_base.h"
#include "touch_calibration.h"
#include "drv_xpt2046.h"
#include "drv_gt911.h"
#include "drv_ft6x36.h"
#include "drv_stmpe610.h"
#include "drv_ns2009.h"
#include "drv_adc_resistive.h"

namespace {

SemaphoreHandle_t s_spiMutex = nullptr;
std::unique_ptr<ITouchDriver> s_drv;
TouchConfig s_cfg;
TouchCalibration s_cal;
bool s_inited = false;
lv_indev_t* s_lv_indev = nullptr;

TouchDriverType parse_type(const String& t) {
  String l = t; l.toLowerCase();
  if (l.indexOf("xpt2046") >= 0) return TouchDriverType::XPT2046;
  if (l.indexOf("gt911") >= 0) return TouchDriverType::GT911;
  if (l.indexOf("ft6") >= 0) return TouchDriverType::FT6X36;
  if (l.indexOf("stmpe610") >= 0) return TouchDriverType::STMPE610;
  if (l.indexOf("ns2009") >= 0) return TouchDriverType::NS2009;
  if (l.indexOf("adc") >= 0) return TouchDriverType::ADC_RESISTIVE;
  if (l.indexOf("resistive") >= 0) return TouchDriverType::ADC_RESISTIVE;
  if (l.indexOf("none") >= 0) return TouchDriverType::NONE;
  return TouchDriverType::NONE;
}

std::unique_ptr<ITouchDriver> make_driver(TouchDriverType t) {
  switch (t) {
#if TOUCH_XPT2046
    case TouchDriverType::XPT2046: return std::unique_ptr<ITouchDriver>(new DrvXpt2046());
#endif
#if TOUCH_GT911
    case TouchDriverType::GT911: return std::unique_ptr<ITouchDriver>(new DrvGt911());
#endif
#if TOUCH_FT6X36
    case TouchDriverType::FT6X36: return std::unique_ptr<ITouchDriver>(new DrvFt6x36());
#endif
#if TOUCH_STMPE610
    case TouchDriverType::STMPE610: return std::unique_ptr<ITouchDriver>(new DrvStmpe610());
#endif
#if TOUCH_NS2009
    case TouchDriverType::NS2009: return std::unique_ptr<ITouchDriver>(new DrvNs2009());
#endif
#if TOUCH_ADC_RESISTIVE
    case TouchDriverType::ADC_RESISTIVE: return std::unique_ptr<ITouchDriver>(new DrvAdcResistive());
#endif
    default: break;
  }
  return nullptr;
}

void apply_transform(const TouchConfig& cfg, const TouchCalibration& cal, TouchPoint& p) {
  // Calibration defaults fall back to config if present
  int16_t x_min = (cal.x_min >= 0) ? cal.x_min : cfg.x_min;
  int16_t x_max = (cal.x_max >= 0) ? cal.x_max : cfg.x_max;
  int16_t y_min = (cal.y_min >= 0) ? cal.y_min : cfg.y_min;
  int16_t y_max = (cal.y_max >= 0) ? cal.y_max : cfg.y_max;
  int16_t z_min = (cal.z_min > 0) ? cal.z_min : cfg.z_min;
  if (x_max <= x_min) { x_min = 0; x_max = 4095; }
  if (y_max <= y_min) { y_min = 0; y_max = 4095; }
  bool swap = cal.swap_xy || cfg.swap_xy;
  bool invx = cal.invert_x || cfg.invert_x;
  bool invy = cal.invert_y || cfg.invert_y;
  uint8_t rot = cal.rotation > 0 ? cal.rotation : cfg.rotation;

  if (z_min > 0 && p.z < z_min) { p.down = false; return; }
  if (!p.down) return;

  int32_t rx = p.x;
  int32_t ry = p.y;
  if (swap) std::swap(rx, ry);
  if (invx) rx = (x_max > x_min) ? (x_max - (rx - x_min)) : rx;
  if (invy) ry = (y_max > y_min) ? (y_max - (ry - y_min)) : ry;

  auto map_axis = [](int32_t v, int32_t in_min, int32_t in_max, int32_t out_max) {
    if (in_max <= in_min) return (int16_t)0;
    int32_t nv = (v - in_min);
    if (nv < 0) nv = 0;
    if (nv > (in_max - in_min)) nv = (in_max - in_min);
    return (int16_t)((nv * out_max) / (in_max - in_min));
  };

  int16_t sx = map_axis(rx, x_min, x_max, cfg.logical_w - 1);
  int16_t sy = map_axis(ry, y_min, y_max, cfg.logical_h - 1);

  switch (rot & 0x03) {
    case 1: { int16_t nx = sy; sy = cfg.logical_w - 1 - sx; sx = nx; break; }
    case 2: { sx = cfg.logical_w - 1 - sx; sy = cfg.logical_h - 1 - sy; break; }
    case 3: { int16_t nx = cfg.logical_h - 1 - sy; sy = sx; sx = nx; break; }
    default: break;
  }

  p.x = sx; p.y = sy;
}

void lvgl_read_cb(lv_indev_drv_t* drv, lv_indev_data_t* data) {
  (void)drv;
  TouchPoint p;
  if (!touch_hal_read(p)) {
    data->state = LV_INDEV_STATE_REL;
    return;
  }
  data->state = p.down ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
  data->point.x = p.x;
  data->point.y = p.y;
}
}

bool touch_hal_init(const TouchConfig& cfg, const char* variant_id) {
  if (!cfg.enabled) {
    Serial.println("[Touch] Skipped: profile touch.type=none");
    return false;
  }
  s_cfg = cfg;
  if (!s_spiMutex) s_spiMutex = xSemaphoreCreateMutex();
  const TouchDriverType t = parse_type(cfg.type);
  if (t == TouchDriverType::NONE) {
    Serial.println("[Touch] Skipped: touch disabled by type");
    return false;
  }
  s_drv = make_driver(t);
  if (!s_drv) {
    Serial.printf("[Touch] FAIL: driver not compiled for type=%s\n", cfg.type.c_str());
    return false;
  }
  touch_cal_load(variant_id, s_cal);
  if (!s_drv->begin(s_cfg, s_cal)) {
    Serial.println("[Touch] FAIL: driver init");
    s_drv.reset();
    return false;
  }
  s_inited = true;
  Serial.printf("[Touch] init type=%s freq=%luHz\n", cfg.type.c_str(), (unsigned long)cfg.spi_freq_hz);
  return true;
}

bool touch_hal_read(TouchPoint& out) {
  if (!s_inited || !s_drv) return false;
  if (!s_drv->readRaw(out)) return false;
  apply_transform(s_cfg, s_cal, out);
  return true;
}

void touch_hal_deinit() {
  if (s_drv) s_drv->stop();
  s_drv.reset();
  s_inited = false;
}

bool touch_hal_probe(String& detail) {
  if (!s_inited || !s_drv) return false;
  return s_drv->probe(detail);
}

const TouchConfig& touch_hal_get_cfg() { return s_cfg; }

void touch_hal_set_transform(bool swap_xy, bool invert_x, bool invert_y, uint8_t rotation) {
  s_cfg.swap_xy = swap_xy;
  s_cfg.invert_x = invert_x;
  s_cfg.invert_y = invert_y;
  s_cfg.rotation = rotation;
}

bool touch_hal_load_calibration(const char* variant_id) {
  return touch_cal_load(variant_id, s_cal);
}

bool touch_hal_save_calibration(const char* variant_id) {
  return touch_cal_save(variant_id, s_cal);
}

void touch_hal_attach_lvgl(lv_disp_t* /*disp*/) {
  if (!s_inited) return;
  lv_indev_drv_t d; lv_indev_drv_init(&d);
  d.type = LV_INDEV_TYPE_POINTER;
  d.read_cb = lvgl_read_cb;
  s_lv_indev = lv_indev_drv_register(&d);
}

SemaphoreHandle_t touch_hal_spi_mutex() { return s_spiMutex; }

#endif // TOUCH_HAL
