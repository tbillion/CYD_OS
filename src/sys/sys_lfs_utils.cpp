#include "sys_lfs_utils.h"

#include <Arduino.h>
#include <LittleFS.h>

#if __has_include(<esp_littlefs.h>)
  #include <esp_littlefs.h>
  #define HAS_ESP_LFS 1
#else
  #define HAS_ESP_LFS 0
#endif

#if __has_include(<lfs.h>)
  #include <lfs.h>
  #define HAS_LFS_RAW 1
#else
  #define HAS_LFS_RAW 0
#endif

namespace {
  constexpr const char* kDefaultLabel = "littlefs"; // Arduino-ESP32 default label
  constexpr const char* kAltLabel = "spiffs"; // Many partition CSVs still use this label
}

namespace SysLFS {

bool fsInfo(size_t& total, size_t& used) {
#if HAS_ESP_LFS
  if (!LittleFS.begin(false)) {
    Serial.println("[LFS] begin() failed");
    return false;
  }
  if (esp_littlefs_info(kDefaultLabel, &total, &used) == ESP_OK) {
    return true;
  }
  if (strcmp(kAltLabel, kDefaultLabel) && esp_littlefs_info(kAltLabel, &total, &used) == ESP_OK) {
    return true;
  }
  Serial.println("[LFS] esp_littlefs_info failed for both littlefs/spiffs");
  return false;
#else
  (void)total; (void)used;
  Serial.println("[LFS] fsInfo not supported on this platform");
  return false;
#endif
}

bool fsGC() {
#if HAS_LFS_RAW
  Serial.println("[LFS] fsGC unsupported: raw lfs_t access not exposed by Arduino-ESP32");
  return false;
#else
  Serial.println("[LFS] fsGC not supported on this platform");
  return false;
#endif
}

bool fsTraverse(TraverseCb cb, void* user) {
  if (!cb) return false;
#if HAS_LFS_RAW
  Serial.println("[LFS] fsTraverse unsupported: raw lfs_t access not exposed by Arduino-ESP32");
  return false;
#else
  Serial.println("[LFS] fsTraverse not supported on this platform");
  return false;
#endif
}

} // namespace SysLFS
