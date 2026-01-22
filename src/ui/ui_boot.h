#pragma once
#include <lvgl.h>
#include "ui_density.h"

enum class BootStep : uint8_t {
  CPU_PSRAM = 0,
  LITTLEFS,
  DISPLAY_INIT,
  TOUCH,
  WIFI_RSSI,
  I2C,
  UI_READY,
  COUNT
};

// New boot UI API
void bootui_init(const char* title);
void bootui_set_step(const char* systemName, const char* statusText);
void bootui_tick_running();
void bootui_tick_pass();
void bootui_tick_fail();
void bootui_set_progress(uint8_t percent);
void bootui_pump(uint32_t ms_budget = 5);
