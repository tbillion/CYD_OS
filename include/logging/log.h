#pragma once
#include <Arduino.h>

#ifndef LOGI
  #define LOGI(tag, fmt, ...) Serial.printf("[%s][I] " fmt "\n", tag, ##__VA_ARGS__)
#endif
#ifndef LOGW
  #define LOGW(tag, fmt, ...) Serial.printf("[%s][W] " fmt "\n", tag, ##__VA_ARGS__)
#endif
#ifndef LOGE
  #define LOGE(tag, fmt, ...) Serial.printf("[%s][E] " fmt "\n", tag, ##__VA_ARGS__)
#endif
