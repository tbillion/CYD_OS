#include "sys_lvgl_port.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "sys_display.h"
#include "../diagnostics/diag_lvgl.h"

static uint32_t s_lastPump = 0;
static uint32_t s_lastTickMs = 0;

uint32_t sys_lvgl_millis() {
  return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

void sys_lvgl_init() {
  lv_init();
  s_lastPump = sys_lvgl_millis();
  s_lastTickMs = s_lastPump;
}

void sys_lvgl_attach_display(lv_disp_drv_t* out_drv) {
  sys_display_lvgl_attach(out_drv);
}

void sys_lvgl_pump() {
  const uint32_t now = sys_lvgl_millis();
  // Advance LVGL tick based on elapsed ms since last pump.
  if (now > s_lastTickMs) {
    lv_tick_inc(now - s_lastTickMs);
    s_lastTickMs = now;
  }
  // Keep LVGL responsive during boot/init.
  if (now - s_lastPump >= 5) {
    lv_timer_handler();
    diag_lvgl_on_handler();
    s_lastPump = now;
  }
  // Yield to avoid WDT resets.
  delay(1);
}
