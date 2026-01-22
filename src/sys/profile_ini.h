#pragma once

#include <stdint.h>
#include <stddef.h>

// Simple INI parser for hardware profiles
// Parses key=value pairs and sections [section_name]
// Stores results in a heap-allocated key-value map

class ProfileINI {
public:
  // Max entries per file to avoid runaway allocation
  static constexpr size_t MAX_KEYS = 64;
  static constexpr size_t MAX_KEY_LEN = 32;
  static constexpr size_t MAX_VAL_LEN = 128;

  struct Entry {
    char section[32];
    char key[MAX_KEY_LEN];
    char value[MAX_VAL_LEN];
  };

  ProfileINI();
  ~ProfileINI();

  // Parse from file path (must be on LittleFS)
  bool loadFromFile(const char* path);

  // Parse from string buffer (for testing)
  bool parseBuffer(const char* data, size_t len);

  // Get value by section and key
  const char* get(const char* section, const char* key, const char* defaultVal = "") const;
  int getInt(const char* section, const char* key, int defaultVal = 0) const;
  float getFloat(const char* section, const char* key, float defaultVal = 0.0f) const;

  // Iterate entries
  size_t entryCount() const { return _count; }
  const Entry* entryAt(size_t i) const;

  // Debug: print all entries
  void print() const;

private:
  Entry* _entries = nullptr;  // Heap-allocated
  size_t _count = 0;
  size_t _capacity = 0;

  bool addEntry(const char* section, const char* key, const char* value);
  void trimWhitespace(char* str);
};

