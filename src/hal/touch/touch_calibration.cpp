#include "touch_calibration.h"

String touch_cal_path(const char* variant_id) {
  if (!variant_id || !variant_id[0]) return "/touch_cal_default.json";
  String path = "/touch_cal_";
  path += variant_id;
  path += ".json";
  return path;
}

bool touch_cal_load(const char* variant_id, TouchCalibration& cal) {
  const String path = touch_cal_path(variant_id);
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  JsonDocument doc;
  auto err = deserializeJson(doc, f);
  f.close();
  if (err) return false;
  cal.has = true;
  cal.x_min = doc["x_min"] | cal.x_min;
  cal.x_max = doc["x_max"] | cal.x_max;
  cal.y_min = doc["y_min"] | cal.y_min;
  cal.y_max = doc["y_max"] | cal.y_max;
  cal.z_min = doc["z_min"] | cal.z_min;
  cal.swap_xy = doc["swap_xy"] | cal.swap_xy;
  cal.invert_x = doc["invert_x"] | cal.invert_x;
  cal.invert_y = doc["invert_y"] | cal.invert_y;
  cal.rotation = doc["rotation"] | cal.rotation;
  return true;
}

bool touch_cal_save(const char* variant_id, const TouchCalibration& cal) {
  const String path = touch_cal_path(variant_id);
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  JsonDocument doc;
  doc["x_min"] = cal.x_min;
  doc["x_max"] = cal.x_max;
  doc["y_min"] = cal.y_min;
  doc["y_max"] = cal.y_max;
  doc["z_min"] = cal.z_min;
  doc["swap_xy"] = cal.swap_xy;
  doc["invert_x"] = cal.invert_x;
  doc["invert_y"] = cal.invert_y;
  doc["rotation"] = cal.rotation;
  const size_t written = serializeJson(doc, f);
  f.close();
  return written > 0;
}
