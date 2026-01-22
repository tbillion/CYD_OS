#include "profile_select_serial.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <cstring>

#if defined(ESP32)
  #include <esp_chip_info.h>
#endif

// Collect up to maxNames profile basenames into the provided array; returns count.
int ProfileSelectSerial::loadProfileNames(String* names, size_t maxNames) {
  if (maxNames == 0) return 0;

  File root = LittleFS.open(PROFILE_DIR, "r");
  if (!root || !root.isDirectory()) return 0;

  int idx = 0;
  File file = root.openNextFile();
  while (file && idx < (int)maxNames) {
    if (!file.isDirectory()) {
      const char* name = file.name();
      if (strstr(name, ".ini")) {
        const char* slash = strrchr(name, '/');
        names[idx++] = slash ? (slash + 1) : name;
      }
    }
    file = root.openNextFile();
  }

  root.close();
  return idx;
}

void ProfileSelectSerial::listProfiles() {
  Serial.println("[Profiles] Available profiles:");

  String names[20];
  int count = loadProfileNames(names, 20);
  for (int i = 0; i < count; i++) {
    // Re-open file to show size for the listing (size is only for reference)
    String fullPath = String(PROFILE_DIR) + "/" + names[i];
    size_t size = 0;
    File f = LittleFS.open(fullPath, "r");
    if (f) { size = f.size(); f.close(); }
    Serial.printf("  %d) %s (%u bytes)\n", i, names[i].c_str(), (unsigned)size);
  }

  if (count == 0) {
    Serial.println("  (no profiles found)");
  }
}

bool ProfileSelectSerial::selectProfile() {
  while (true) {
    Serial.println("\n[Profile Select] Serial menu");
    Serial.println("Press 'l' to list profiles");
    Serial.println("Press 'a' to attempt auto-detect");
    Serial.println("Press 's' to show current profile");
    Serial.println("Press 'q' to quit (use last selection)");
    Serial.println("Or enter profile filename (e.g., 2432S028R.ini) or number shown in the list");
    Serial.print("> ");

    String input = "";
    // Block until a line is entered; keep WDT fed while waiting.
    while (true) {
      if (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
          Serial.println();
          break;
        }
        Serial.write(c);
        input += c;
      }
      yield();
      delay(10);
    }
    // Consume any trailing CR/LF that may be left in the buffer (e.g. CRLF pairs)
    while (Serial.peek() == '\n' || Serial.peek() == '\r') { Serial.read(); }

    input.trim();

    if (input == "q") {
      Serial.println("Cancelled");
      return false;
    }

    if (input == "l") {
      listProfiles();
      continue; // Show menu again
    }

    if (input == "a") {
      const char* detected = autoDetectProfile();
      if (detected) {
        Serial.printf("Auto-detected: %s\n", detected);
        if (saveSelectedProfile(detected)) {
          Serial.println("Profile saved");
          return true;
        }
      } else {
        Serial.println("No confident auto-detection");
      }
      continue;
    }

    if (input == "s") {
      showCurrentProfile();
      continue;
    }

    if (input.length() > 0) {
      // If input is numeric, map it to the nth profile from the listing.
      bool numeric = true;
      for (size_t i = 0; i < input.length(); i++) {
        if (!isDigit(input[i])) { numeric = false; break; }
      }
      if (numeric) {
        String names[20];
        int count = loadProfileNames(names, 20);
        int sel = input.toInt();
        if (sel >= 0 && sel < count) {
          input = names[sel];
          Serial.printf("[Select] Using profile #%d -> %s\n", sel, input.c_str());
        } else {
          Serial.println("[Select] Invalid number; list again with 'l'");
          continue;
        }
      }

      String fullPath = PROFILE_DIR;
      fullPath += "/";
      fullPath += input;

      if (LittleFS.exists(fullPath)) {
        if (saveSelectedProfile(input.c_str())) {
          Serial.printf("Saved profile: %s\n", input.c_str());
          return true;
        }
        Serial.println("Failed to save profile");
      } else {
        Serial.println("File not found");
      }
      continue;
    }

    // Empty input: just re-show the menu without spamming errors
    continue;
  }
}

const char* ProfileSelectSerial::autoDetectProfile() {
  // Simple auto-detect: check for I2C devices on known addresses
  // This is a stub; real implementation would probe I2C
  Serial.println("[AutoDetect] Probing I2C...");
  // For now, suggest a default
  return "2432S028R.ini";
}

bool ProfileSelectSerial::saveSelectedProfile(const char* filename) {
  File f = LittleFS.open(SELECTED_FILE, "w");
  if (!f) {
    Serial.println("[Profile] Failed to open selected profile file for writing");
    return false;
  }

  f.print(filename);
  f.close();
  return true;
}

bool ProfileSelectSerial::loadSelectedProfile(char* outPath, size_t maxLen) {
  if (!LittleFS.exists(SELECTED_FILE)) {
    return false;
  }

  File f = LittleFS.open(SELECTED_FILE, "r");
  if (!f) {
    return false;
  }

  String line = f.readStringUntil('\n');
  f.close();

  line.trim();
  if (line.length() == 0) {
    return false;
  }

  strncpy(outPath, line.c_str(), maxLen - 1);
  outPath[maxLen - 1] = '\0';
  return true;
}

void ProfileSelectSerial::showCurrentProfile() {
  char path[128] = {0};
  if (loadSelectedProfile(path, sizeof(path))) {
    Serial.printf("[Profile] Currently selected: %s\n", path);

    // Try to load and parse it
    String fullPath = PROFILE_DIR;
    fullPath += "/";
    fullPath += path;

    ProfileINI ini;
    if (ini.loadFromFile(fullPath.c_str())) {
      const char* variant = ini.get("meta", "variant_id", "unknown");
      const char* label = ini.get("meta", "label", "unknown");
      const char* chip = ini.get("meta", "chip_family", "unknown");
      Serial.printf("  Variant: %s\n", variant);
      Serial.printf("  Label: %s\n", label);
      Serial.printf("  Chip: %s\n", chip);
    }
  } else {
    Serial.println("[Profile] No profile currently selected");
  }
}

void ProfileSelectSerial::printChipFamily() {
#if defined(ESP32)
  esp_chip_info_t info;
  esp_chip_info(&info);
  
  Serial.print("[Chip] Family: ");
  switch (info.model) {
    case CHIP_ESP32:
      Serial.println("ESP32");
      break;
    case CHIP_ESP32S3:
      Serial.println("ESP32-S3");
      break;
    case CHIP_ESP32C3:
      Serial.println("ESP32-C3");
      break;
    case CHIP_ESP32S2:
      Serial.println("ESP32-S2");
      break;
    default:
      Serial.printf("UNKNOWN (model=%d)\n", info.model);
  }

  Serial.printf("[Chip] Cores: %d, Revision: %d, Flash: %s\n",
    info.cores, info.revision, info.features & CHIP_FEATURE_EMB_FLASH ? "embedded" : "external");
#endif
}
