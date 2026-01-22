#pragma once

#include "profile_ini.h"
#include <Arduino.h>

// Serial-based profile selection and diagnostics
// Used when display init fails or in safe mode

class ProfileSelectSerial {
public:
  // List all profile files in /profiles directory
  static void listProfiles();

  // Interactive serial menu to select a profile
  // Returns true if profile was selected and saved, false on cancel
  static bool selectProfile();

  // Attempt to auto-detect board and suggest profile
  static const char* autoDetectProfile();

  // Save selected profile path to /selected_profile.txt
  static bool saveSelectedProfile(const char* filename);

  // Load selected profile path from /selected_profile.txt
  static bool loadSelectedProfile(char* outPath, size_t maxLen);

  // Show current profile info
  static void showCurrentProfile();

  // Print detected chip family
  static void printChipFamily();

private:
  static constexpr const char* PROFILE_DIR = "/profiles";
  static constexpr const char* SELECTED_FILE = "/selected_profile.txt";
  static int loadProfileNames(String* names, size_t maxNames);
};
