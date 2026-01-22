#include "ui_select.h"
#include "../../include/config_features.h"

#if FEATURE_FIRST_RUN_SELECT

#include "../hal/hal_variants.h"

static void confirm_cb(lv_event_t* e) {
  SelectScreenHandles* h = (SelectScreenHandles*)lv_event_get_user_data(e);
  if (!h) return;
  h->done = true;
  uint16_t idx = lv_dropdown_get_selected(h->dd);
  h->selected_index = (int)idx;
}

SelectScreenHandles ui_select_create(lv_obj_t* parent, const UiDensity& d) {
  SelectScreenHandles h{};
  h.done = false;
  h.selected_index = -1;

  h.root = lv_obj_create(parent);
  lv_obj_remove_style_all(h.root);
  lv_obj_set_size(h.root, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(h.root, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(h.root, LV_OPA_COVER, 0);
  lv_obj_set_flex_flow(h.root, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(h.root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(h.root, d.pad * 2, 0);
  lv_obj_set_style_pad_row(h.root, d.gap * 2, 0);

  lv_obj_t* title = lv_label_create(h.root);
  lv_label_set_text(title, "First Run: Select Hardware");
  lv_obj_set_style_text_color(title, lv_color_white(), 0);

  h.dd = lv_dropdown_create(h.root);
  lv_obj_set_width(h.dd, LV_PCT(100));

  // Build dropdown list from preset table.
  size_t n = 0;
  const BoardPreset* t = hal_getPresetTable(&n);
  lv_dropdown_clear_options(h.dd);
  for (size_t i = 0; i < n; i++) {
    lv_dropdown_add_option(h.dd, t[i].name, LV_DROPDOWN_POS_LAST);
  }

  h.btn = lv_btn_create(h.root);
  lv_obj_set_width(h.btn, LV_PCT(100));
  lv_obj_add_event_cb(h.btn, confirm_cb, LV_EVENT_CLICKED, &h);
  lv_obj_t* lbl = lv_label_create(h.btn);
  lv_label_set_text(lbl, "Save & Reboot");
  lv_obj_center(lbl);

  // IMPORTANT: callback needs stable storage; we'll patch user_data after creation.
  // (The caller stores handles and then updates event user_data to &handles.)

  return h;
}

void ui_select_poll(SelectScreenHandles& h) {
  // Patch event user data to stable address
  if (h.btn) {
    // Ensure user_data points to current handle struct
    // LVGL doesn't provide a direct getter; we set it repeatedly (cheap).
    lv_obj_remove_event_cb(h.btn, confirm_cb);
    lv_obj_add_event_cb(h.btn, confirm_cb, LV_EVENT_CLICKED, &h);
  }
}

#else
SelectScreenHandles ui_select_create(lv_obj_t*, const UiDensity&) { return SelectScreenHandles{}; }
void ui_select_poll(SelectScreenHandles&) {}
#endif
