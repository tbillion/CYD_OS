#pragma once

#include <stdint.h>

// Boot recovery and safe mode manager
// Tracks boot failures and triggers safe mode after threshold

class BootRecovery {
public:
  static BootRecovery& instance();

  // Initialize recovery system; call early in setup()
  void init();

  // Increment boot counter on startup
  void markBootAttempt();

  // Clear counter when boot completes successfully
  void markBootSuccess();

  // Check if in safe mode
  bool isSafeMode() const { return _safeMode; }

  // Get current boot failure count
  uint32_t bootFailureCount() const { return _failureCount; }

  // Get max allowed failures before safe mode
  uint32_t maxFailureThreshold() const { return _maxFailures; }

  // Manually trigger safe mode
  void enterSafeMode();

private:
  BootRecovery();

  bool _safeMode = false;
  uint32_t _failureCount = 0;
  uint32_t _maxFailures = 5;

  static constexpr const char* BOOTCNT_FILE = "/bootcnt.dat";

  bool readBootCounter();
  bool writeBootCounter();
};
