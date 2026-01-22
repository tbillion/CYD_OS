#include "ui_status_bar.h"
#include "../../include/config_features.h"

#include <stdio.h>
#include "../../include/config_model.h"

#if FEATURE_STATUS_BAR
#include "../sys/sys_wifi_status.h"
#include "../sys/sys_i2c_monitor.h"
#include "../sys/sys_battery.h"
#include "../sys/sys_clock.h"

static void left_btn_cb(lv_event_t* e) {
  (void)e;
  // Stub hook: menu/home to be integrated by application layer.
}

StatusBarHandles ui_status_bar_create(lv_obj_t* parent, const UiDensity& d) {
  StatusBarHandles h{0};
  h.root = lv_obj_create(parent);
  lv_obj_remove_style_all(h.root);
  lv_obj_set_size(h.root, LV_PCT(100), d.status_h);
  lv_obj_set_flex_flow(h.root, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(h.root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_left(h.root, d.pad, 0);
  lv_obj_set_style_pad_right(h.root, d.pad, 0);
  lv_obj_set_style_pad_top(h.root, 2, 0);
  lv_obj_set_style_pad_bottom(h.root, 2, 0);
  lv_obj_set_style_bg_opa(h.root, LV_OPA_80, 0);
  lv_obj_set_style_bg_color(h.root, lv_color_black(), 0);

  h.btn_left = lv_btn_create(h.root);
  lv_obj_set_size(h.btn_left, d.status_h - 4, d.status_h - 4);
  lv_obj_add_event_cb(h.btn_left, left_btn_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* lbl = lv_label_create(h.btn_left);
  lv_label_set_text(lbl, LV_SYMBOL_HOME);
  lv_obj_center(lbl);

  h.wifi = lv_label_create(h.root);
  lv_label_set_text(h.wifi, LV_SYMBOL_WIFI " --");
  lv_obj_set_style_pad_left(h.wifi, d.gap, 0);

  h.i2c = lv_label_create(h.root);
  lv_label_set_text(h.i2c, "I2C 0");
  lv_obj_set_style_pad_left(h.i2c, d.gap, 0);

  h.batt = lv_label_create(h.root);
  lv_label_set_text(h.batt, LV_SYMBOL_BATTERY_EMPTY " --%");
  lv_obj_set_style_pad_left(h.batt, d.gap, 0);

  // Spacer
  lv_obj_t* spacer = lv_obj_create(h.root);
  lv_obj_remove_style_all(spacer);
  lv_obj_set_flex_grow(spacer, 1);

  h.clock = lv_label_create(h.root);
  lv_label_set_text(h.clock, "--:--");

  return h;
}

void ui_status_bar_update(const StatusBarHandles& h) {
  if (!h.root) return;

#if FEATURE_WIFI_STATUS
  int r = SysWiFiStatus::rssi();
  char buf[32];
  if (r <= -120) {
    snprintf(buf, sizeof(buf), "%s --", LV_SYMBOL_CLOSE);
  } else {
    snprintf(buf, sizeof(buf), "%s %ddBm", LV_SYMBOL_WIFI, r);
  }
  lv_label_set_text(h.wifi, buf);
#endif

#if FEATURE_I2C_MONITOR
  char i2cbuf[32];
  const bool tx = SysI2CMon::txPulse();
  const bool rx = SysI2CMon::rxPulse();
  snprintf(i2cbuf, sizeof(i2cbuf), "I2C %u %s%s", (unsigned)SysI2CMon::deviceCount(), tx?"T":"", rx?"R":"");
  lv_label_set_text(h.i2c, i2cbuf);
#endif

#if FEATURE_BATTERY_MONITOR
  const int p = SysBattery::percent();
  const float v = SysBattery::voltage();
  char bbuf[32];
  if (v > 0.01f) {
    snprintf(bbuf, sizeof(bbuf), "%s %d%% %.2fV", LV_SYMBOL_BATTERY_FULL, p, v);
  } else {
    snprintf(bbuf, sizeof(bbuf), "%s %d%%", LV_SYMBOL_BATTERY_FULL, p);
  }
  lv_label_set_text(h.batt, bbuf);
#endif

#if FEATURE_CLOCK
  char tbuf[9];
  if (ClockModel::SHOW_SECONDS) {
    SysClock::getHHMMSS(tbuf);
  } else {
    char s6[6];
    SysClock::getHHMM(s6);
    snprintf(tbuf, sizeof(tbuf), "%s", s6);
  }
  lv_label_set_text(h.clock, tbuf);
#endif
}

#else
StatusBarHandles ui_status_bar_create(lv_obj_t*, const UiDensity&) { return StatusBarHandles{0}; }
void ui_status_bar_update(const StatusBarHandles&) {}
#endif
