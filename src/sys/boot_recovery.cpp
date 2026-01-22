#include "boot_recovery.h"
#include <Arduino.h>
#include <LittleFS.h>

BootRecovery& BootRecovery::instance() {
  static BootRecovery inst;
  return inst;
}

BootRecovery::BootRecovery() {}

void BootRecovery::init() {
  // Read boot counter from file
  readBootCounter();

  // If counter >= threshold, enter safe mode
  if (_failureCount >= _maxFailures) {
    _safeMode = true;
    Serial.println("\n[BootRecovery] SAFE MODE ACTIVE: Too many boot failures detected");
    Serial.printf("[BootRecovery] Failure count: %lu (threshold: %lu)\n", _failureCount, _maxFailures);
  } else {
    Serial.printf("[BootRecovery] Boot attempt %lu/%lu\n", _failureCount + 1, _maxFailures);
  }
}

void BootRecovery::markBootAttempt() {
  _failureCount++;
  writeBootCounter();
  Serial.printf("[BootRecovery] Boot counter incremented to %lu\n", _failureCount);
}

void BootRecovery::markBootSuccess() {
  _failureCount = 0;
  writeBootCounter();
  Serial.println("[BootRecovery] Boot successful, counter reset");
}

void BootRecovery::enterSafeMode() {
  _safeMode = true;
  _failureCount = _maxFailures; // Force safe mode
  writeBootCounter();
  Serial.println("[BootRecovery] Manual safe mode entry");
}

bool BootRecovery::readBootCounter() {
  if (!LittleFS.exists(BOOTCNT_FILE)) {
    _failureCount = 0;
    return false;
  }

  File f = LittleFS.open(BOOTCNT_FILE, "r");
  if (!f) {
    _failureCount = 0;
    return false;
  }

  // Read as simple text number
  String line = f.readStringUntil('\n');
  f.close();

  _failureCount = atoi(line.c_str());
  return true;
}

bool BootRecovery::writeBootCounter() {
  File f = LittleFS.open(BOOTCNT_FILE, "w");
  if (!f) {
    Serial.println("[BootRecovery] Failed to write boot counter");
    return false;
  }

  f.printf("%lu\n", _failureCount);
  f.close();
  return true;
}
