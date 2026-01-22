#include "SDHal.h"

#if HAL_SD_ENABLED
#include <FS.h>
#include <SdFat.h>
#include <vector>
#include <string.h>
#include "../bus/BusRegistry.h"
#include "../../../include/logging/log.h"

static const char* LOG_TAG = "SD";

static SDHal g_instance;
SDHal& SDHal::instance() { return g_instance; }

bool SDHal::initFromProfile(const SdConfig& cfg) {
  _cfg = cfg;
  _begun = false;
  _mounted = false;
  _last_error[0] = '\0';
  LOGI(LOG_TAG, "cfg enable=%d mode=%d host=%d cs=%d sclk=%d mosi=%d miso=%d freq=%u cd=%d alo=%d auto=%d mp=%s",
       cfg.enable, (int)cfg.mode, cfg.spi_host, cfg.pin_cs, cfg.pin_sclk, cfg.pin_mosi, cfg.pin_miso,
       (unsigned)cfg.freq_hz, cfg.pin_cd, cfg.cd_active_low, cfg.auto_mount, cfg.mount_path.c_str());
  return _cfg.enable;
}

bool SDHal::isInserted() const {
  if (_cfg.pin_cd < 0) return _begun;
  pinMode(_cfg.pin_cd, INPUT_PULLUP);
  int v = digitalRead(_cfg.pin_cd);
  return _cfg.cd_active_low ? (v == LOW) : (v == HIGH);
}

void SDHal::setError(const char* msg) {
  strlcpy(_last_error, msg, sizeof(_last_error));
  LOGE(LOG_TAG, "%s", _last_error);
}

static SdSpiConfig makeSpiConfig(const SdConfig& cfg, SPIClass* bus) {
  uint32_t freq = cfg.freq_hz ? cfg.freq_hz : 20000000;
  return SdSpiConfig(cfg.pin_cs, SHARED_SPI, freq, bus);
}

static SdFat sdFat;

bool SDHal::beginSpi() {
  SpiRequest req;
  req.host = _cfg.spi_host;
  req.pin_sclk = _cfg.pin_sclk;
  req.pin_miso = _cfg.pin_miso;
  req.pin_mosi = _cfg.pin_mosi;
  req.pin_cs = _cfg.pin_cs;

  SPIClass* bus = BusRegistry::instance().getSpi(req);
  pinMode(_cfg.pin_cs, OUTPUT);
  digitalWrite(_cfg.pin_cs, HIGH);
  SdSpiConfig cfg = makeSpiConfig(_cfg, bus);
  if (!sdFat.begin(cfg)) {
    setError("sd begin fail spi");
    return false;
  }
  _begun = true;
  _mounted = true;
  if (_cfg.mount_path.length() > 1 && !sdFat.exists(_cfg.mount_path.c_str())) {
    sdFat.mkdir(_cfg.mount_path.c_str());
  }
  LOGI(LOG_TAG, "SPI host=%d cs=%d freq=%uHz", _cfg.spi_host, _cfg.pin_cs, (unsigned)_cfg.freq_hz);
  return true;
}

bool SDHal::beginMmc() {
#if defined(SDMMC_SDIO_SUPPORT) || defined(SD_SDIO_SUPPORT) || defined(SD_HAS_SDIO_CLASS)
  SdioConfig cfg(SD_SCK_HZ(4000000));
  if (_cfg.mmc_1bit) cfg.option(SD_SCK_NORMAL_MODE);
  if (!sdFat.begin(cfg)) {
    setError("sd begin fail mmc");
    return false;
  }
  _begun = true;
  _mounted = true;
  if (_cfg.mount_path.length() > 1 && !sdFat.exists(_cfg.mount_path.c_str())) {
    sdFat.mkdir(_cfg.mount_path.c_str());
  }
  LOGI(LOG_TAG, "MMC/SDIO mode");
  return true;
#else
  setError("MMC_NOT_SUPPORTED");
  return false;
#endif
}

bool SDHal::begin() {
  if (!_cfg.enable) {
    setError("disabled");
    return false;
  }
  if (_begun) return true;
  if (_cfg.mode == SdMode::SPI) {
    return beginSpi();
  }
  return beginMmc();
}

bool SDHal::mount() {
  if (!_cfg.enable) return false;
  if (_mounted) return true;
  if (!_begun) return begin();
  _mounted = true;
  LOGI(LOG_TAG, "mounted OK");
  return true;
}

bool SDHal::unmount() {
  if (!_begun) return true;
  sdFat.end();
  _mounted = false;
  _begun = false;
  LOGI(LOG_TAG, "unmounted OK");
  return true;
}

bool SDHal::getSpace(uint64_t& total, uint64_t& used, uint64_t& freeBytes) {
  total = used = freeBytes = 0;
  if (!_mounted) return false;
  auto* vol = sdFat.vol();
  if (!vol) { setError("no volume"); return false; }
  uint32_t clusters = vol->clusterCount();
  uint32_t secPerClus = vol->sectorsPerCluster();
  uint32_t freeClus = vol->freeClusterCount();
  uint64_t bytesPerCluster = (uint64_t)secPerClus * 512ULL;
  total = (uint64_t)clusters * bytesPerCluster;
  freeBytes = (uint64_t)freeClus * bytesPerCluster;
  used = (total >= freeBytes) ? (total - freeBytes) : 0;
  return true;
}

bool SDHal::listDir(const char* path, std::vector<SdFileInfo>& out, int maxItems) {
  if (!_mounted) return false;
  FsFile dir;
  if (!dir.open(path)) { setError("opendir"); return false; }
  int count = 0;
  while (true && (maxItems <= 0 || count < maxItems)) {
    FsFile entry;
    if (!entry.openNext(&dir)) break;
    char name[96];
    entry.getName(name, sizeof(name));
    SdFileInfo fi;
    fi.name = name;
    fi.isDir = entry.isDir();
    fi.size = entry.isDir() ? 0 : entry.fileSize();
    out.push_back(fi);
    entry.close();
    count++;
  }
  dir.close();
  return true;
}

bool SDHal::remove(const char* path) {
  if (!_mounted) return false;
  return sdFat.remove(path);
}

bool SDHal::rename(const char* from, const char* to) {
  if (!_mounted) return false;
  return sdFat.rename(from, to);
}

bool SDHal::mkdir(const char* path) {
  if (!_mounted) return false;
  return sdFat.mkdir(path);
}

bool SDHal::rmdir(const char* path) {
  if (!_mounted) return false;
  return sdFat.rmdir(path);
}

bool SDHal::exists(const char* path) {
  if (!_mounted) return false;
  return sdFat.exists(path);
}

bool SDHal::readFile(const char* path, String& out, size_t maxBytes) {
  if (!_mounted) return false;
  FsFile f;
  if (!f.open(path, O_RDONLY)) { setError("open rd"); return false; }
  out = "";
  size_t toRead = maxBytes ? maxBytes : f.fileSize();
  while (toRead > 0 && f.available()) {
    int c = f.read();
    if (c < 0) break;
    out += (char)c;
    if (out.length() >= toRead) break;
  }
  f.close();
  return true;
}

bool SDHal::writeFile(const char* path, const uint8_t* data, size_t len, bool append) {
  if (!_mounted) return false;
  uint8_t mode = append ? (O_WRITE | O_CREAT | O_APPEND) : (O_WRITE | O_CREAT | O_TRUNC);
  FsFile f;
  if (!f.open(path, mode)) { setError("open wr"); return false; }
  size_t written = f.write(data, len);
  f.close();
  return written == len;
}

#endif
