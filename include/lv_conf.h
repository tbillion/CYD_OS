/*
 * ESP32/CYD LVGL Configuration
 * Minimal, modular LVGL 8.x setup for Arduino-based projects
 * with compile-time feature flags for optional subsystems.
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>
#include <stdbool.h>

/* =============================
   Color Depth & Format
   ============================= */

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/* =============================
   Logging & Assertions
   ============================= */

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 0
#define LV_USE_ASSERT_MALLOC 0
#define LV_USE_ASSERT_STYLE 0
#define LV_USE_ASSERT_MEM_INTEGRITY 0

/* =============================
   Memory Management
   ============================= */

#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (48U * 1024U)
#define LV_MEM_BUF_MAX_NUM 16

/* =============================
   Tick & System Time
   ============================= */

#define LV_USE_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE <Arduino.h>
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

/* =============================
   Fonts
   ============================= */

#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_FONT_MONTSERRAT_8 0
#define LV_FONT_MONTSERRAT_10 0
#define LV_FONT_MONTSERRAT_18 0
#define LV_FONT_MONTSERRAT_20 0
#define LV_FONT_MONTSERRAT_22 0
#define LV_FONT_MONTSERRAT_24 0
#define LV_FONT_MONTSERRAT_26 0
#define LV_FONT_MONTSERRAT_28 0

/* =============================
   Widget / Component Support
   ============================= */

/* Basic widgets required by boot screen and status bar */
#define LV_USE_BAR 1
#define LV_USE_BTN 1
#define LV_USE_LABEL 1

/* Optional but commonly used */
#define LV_USE_DROPDOWN 1
#define LV_USE_LIST 1

/* Image widget (icons in status bar, etc.) */
#define LV_USE_IMG 1

/* Disable unused/heavy widgets */
#define LV_USE_CHART 0
#define LV_USE_TABLE 0
#define LV_USE_CANVAS 0
#define LV_USE_CHECKBOX 0
#define LV_USE_SLIDER 0
#define LV_USE_ROLLER 0
#define LV_USE_SPINBOX 0
#define LV_USE_TEXTAREA 0
#define LV_USE_SPINBOX 0
#define LV_USE_KEYBOARD 0
#define LV_USE_MSGBOX 0
#define LV_USE_MENU 0
#define LV_USE_FLEX 1

/* =============================
   Image Decoder
   ============================= */

#define LV_USE_IMG_DECODER 0

/* =============================
   Themes
   ============================= */

#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 0

#define LV_USE_THEME_BASIC 0
#define LV_USE_THEME_MONO 0

/* =============================
   Drawing & Rendering
   ============================= */

/* LovyanGFX handles double buffering, not LVGL */
#define LV_USE_DRAW_BASIC 1

/* Complex drawing required by extra widgets (meter, gauge, etc.) */
#define LV_DRAW_COMPLEX 1

/* =============================
   Miscellaneous
   ============================= */

#define LV_USE_USER_DATA 1

/* Disable demos, benchmarks, and filesystem drivers */
#define LV_USE_DEMO_WIDGETS 0
#define LV_USE_DEMO_KEYPAD 0
#define LV_USE_DEMO_BENCHMARK 0
#define LV_USE_DEMO_STRESS 0

/* No filesystem drivers (LittleFS handled by app) */
#define LV_USE_FS_STDIO 0
#define LV_USE_FS_POSIX 0
#define LV_USE_FS_WIN32 0
#define LV_USE_FS_FATFS 0

#endif /* LV_CONF_H */
