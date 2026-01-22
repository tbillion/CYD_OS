#pragma once
#include <lvgl.h>
#include "ui_density.h"

// First-run hardware selector (black screen + dropdown)
struct SelectScreenHandles {
  lv_obj_t* root;
  lv_obj_t* dd;
  lv_obj_t* btn;
  bool done;
  int selected_index;
};

SelectScreenHandles ui_select_create(lv_obj_t* parent, const UiDensity& d);
void ui_select_poll(SelectScreenHandles& h);
