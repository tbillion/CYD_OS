#pragma once
#include <stdint.h>
#include <lvgl.h>

// Exposed to lv_conf.h
uint32_t sys_lvgl_millis();

// Initialize LVGL core + tick.
void sys_lvgl_init();

// Attach display + (optional) touch drivers.
void sys_lvgl_attach_display(lv_disp_drv_t* out_drv);

// Pump LVGL regularly.
void sys_lvgl_pump();
