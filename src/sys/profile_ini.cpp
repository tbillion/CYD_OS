#include "profile_ini.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <cstring>
#include <cstdlib>

ProfileINI::ProfileINI() : _entries(nullptr), _count(0), _capacity(0) {}

ProfileINI::~ProfileINI() {
  if (_entries) {
    delete[] _entries;
    _entries = nullptr;
  }
  _count = 0;
  _capacity = 0;
}

bool ProfileINI::loadFromFile(const char* path) {
  File f = LittleFS.open(path, "r");
  if (!f) {
    Serial.printf("[INI] Failed to open %s\n", path);
    return false;
  }

  size_t size = f.size();
  if (size > 8192) {
    Serial.printf("[INI] File too large: %u bytes\n", size);
    f.close();
    return false;
  }

  char* buf = new char[size + 1];
  if (!buf) {
    f.close();
    return false;
  }

  size_t read = f.readBytes(buf, size);
  f.close();

  if (read != size) {
    delete[] buf;
    return false;
  }

  buf[size] = '\0';
  bool result = parseBuffer(buf, size);
  delete[] buf;
  return result;
}

bool ProfileINI::parseBuffer(const char* data, size_t len) {
  _count = 0;
  
  // Clean up old entries
  if (_entries) {
    delete[] _entries;
    _entries = nullptr;
    _capacity = 0;
  }

  if (!data || !len) return false;

  // Allocate space for entries (on heap, not stack)
  _entries = new Entry[MAX_KEYS];
  if (!_entries) return false;
  _capacity = MAX_KEYS;

  char currentSection[32] = "global";
  const char* end = data + len;
  const char* pos = data;

  while (pos < end && _count < _capacity) {
    // Skip whitespace
    while (pos < end && (*pos == ' ' || *pos == '\t')) pos++;

    if (pos >= end) break;

    // Comment or blank line
    if (*pos == ';' || *pos == '#' || *pos == '\n' || *pos == '\r') {
      while (pos < end && *pos != '\n') pos++;
      if (pos < end && *pos == '\n') pos++;
      continue;
    }

    // Section header [name]
    if (*pos == '[') {
      pos++;
      char* sect = currentSection;
      while (pos < end && *pos != ']' && sect < currentSection + 31) {
        *sect++ = *pos++;
      }
      *sect = '\0';
      if (pos < end && *pos == ']') pos++;
      // Skip to next line
      while (pos < end && *pos != '\n') pos++;
      if (pos < end && *pos == '\n') pos++;
      continue;
    }

    // Key=value line
    char key[ProfileINI::MAX_KEY_LEN] = {0};
    char value[ProfileINI::MAX_VAL_LEN] = {0};
    char* k = key;
    
    // Read key until '=' or whitespace
    while (pos < end && *pos != '=' && *pos != '\n' && k < key + ProfileINI::MAX_KEY_LEN - 1) {
      *k++ = *pos++;
    }
    *k = '\0';
    trimWhitespace(key);

    // Skip '='
    while (pos < end && (*pos == ' ' || *pos == '\t')) pos++;
    if (pos < end && *pos == '=') pos++;
    while (pos < end && (*pos == ' ' || *pos == '\t')) pos++;

    // Read value until EOL
    char* v = value;
    while (pos < end && *pos != '\n' && *pos != '\r' && v < value + ProfileINI::MAX_VAL_LEN - 1) {
      *v++ = *pos++;
    }
    *v = '\0';
    trimWhitespace(value);

    if (key[0]) {
      addEntry(currentSection, key, value);
    }

    // Skip to next line
    while (pos < end && (*pos == '\n' || *pos == '\r')) pos++;
  }

  return _count > 0;
}

bool ProfileINI::addEntry(const char* section, const char* key, const char* value) {
  if (!_entries || _count >= _capacity) return false;
  Entry& e = _entries[_count];
  strncpy(e.section, section, sizeof(e.section) - 1);
  e.section[sizeof(e.section) - 1] = '\0';
  strncpy(e.key, key, sizeof(e.key) - 1);
  e.key[sizeof(e.key) - 1] = '\0';
  strncpy(e.value, value, sizeof(e.value) - 1);
  e.value[sizeof(e.value) - 1] = '\0';
  _count++;
  return true;
}

void ProfileINI::trimWhitespace(char* str) {
  if (!str) return;
  // Trim leading
  char* start = str;
  while (*start && (*start == ' ' || *start == '\t')) start++;
  // Trim trailing
  char* end = str + strlen(str) - 1;
  while (end >= start && (*end == ' ' || *end == '\t' || *end == '\r')) end--;
  // Copy to start
  char* dst = str;
  while (start <= end) {
    *dst++ = *start++;
  }
  *dst = '\0';
}

const char* ProfileINI::get(const char* section, const char* key, const char* defaultVal) const {
  if (!_entries) return defaultVal;
  for (size_t i = 0; i < _count; i++) {
    if (strcmp(_entries[i].section, section) == 0 && strcmp(_entries[i].key, key) == 0) {
      return _entries[i].value;
    }
  }
  return defaultVal;
}

int ProfileINI::getInt(const char* section, const char* key, int defaultVal) const {
  const char* val = get(section, key, nullptr);
  if (!val) return defaultVal;
  return atoi(val);
}

float ProfileINI::getFloat(const char* section, const char* key, float defaultVal) const {
  const char* val = get(section, key, nullptr);
  if (!val) return defaultVal;
  return atof(val);
}

const ProfileINI::Entry* ProfileINI::entryAt(size_t i) const {
  if (!_entries || i >= _count) return nullptr;
  return &_entries[i];
}

void ProfileINI::print() const {
  Serial.println("[ProfileINI] Loaded entries:");
  if (!_entries) {
    Serial.println("  (no entries loaded)");
    return;
  }
  for (size_t i = 0; i < _count; i++) {
    Serial.printf("  [%s] %s = %s\n", _entries[i].section, _entries[i].key, _entries[i].value);
  }
}
