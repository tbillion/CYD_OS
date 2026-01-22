#include "ui_boot.h"
#include "../../include/config_features.h"

#include <stdio.h>
#include <Arduino.h>

#if FEATURE_BOOT_PROGRESS

namespace {
struct BootUi {
  lv_obj_t* root = nullptr;
  lv_obj_t* bar = nullptr;
  lv_obj_t* seg_r = nullptr;
  lv_obj_t* seg_y = nullptr;
  lv_obj_t* seg_g = nullptr;
  lv_obj_t* system = nullptr;
  lv_obj_t* status = nullptr;
  lv_obj_t* tick = nullptr;
  uint8_t progress = 0;
  uint8_t dot_state = 0;
} g_ui;

lv_color_t c_white = lv_color_white();
lv_color_t c_green = lv_color_make(0, 220, 0);
lv_color_t c_red = lv_color_make(220, 0, 0);
lv_color_t c_gray = lv_color_make(50, 50, 50);

void pump_once() {
  lv_timer_handler();
  delay(1);
}

void update_segments() {
  if (!g_ui.bar) return;
  int32_t w = lv_obj_get_width(g_ui.bar);
  int32_t fill = (w * g_ui.progress) / 100;
  int32_t third = (fill + 2) / 3; // smooth split
  int32_t r = min(third, fill);
  int32_t y = min(third, max(fill - r, 0));
  int32_t g = max(fill - r - y, 0);

  lv_obj_set_width(g_ui.seg_r, r);
  lv_obj_set_width(g_ui.seg_y, y);
  lv_obj_set_width(g_ui.seg_g, g);
}

void set_status_text(const char* txt) {
  if (!g_ui.status) return;
  lv_label_set_text(g_ui.status, txt ? txt : "");
  lv_color_t col = c_white;
  if (txt && (!strcasecmp(txt, "done") || !strcasecmp(txt, "skipped"))) col = c_green;
  else if (txt && (!strcasecmp(txt, "fail") || !strcasecmp(txt, "failed"))) col = c_red;
  lv_obj_set_style_text_color(g_ui.status, col, 0);
}
} // namespace

