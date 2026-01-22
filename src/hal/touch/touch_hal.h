#pragma once
#include <lvgl.h>
#include "touch_types.h"
#include "touch_calibration.h"

#ifndef TOUCH_HAL
#define TOUCH_HAL 0
#endif

#if TOUCH_HAL
bool touch_hal_init(const TouchConfig& cfg, const char* variant_id);
bool touch_hal_read(TouchPoint& out);
void touch_hal_deinit();
bool touch_hal_probe(String& detail);
const TouchConfig& touch_hal_get_cfg();
void touch_hal_set_transform(bool swap_xy, bool invert_x, bool invert_y, uint8_t rotation);
bool touch_hal_load_calibration(const char* variant_id);
bool touch_hal_save_calibration(const char* variant_id);
void touch_hal_attach_lvgl(lv_disp_t* disp);
SemaphoreHandle_t touch_hal_spi_mutex();
#else
inline bool touch_hal_init(const TouchConfig&, const char*) { return false; }
inline bool touch_hal_read(TouchPoint&) { return false; }
inline void touch_hal_deinit() {}
inline bool touch_hal_probe(String&) { return false; }
inline const TouchConfig& touch_hal_get_cfg() { static TouchConfig c; return c; }
inline void touch_hal_set_transform(bool, bool, bool, uint8_t) {}
inline bool touch_hal_load_calibration(const char*) { return false; }
inline bool touch_hal_save_calibration(const char*) { return false; }
inline void touch_hal_attach_lvgl(lv_disp_t*) {}
inline SemaphoreHandle_t touch_hal_spi_mutex() { return nullptr; }
#endif
