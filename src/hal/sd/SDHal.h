#pragma once
#include <stdint.h>
#include <Arduino.h>
#include <SPI.h>
#include <vector>
#include "../../../include/config_features.h"

enum class SdMode : uint8_t { SPI = 0, MMC = 1 };

struct SdConfig {
  bool enable = false;
  SdMode mode = SdMode::SPI;
  String mount_path = "/sd";
  bool auto_mount = true;
#if defined(SPI3_HOST)
  int spi_host = SPI3_HOST;
#elif defined(FSPI_HOST)
  int spi_host = FSPI_HOST;
#elif defined(VSPI_HOST)
  int spi_host = VSPI_HOST;
#else
  int spi_host = 0;
#endif
  int pin_cs = -1;
  int pin_sclk = -1;
  int pin_mosi = -1;
  int pin_miso = -1;
  uint32_t freq_hz = 20000000;
  int pin_cd = -1;
  bool cd_active_low = true;
  bool mmc_1bit = true;
};

struct SdFileInfo {
  String name;
  bool isDir = false;
  uint64_t size = 0;
};

#if HAL_SD_ENABLED
class SDHal {
public:
  static SDHal& instance();

  SDHal() = default;

  bool initFromProfile(const SdConfig& cfg);
  bool begin();
  bool mount();
  bool unmount();
  bool isEnabled() const { return _cfg.enable; }
  bool isInserted() const;
  bool isMounted() const { return _mounted; }
  const char* lastError() const { return _last_error; }

  bool getSpace(uint64_t& total, uint64_t& used, uint64_t& freeBytes);

  bool listDir(const char* path, std::vector<SdFileInfo>& out, int maxItems);
  bool remove(const char* path);
  bool rename(const char* from, const char* to);
  bool mkdir(const char* path);
  bool rmdir(const char* path);
  bool exists(const char* path);
  bool readFile(const char* path, String& out, size_t maxBytes);
  bool writeFile(const char* path, const uint8_t* data, size_t len, bool append);

  const SdConfig& config() const { return _cfg; }

private:
  bool beginSpi();
  bool beginMmc();
  void setError(const char* msg);

  SdConfig _cfg;
  bool _mounted = false;
  bool _begun = false;
  mutable char _last_error[96] = {0};
};
#else
class SDHal {
public:
  static SDHal& instance() { static SDHal inst; return inst; }
  bool initFromProfile(const SdConfig&) { return false; }
  bool begin() { return false; }
  bool mount() { return false; }
  bool unmount() { return false; }
  bool isEnabled() const { return false; }
  bool isInserted() const { return false; }
  bool isMounted() const { return false; }
  const char* lastError() const { return "SD disabled"; }
  bool getSpace(uint64_t&, uint64_t&, uint64_t&) { return false; }
  bool listDir(const char*, std::vector<SdFileInfo>&, int) { return false; }
  bool remove(const char*) { return false; }
  bool rename(const char*, const char*) { return false; }
  bool mkdir(const char*) { return false; }
  bool rmdir(const char*) { return false; }
  bool exists(const char*) { return false; }
  bool readFile(const char*, String&, size_t) { return false; }
  bool writeFile(const char*, const uint8_t*, size_t, bool) { return false; }
  const SdConfig& config() const { static SdConfig c; return c; }
private:
  SDHal() = default;
};
#endif