void bootui_init(const char* title) {
  pump_once();
  lv_obj_t* parent = lv_scr_act();
  lv_obj_clean(parent);

  g_ui = BootUi{};

  g_ui.root = lv_obj_create(parent);
  lv_obj_remove_style_all(g_ui.root);
  lv_obj_set_size(g_ui.root, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(g_ui.root, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(g_ui.root, LV_OPA_COVER, 0);
  lv_obj_set_flex_flow(g_ui.root, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_all(g_ui.root, 8, 0);
  lv_obj_set_style_pad_row(g_ui.root, 8, 0);

  lv_obj_t* lbl = lv_label_create(g_ui.root);
  lv_label_set_text(lbl, title && title[0] ? title : "TBCC CYD LVGL");
  lv_obj_set_style_text_color(lbl, c_white, 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(lbl, LV_PCT(100));

  g_ui.bar = lv_obj_create(g_ui.root);
  lv_obj_remove_style_all(g_ui.bar);
  lv_obj_set_style_border_color(g_ui.bar, c_gray, 0);
  lv_obj_set_style_border_width(g_ui.bar, 2, 0);
  lv_obj_set_style_bg_color(g_ui.bar, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(g_ui.bar, LV_OPA_COVER, 0);
  lv_obj_set_height(g_ui.bar, 18);
  lv_obj_set_width(g_ui.bar, LV_PCT(100));
  lv_obj_set_style_pad_all(g_ui.bar, 2, 0);
  lv_obj_set_layout(g_ui.bar, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(g_ui.bar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(g_ui.bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  g_ui.seg_r = lv_obj_create(g_ui.bar);
  lv_obj_remove_style_all(g_ui.seg_r);
  lv_obj_set_style_bg_color(g_ui.seg_r, lv_color_make(255, 0, 0), 0);
  lv_obj_set_style_bg_opa(g_ui.seg_r, LV_OPA_COVER, 0);
  lv_obj_set_height(g_ui.seg_r, LV_PCT(100));

  g_ui.seg_y = lv_obj_create(g_ui.bar);
  lv_obj_remove_style_all(g_ui.seg_y);
  lv_obj_set_style_bg_color(g_ui.seg_y, lv_color_make(255, 255, 0), 0);
  lv_obj_set_style_bg_opa(g_ui.seg_y, LV_OPA_COVER, 0);
  lv_obj_set_height(g_ui.seg_y, LV_PCT(100));

  g_ui.seg_g = lv_obj_create(g_ui.bar);
  lv_obj_remove_style_all(g_ui.seg_g);
  lv_obj_set_style_bg_color(g_ui.seg_g, lv_color_make(0, 200, 0), 0);
  lv_obj_set_style_bg_opa(g_ui.seg_g, LV_OPA_COVER, 0);
  lv_obj_set_height(g_ui.seg_g, LV_PCT(100));

  // Row of fields
  lv_obj_t* row = lv_obj_create(g_ui.root);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, LV_PCT(100));
  lv_obj_set_layout(row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(row, 4, 0);

  g_ui.system = lv_label_create(row);
  lv_obj_set_style_text_color(g_ui.system, c_white, 0);
  lv_label_set_text(g_ui.system, "System: --");

  g_ui.status = lv_label_create(row);
  lv_obj_set_style_text_color(g_ui.status, c_white, 0);
  lv_label_set_text(g_ui.status, "Status: init");

  g_ui.tick = lv_label_create(row);
  lv_obj_set_style_text_color(g_ui.tick, c_white, 0);
  lv_label_set_text(g_ui.tick, "...");

  update_segments();
  pump_once();
}

void bootui_set_step(const char* systemName, const char* statusText) {
  if (g_ui.system) {
    char buf[64];
    snprintf(buf, sizeof(buf), "System: %s", systemName ? systemName : "--");
    lv_label_set_text(g_ui.system, buf);
  }
  if (g_ui.tick) {
    lv_label_set_text(g_ui.tick, "...");
    lv_obj_set_style_text_color(g_ui.tick, c_white, 0);
  }
  if (g_ui.status) {
    char buf[64];
    snprintf(buf, sizeof(buf), "Status: %s", statusText ? statusText : "");
    lv_label_set_text(g_ui.status, buf);
    // color handled by helper based on raw status word
  }
  set_status_text(statusText);
  pump_once();
}

void bootui_tick_running() {
  if (!g_ui.tick) return;
  static const char* dots[3] = {".", "..", "..."};
  g_ui.dot_state = (g_ui.dot_state + 1) % 3;
  lv_label_set_text(g_ui.tick, dots[g_ui.dot_state]);
  lv_obj_set_style_text_color(g_ui.tick, c_white, 0);
  pump_once();
}

void bootui_tick_pass() {
  if (!g_ui.tick) return;
  lv_label_set_text(g_ui.tick, "\xE2\x9C\x93");
  lv_obj_set_style_text_color(g_ui.tick, c_green, 0);
  pump_once();
}

void bootui_tick_fail() {
  if (!g_ui.tick) return;
  lv_label_set_text(g_ui.tick, "X");
  lv_obj_set_style_text_color(g_ui.tick, c_red, 0);
  pump_once();
}

void bootui_set_progress(uint8_t percent) {
  g_ui.progress = percent > 100 ? 100 : percent;
  update_segments();
  pump_once();
}

void bootui_pump(uint32_t ms_budget) {
  uint32_t start = millis();
  while ((millis() - start) < ms_budget) {
    lv_timer_handler();
    delay(1);
  }
}

#else
void bootui_init(const char*) {}
void bootui_set_step(const char*, const char*) {}
void bootui_tick_running() {}
void bootui_tick_pass() {}
void bootui_tick_fail() {}
void bootui_set_progress(uint8_t) {}
void bootui_pump(uint32_t) {}
#endif
