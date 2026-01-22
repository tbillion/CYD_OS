#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "touch_types.h"

struct TouchCalibration {
  bool has = false;
  int16_t x_min = -1;
  int16_t x_max = -1;
  int16_t y_min = -1;
  int16_t y_max = -1;
  int16_t z_min = 50;
  bool swap_xy = false;
  bool invert_x = false;
  bool invert_y = false;
  uint8_t rotation = 0;
};

String touch_cal_path(const char* variant_id);
bool touch_cal_load(const char* variant_id, TouchCalibration& cal);
bool touch_cal_save(const char* variant_id, const TouchCalibration& cal);
