#include "ui_home.h"
#include "../../include/config_features.h"

HomeScreenHandles ui_home_create(lv_obj_t* parent, const UiDensity& d) {
  HomeScreenHandles h{};
  h.root = lv_obj_create(parent);
  lv_obj_remove_style_all(h.root);
  lv_obj_set_size(h.root, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(h.root, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(h.root, LV_OPA_COVER, 0);
  lv_obj_set_flex_flow(h.root, LV_FLEX_FLOW_COLUMN);

#if FEATURE_STATUS_BAR
  // Top bar: hamburger, clock, status icons
  h.topbar = lv_obj_create(h.root);
  lv_obj_remove_style_all(h.topbar);
  lv_obj_set_style_bg_color(h.topbar, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(h.topbar, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(h.topbar, d.pad, 0);
  lv_obj_set_width(h.topbar, LV_PCT(100));
  lv_obj_set_layout(h.topbar, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(h.topbar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(h.topbar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t* menu = lv_label_create(h.topbar);
  lv_label_set_text(menu, "≡");
  lv_obj_set_style_text_color(menu, lv_color_white(), 0);

  h.clock = lv_label_create(h.topbar);
  lv_label_set_text(h.clock, "--:--");
  lv_obj_set_style_text_color(h.clock, lv_color_white(), 0);

  h.icons = lv_obj_create(h.topbar);
  lv_obj_remove_style_all(h.icons);
  lv_obj_set_layout(h.icons, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(h.icons, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(h.icons, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(h.icons, d.gap, 0);
  lv_obj_set_style_bg_opa(h.icons, LV_OPA_TRANSP, 0);

  lv_obj_t* wifi = lv_label_create(h.icons);
  lv_label_set_text(wifi, "WiFi");
  lv_obj_set_style_text_color(wifi, lv_color_white(), 0);

  lv_obj_t* bat = lv_label_create(h.icons);
  lv_label_set_text(bat, "Bat");
  lv_obj_set_style_text_color(bat, lv_color_white(), 0);

  lv_obj_t* i2c = lv_label_create(h.icons);
  lv_label_set_text(i2c, "I2C");
  lv_obj_set_style_text_color(i2c, lv_color_white(), 0);
#endif

  lv_obj_t* body = lv_obj_create(h.root);
  lv_obj_set_flex_grow(body, 1);
  lv_obj_set_width(body, LV_PCT(100));
  lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(body, d.pad*2, 0);

  lv_obj_t* label = lv_label_create(body);
  lv_label_set_text(label, "Home Screen\n\nTemplate: status bar is global\nNo web services. LittleFS only.\n\nIntegration points:\n- Touch drivers\n- Real i2c scanning\n- NTP (optional)\n- App screens");
  lv_obj_set_style_text_color(label, lv_color_white(), 0);

  return h;
}

void ui_home_update(HomeScreenHandles& h) {
#if FEATURE_STATUS_BAR
  if (h.clock) {
    // Placeholder clock: toggle every call
    static bool flip = false;
    flip = !flip;
    lv_label_set_text(h.clock, flip ? "12:00" : "12:01");
  }
#endif
}
