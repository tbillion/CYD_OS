#pragma once
#include <lvgl.h>
#include "ui_density.h"

struct HomeScreenHandles {
  lv_obj_t* root;
  lv_obj_t* topbar;
  lv_obj_t* clock;
  lv_obj_t* icons;
};

HomeScreenHandles ui_home_create(lv_obj_t* parent, const UiDensity& d);
void ui_home_update(HomeScreenHandles& h);
