#pragma once
#include <lvgl.h>
#include "ui_density.h"

struct StatusBarHandles {
  lv_obj_t* root;
  lv_obj_t* btn_left;
  lv_obj_t* wifi;
  lv_obj_t* i2c;
  lv_obj_t* batt;
  lv_obj_t* clock;
};

StatusBarHandles ui_status_bar_create(lv_obj_t* parent, const UiDensity& d);
void ui_status_bar_update(const StatusBarHandles& h);
