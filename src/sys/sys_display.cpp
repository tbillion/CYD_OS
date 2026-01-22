#include "sys_display.h"

#include <LittleFS.h>
#include <esp_timer.h>
#include <WiFi.h>
#include <stdarg.h>

#if __has_include(<esp_heap_caps.h>)
  #include <esp_heap_caps.h>
#endif

#include "../hal/hal_display_lgfx.h"
#include "../hal/hal_manager.h"
#include "../../include/config_model.h"
#include "../diagnostics/diag_lvgl.h"

namespace {
struct AttemptLog {
  String line;
};

static SysConfig s_profileCfg{};
static SysConfig s_finalCfg{};
static bool s_hasFinal = false;
static AttemptLog s_reportLines[32];
static size_t s_reportCount = 0;
static DisplayLGFX* s_display = nullptr;
static lv_disp_draw_buf_t s_drawBuf;
static lv_color_t* s_buf1 = nullptr;
static lv_color_t* s_buf2 = nullptr;
static uint32_t s_bufPixels = 0;
static bool s_flushWarned = false;
static uint32_t s_flushLogCount = 0;
static bool s_flushLoggedPx = false;
static lv_disp_drv_t s_lv_drv; // persistent LVGL driver
static const char* kPersistPath = "/display_detect.json";

static bool is_variant_32e35(const SysConfig& c) {
  return c.display_driver == DisplayDriver::ST7796 && c.width == 480 && c.height == 320 && c.pin_spi_sclk == 14 && c.pin_spi_mosi == 13 && c.pin_spi_miso == 12 && c.pin_tft_cs == 15 && c.pin_tft_dc == 2;
}

static const char* driverName(DisplayDriver d) {
  switch (d) {
    case DisplayDriver::ILI9341: return "ILI9341";
    case DisplayDriver::ST7789: return "ST7789";
    case DisplayDriver::ST7796: return "ST7796";
    case DisplayDriver::NV3047: return "NV3047";
    case DisplayDriver::RGB_PANEL: return "RGB_PANEL";
    default: return "UNKNOWN";
  }
}

static uint32_t now_ms() {
  return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

static void log_line(const char* tag, const char* fmt, ...) {
  char msg[256];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);
  Serial.printf("[%06lu][%s] %s\n", (unsigned long)now_ms(), tag, msg);
  if (s_reportCount < (sizeof(s_reportLines)/sizeof(s_reportLines[0]))) {
    s_reportLines[s_reportCount++].line = String("[") + String(now_ms()) + "][" + tag + "] " + msg;
  }
}

static String chipFamily() {
  return String(ESP.getChipModel());
}

static bool save_persisted(const SysConfig& cfg) {
  File f = LittleFS.open(kPersistPath, "w");
  if (!f) return false;
  f.printf("{\n");
  f.printf("  \"family\": \"%s\",\n", chipFamily().c_str());
  f.printf("  \"driver\": \"%s\",\n", driverName(cfg.display_driver));
  f.printf("  \"width\": %d,\n", cfg.width);
  f.printf("  \"height\": %d,\n", cfg.height);
  f.printf("  \"rotation\": %d,\n", cfg.rotation);
  f.printf("  \"bgr\": %d,\n", cfg.bgr ? 1 : 0);
  f.printf("  \"spi_host\": %d,\n", cfg.spi_host);
  f.printf("  \"spi_freq\": %ld,\n", (long)cfg.spi_freq_write_hz);
  f.printf("  \"dma\": %d\n", cfg.lvgl_double_buffer ? 1 : 0);
  f.printf("}\n");
  f.close();
  log_line("SAVE", "persisted detect -> %s", kPersistPath);
  return true;
}

static bool load_persisted(SysConfig& out) {
  File f = LittleFS.open(kPersistPath, "r");
  if (!f) return false;
  String content = f.readString();
  f.close();
  auto findInt = [&](const char* key, long def) {
    int idx = content.indexOf(key);
    if (idx < 0) return def;
    idx = content.indexOf(':', idx);
    if (idx < 0) return def;
    return (long)content.substring(idx + 1).toInt();
  };
  auto findStr = [&](const char* key, const char* def) -> String {
    int idx = content.indexOf(key);
    if (idx < 0) return String(def);
    idx = content.indexOf('"', idx);
    if (idx < 0) return String(def);
    int end = content.indexOf('"', idx + 1);
    if (end < 0) return String(def);
    return content.substring(idx + 1, end);
  };

  String fam = findStr("family", "");
  if (fam.length() == 0 || fam != chipFamily()) {
    log_line("SELECT", "persisted mismatch family=%s", fam.c_str());
    return false;
  }
  String drv = findStr("driver", "");
  if (drv == "ILI9341") out.display_driver = DisplayDriver::ILI9341;
  else if (drv == "ST7789") out.display_driver = DisplayDriver::ST7789;
  else if (drv == "ST7796") out.display_driver = DisplayDriver::ST7796;
  else if (drv == "RGB_PANEL") out.display_driver = DisplayDriver::RGB_PANEL;
  else return false;

  out.width = findInt("width", out.width);
  out.height = findInt("height", out.height);
  out.rotation = findInt("rotation", out.rotation);
  out.bgr = findInt("bgr", out.bgr) != 0;
  out.spi_host = findInt("spi_host", out.spi_host);
  out.spi_freq_write_hz = findInt("spi_freq", out.spi_freq_write_hz);
  out.lvgl_double_buffer = findInt("dma", out.lvgl_double_buffer ? 1 : 0) != 0;
  log_line("SELECT", "loaded persisted driver=%s %dx%d rot=%d bgr=%d", driverName(out.display_driver), out.width, out.height, out.rotation, out.bgr);
  return true;
}

static void note_report(const char* tag, const SysConfig& cfg, const char* result) {
  log_line(tag, "drv=%s res=%dx%d rot=%d bgr=%d spi_host=%d spi=%ld -> %s",
           driverName(cfg.display_driver), cfg.width, cfg.height, cfg.rotation, cfg.bgr ? 1 : 0,
           cfg.spi_host, (long)cfg.spi_freq_write_hz, result);
}

static bool panel_diag_32e35(const SysConfig& cfg) {
  if (!is_variant_32e35(cfg)) return true;
  log_line("DIAG", "Panel-only test ST7796 480x320: expect full white, 1px border, 6x80px vertical bars, black lines at x=0 and x=479");
  DisplayLGFX d;
  if (!d.begin(cfg)) {
    log_line("FAIL", "diag begin failed");
    return false;
  }
  auto& dev = d.device();
  dev.startWrite();
  dev.fillScreen(0xFFFF); // white fill
  // 1px border
  dev.drawFastHLine(0, 0, cfg.width, 0x0000);
  dev.drawFastHLine(0, cfg.height - 1, cfg.width, 0x0000);
  dev.drawFastVLine(0, 0, cfg.height, 0x0000);
  dev.drawFastVLine(cfg.width - 1, 0, cfg.height, 0x0000);
  // Black lines on both edges
  dev.drawFastVLine(0, 0, cfg.height, 0x0000);
  dev.drawFastVLine(cfg.width - 1, 0, cfg.height, 0x0000);
  // 6 vertical bars, each 80px wide across 480px
  const int barW = 80;
  const uint16_t colors[6] = { 0xF800, 0x07E0, 0x001F, 0xFFE0, 0xF81F, 0x07FF };
  for (int i = 0; i < 6; i++) {
    dev.fillRect(i * barW, 0, barW, cfg.height, colors[i]);
  }
  // Overdraw border again to remain visible
  dev.drawFastHLine(0, 0, cfg.width, 0x0000);
  dev.drawFastHLine(0, cfg.height - 1, cfg.width, 0x0000);
  dev.drawFastVLine(0, 0, cfg.height, 0x0000);
  dev.drawFastVLine(cfg.width - 1, 0, cfg.height, 0x0000);
  dev.endWrite();
  delay(50);
  log_line("DIAG", "Expect black lines on both left and right edges.");
  log_line("DIAG", "Test screen done; pausing 2s for visual inspection");
  delay(2000);
  return true;
}

static bool draw_test(DisplayLGFX& d, const SysConfig& cfg) {
  auto& dev = d.device();
  dev.startWrite();
  dev.fillScreen(0x0000);
  dev.fillRect(0, 0, cfg.width, 1, 0xFFFF);
  dev.fillRect(0, cfg.height - 1, cfg.width, 1, 0xFFFF);
  dev.fillRect(0, 0, 1, cfg.height, 0xFFFF);
  dev.fillRect(cfg.width - 1, 0, 1, cfg.height, 0xFFFF);
  dev.fillRect(0, 0, 20, 20, 0xF800);
  dev.fillRect(cfg.width - 20, 0, 20, 20, 0x001F);
  dev.fillRect(0, cfg.height - 20, 20, 20, 0x07E0);
  dev.fillRect(cfg.width - 20, cfg.height - 20, 20, 20, 0xFFE0);
  dev.drawFastHLine(cfg.width / 2 - 50, cfg.height / 2, 100, 0xFFFF);
  dev.drawFastVLine(cfg.width / 2, cfg.height / 2 - 50, 100, 0xFFFF);
  dev.endWrite();
  delay(10);
  log_line("DIAG", "Test screen done; pausing 2s for visual inspection");
  delay(2000);
  return true;
}

static bool panel_diag_32e35(DisplayLGFX& d, const SysConfig& cfg) {
  auto& dev = d.device();
  log_line("DRAWTEST", "Expect full-screen black then white; then border, corners TL red/TR blue/BL green/BR yellow, crosshair center, vertical RGB bars");

  dev.startWrite();
  dev.fillScreen(0x0000);
  dev.endWrite();
  delay(20);

  dev.startWrite();
  dev.fillScreen(0xFFFF);
  dev.endWrite();
  delay(20);

  dev.startWrite();
  dev.drawRect(0, 0, cfg.width, cfg.height, 0xFFFF);
  dev.fillRect(0, 0, 30, 30, 0xF800);
  dev.fillRect(cfg.width - 30, 0, 30, 30, 0x001F);
  dev.fillRect(0, cfg.height - 30, 30, 30, 0x07E0);
  dev.fillRect(cfg.width - 30, cfg.height - 30, 30, 30, 0xFFE0);
  dev.drawFastHLine(cfg.width / 2 - 60, cfg.height / 2, 120, 0xFFFF);
  dev.drawFastVLine(cfg.width / 2, cfg.height / 2 - 60, 120, 0xFFFF);
  dev.setTextSize(1);
  dev.setTextColor(0xFFFF, 0x0000);
  dev.drawString("TL", 4, 4);
  dev.drawString("TR", cfg.width - 26, 4);
  dev.drawString("BL", 4, cfg.height - 14);
  dev.drawString("BR", cfg.width - 26, cfg.height - 14);

  // Vertical color bars
  const int bar = cfg.width / 6;
  dev.fillRect(0 * bar, 40, bar, cfg.height - 80, 0xF800); // Red
  dev.fillRect(1 * bar, 40, bar, cfg.height - 80, 0x07E0); // Green
  dev.fillRect(2 * bar, 40, bar, cfg.height - 80, 0x001F); // Blue
  dev.fillRect(3 * bar, 40, bar, cfg.height - 80, 0xFFE0); // Yellow
  dev.fillRect(4 * bar, 40, bar, cfg.height - 80, 0xF81F); // Magenta
  dev.fillRect(5 * bar, 40, cfg.width - 5 * bar, cfg.height - 80, 0x07FF); // Cyan

  dev.endWrite();
  delay(30);
  return true;
}

static bool try_candidate(const SysConfig& base, DisplayDriver drv, uint8_t rot, bool bgrFlag, SysConfig& chosen) {
  SysConfig cfg = base;
  cfg.display_driver = drv;
  cfg.rotation = rot % 4;
  cfg.bgr = bgrFlag;
  cfg.spi_freq_write_hz = (cfg.spi_freq_write_hz > 20000000) ? 20000000 : cfg.spi_freq_write_hz;

  log_line("TRY", "prof=%s drv=%s res=%dx%d rot=%d bgr=%d spi_host=%d spi=%ld dma=%d", cfg.board_name, driverName(cfg.display_driver), cfg.width, cfg.height, cfg.rotation, cfg.bgr ? 1 : 0, cfg.spi_host, (long)cfg.spi_freq_write_hz, cfg.lvgl_double_buffer ? 1 : 0);

  if (cfg.pin_touch_cs >= 0) {
    pinMode(cfg.pin_touch_cs, OUTPUT);
    digitalWrite(cfg.pin_touch_cs, HIGH);
    log_line("BUS", "touch_cs=%d forced HIGH", cfg.pin_touch_cs);
  }

  DisplayLGFX d;
  if (!d.begin(cfg)) {
    note_report("FAIL", cfg, "init");
    return false;
  }
  if (!draw_test(d, cfg)) {
    note_report("FAIL", cfg, "draw");
    return false;
  }

  chosen = cfg;
  note_report("TRY", cfg, "PASS");
  return true;
}

static bool run_tryer(const SysConfig& profile, SysConfig& out) {
  const uint8_t rots[] = { (uint8_t)(profile.rotation % 4), 0, 1 };
  const bool bgrs[] = { profile.bgr, !profile.bgr };

  struct Candidate { DisplayDriver drv; };
  Candidate cands[4];
  size_t ccount = 0;
  if (profile.width <= 320 || profile.height <= 320) {
    cands[ccount++] = { DisplayDriver::ILI9341 };
    cands[ccount++] = { DisplayDriver::ST7789 };
  } else if (profile.width <= 480 || profile.height <= 480) {
    cands[ccount++] = { DisplayDriver::ST7796 };
  } else {
    cands[ccount++] = { DisplayDriver::RGB_PANEL };
  }
  // Ensure profile driver first if set
  if (profile.display_driver != DisplayDriver::UNKNOWN) {
    cands[0].drv = profile.display_driver;
  }

  for (size_t i = 0; i < ccount; i++) {
    for (uint8_t r : rots) {
      for (bool b : bgrs) {
        if (try_candidate(profile, cands[i].drv, r, b, out)) {
          return true;
        }
      }
    }
  }
  return false;
}

static bool run_variant_specific_diag(const SysConfig& cfg) {
  if (is_variant_32e35(cfg)) {
    return panel_diag_32e35(cfg);
  }
  return true;
}

static void ensure_display_instance() {
  if (!s_display) s_display = new DisplayLGFX();
}

static void lvgl_flush_cb(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
  diag_lvgl_on_flush_begin();
  if (!s_display) {
    diag_lvgl_on_flush_bail();
    diag_lvgl_on_flush_ready();
    lv_disp_flush_ready(disp);
    return;
  }

  // Always clamp to the LVGL driver resolution (post-rotation logical size).
  const int32_t maxW = (int32_t)disp->hor_res;
  const int32_t maxH = (int32_t)disp->ver_res;

  int32_t x1 = area->x1;
  int32_t y1 = area->y1;
  int32_t x2 = area->x2;
  int32_t y2 = area->y2;

  const int32_t orig_w = x2 - x1 + 1;
  const int32_t orig_h = y2 - y1 + 1;

  if (x1 < 0) x1 = 0;
  if (y1 < 0) y1 = 0;
  if (x2 >= maxW) x2 = maxW - 1;
  if (y2 >= maxH) y2 = maxH - 1;

  int32_t w = x2 - x1 + 1;
  int32_t h = y2 - y1 + 1;

  const uint32_t px = (w > 0 && h > 0) ? (uint32_t)(w * h) : 0;
  if (!s_flushLoggedPx) {
    log_line("FLUSH", "px=%lu buf=%lu drv_res=%ldx%ld x1=%ld y1=%ld x2=%ld y2=%ld", (unsigned long)px, (unsigned long)s_bufPixels, (long)maxW, (long)maxH, (long)x1, (long)y1, (long)x2, (long)y2);
    s_flushLoggedPx = true;
  }

  if (w <= 0 || h <= 0 || !color_p || px == 0 || px > s_bufPixels) {
    if (!s_flushWarned) {
      log_line("FAIL", "flush guard w=%ld h=%ld px=%lu buf=%lu ptr=%p drv_res=%ldx%ld", (long)w, (long)h, (unsigned long)px, (unsigned long)s_bufPixels, (void*)color_p, (long)maxW, (long)maxH);
      s_flushWarned = true;
    }
    diag_lvgl_on_flush_bail();
    diag_lvgl_on_flush_ready();
    lv_disp_flush_ready(disp);
    return;
  }

  // Adjust pixel pointer if clamped on left/top to align with clipped area
  const int32_t dx = x1 - area->x1;
  const int32_t dy = y1 - area->y1;
  lv_color_t* clipped_ptr = color_p + (dy * orig_w) + dx;

  lv_area_t clipped = { (lv_coord_t)x1, (lv_coord_t)y1, (lv_coord_t)x2, (lv_coord_t)y2 };
  if (s_flushLogCount < 4) {
    log_line("FLUSH", "area x1=%ld y1=%ld x2=%ld y2=%ld w=%ld h=%ld px=%lu buf=%lu drv_res=%ldx%ld", (long)x1, (long)y1, (long)x2, (long)y2, (long)w, (long)h, (unsigned long)(w * h), (unsigned long)s_bufPixels, (long)maxW, (long)maxH);
    s_flushLogCount++;
  }
  s_display->flush(disp, &clipped, clipped_ptr);
}

} // namespace

bool sys_display_init_from_profile(const SysConfig& profileCfg) {
  s_profileCfg = profileCfg;
  return true;
}

bool sys_display_probe_bus(const SysConfig& profileCfg) {
  log_line("PROBE", "prof=%s spi_host=%d spi=%ld -> write-only bus assumed", profileCfg.board_name, profileCfg.spi_host, (long)profileCfg.spi_freq_write_hz);
  return false;
}

bool sys_display_try_candidates(const SysConfig& profileCfg) {
  SysConfig chosen;
  if (!run_tryer(profileCfg, chosen)) return false;
  s_finalCfg = chosen;
  s_hasFinal = true;
  return true;
}

bool sys_display_run_diagnostics(const SysConfig& profileCfg, SysDisplayDiagMode mode) {
  s_profileCfg = profileCfg;
  s_hasFinal = false;

  SysConfig persisted = profileCfg;
  if (mode != SysDisplayDiagMode::FORCE && load_persisted(persisted)) {
    s_finalCfg = persisted;
    s_hasFinal = true;
    log_line("SELECT", "using persisted config");
  }

  if (!s_hasFinal) {
    sys_display_probe_bus(profileCfg);
    if (!sys_display_try_candidates(profileCfg)) {
      log_line("FAIL", "no candidate matched");
      return false;
    }
  }

  if (mode == SysDisplayDiagMode::DIAG_ONLY) {
    log_line("SELECT", "diag-only mode, not applying");
    return true;
  }

  if (!sys_display_apply_final_config(s_finalCfg)) {
    log_line("FAIL", "apply_final failed");
    return false;
  }

  if (!run_variant_specific_diag(s_finalCfg)) {
    log_line("FAIL", "variant diag failed; staying headless");
    return false;
  }

  // Leave a simple post-diag marker so the panel is not a blank canvas if LVGL fails to start.
  if (s_display) {
    const uint16_t physW = s_display->width();
    const uint16_t physH = s_display->height();
    const uint16_t logW = s_finalCfg.width;
    const uint16_t logH = s_finalCfg.height;
    auto& dev = s_display->device();
    dev.startWrite();
    dev.fillScreen(0xFFFF);
    dev.setTextColor(0x0000, 0xFFFF);
    dev.setTextSize(2);
    dev.drawString("Hello world; diag done", 6, 6);
    char msg[64];
    snprintf(msg, sizeof(msg), "Panel %dx%d Logical %dx%d", physW, physH, logW, logH);
    dev.drawString(msg, 6, 28);
    dev.endWrite();
    log_line("DIAG", "Panel tagged after diagnostics: %s", msg);
  }

  save_persisted(s_finalCfg);
  return true;
}

bool sys_display_get_final_config(SysConfig& out_cfg) {
  if (!s_hasFinal) return false;
  out_cfg = s_finalCfg;
  return true;
}

bool sys_display_apply_final_config(const SysConfig& cfg) {
  ensure_display_instance();

  SysConfig adj = cfg; // mutable copy so we can reconcile geometry
  const bool is32e35 = is_variant_32e35(adj);

  if (is32e35) {
    // Default MADCTL flips to correct mirroring on this portrait-native panel.
    if (!adj.madctl_xflip) adj.madctl_xflip = true;
    adj.madctl_yflip = false;
    // Force portrait target geometry for this panel regardless of profile.
    if (adj.width != 320 || adj.height != 480) {
      log_line("FORCE", "ESP32_32E_35 uses PORTRAIT 320x480; overriding config.");
    }
    adj.width = 320;
    adj.height = 480;
  }

  // Constrain bus/DMA to safer defaults for SPI panels.
  if (adj.display_driver == DisplayDriver::ST7796) {
    const long clamp_hz = is32e35 ? 10000000 : 20000000; // slower for 32E35 to test SI
    if (adj.spi_freq_write_hz == 0 || adj.spi_freq_write_hz > clamp_hz) {
      log_line("FIX", "Clamping SPI freq to %ldHz for ST7796 (was %ld)", clamp_hz, (long)adj.spi_freq_write_hz);
      adj.spi_freq_write_hz = clamp_hz;
    }
    if (adj.lvgl_double_buffer) {
      log_line("FIX", "Disabling LVGL DMA/double buffer for ST7796");
      adj.lvgl_double_buffer = false;
    }
  }

  if (adj.pin_touch_cs >= 0) {
    pinMode(adj.pin_touch_cs, OUTPUT);
    digitalWrite(adj.pin_touch_cs, HIGH);
    log_line("BUS", "touch_cs=%d forced HIGH", adj.pin_touch_cs);
  }
  if (adj.pin_tft_cs >= 0) {
    pinMode(adj.pin_tft_cs, OUTPUT);
    digitalWrite(adj.pin_tft_cs, HIGH);
  }

  if (!s_display->begin(adj)) {
    log_line("FAIL", "begin driver=%s", driverName(adj.display_driver));
    return false;
  }

  // For ESP32_32E_35 force portrait: try portrait-native rotations first to reach 320x480. If panel reports landscape, fall back to swapXY.
  if (is32e35) {
    const uint8_t rots[4] = { 0, 2, 1, 3 };
    bool matched = false;
    for (uint8_t r : rots) {
      s_display->setRotation(r);
      uint16_t pw = s_display->width();
      uint16_t ph = s_display->height();
      log_line("SELECT", "32E35 rot=%d -> panel=%dx%d", (int)r, (int)pw, (int)ph);
      if (pw == 320 && ph == 480) {
        adj.rotation = r;
        matched = true;
        break;
      }
    }
    if (!matched) {
      // Panel stays 480x320; fall back to swapXY with logical override to 320x480.
      log_line("WARN", "32E35 forcing portrait via swapXY; panel reports %dx%d", (int)s_display->width(), (int)s_display->height());
      s_display->setSwapXY(true);
      adj.rotation = 1; // keep portrait intent
      matched = true;
    } else {
      s_display->setSwapXY(false);
    }
  }

  if (adj.display_driver == DisplayDriver::ST7796) {
    log_line("SELECT", "Using ST7796 init: TFT_eSPI compatible = YES");
    log_line("SELECT", "MADCTL=%02X rot=%d bgr=%d spi=%ld", s_display->lastMadctl(), adj.rotation % 4, adj.bgr ? 1 : 0, (long)adj.spi_freq_write_hz);
  }
  const uint16_t panelW = s_display->width();
  const uint16_t panelH = s_display->height();
  log_line("SELECT", "Panel geometry after rotation: %dx%d", panelW, panelH);
  // Always trust the panel-reported geometry so LVGL and diagnostics use the same full-screen extents (prevents partial clears like the 2/3 white wipe).
  if ((int)panelW != adj.width || (int)panelH != adj.height) {
    log_line("WARN", "Adopting panel geometry %dx%d instead of cfg %dx%d (swapXY=%d)", panelW, panelH, adj.width, adj.height, s_display ? 1 : 0);
    adj.width = panelW;
    adj.height = panelH;
  }

  // Pre-LVGL diagnostic to verify mapping in the chosen orientation.
  {
    auto& dev = s_display->device();
    dev.startWrite();
    dev.fillScreen(0x0000);
    const int w = panelW;
    const int h = panelH;
    dev.fillRect(0, 0, 10, 10, 0xF800);                // TL red
    dev.fillRect(w - 10, 0, 10, 10, 0x07E0);            // TR green
    dev.fillRect(0, h - 10, 10, 10, 0x001F);            // BL blue
    dev.fillRect(w - 10, h - 10, 10, 10, 0xFFE0);       // BR yellow
    dev.drawRect(0, 0, w, h, 0xFFFF);                   // border
    // Orientation “L” plus axis labels to spot mirroring
    dev.fillRect(0, 0, 40, 6, 0xFFFF);                  // top bar of L
    dev.fillRect(0, 0, 6, 40, 0xFFFF);                  // side bar of L
    dev.setTextColor(0xFFFF, 0x0000);
    dev.setTextSize(1);
    dev.drawString("TL", 8, 12);
    dev.drawString("TR", w - 24, 12);
    dev.drawString("BL", 8, h - 20);
    dev.drawString("BR", w - 24, h - 20);
    dev.endWrite();
    log_line("DIAG", "Corner/border drawn using %dx%d (TL=(0,0) TR=(%d,0) BL=(0,%d) BR=(%d,%d))", w, h, w - 10, h - 10, w - 10, h - 10);
  }

  // Panel-only windowed band test (bypasses LVGL) to validate CASET/RASET addressing in portrait 320x480.
  if (is32e35) {
    auto& dev = s_display->device();
    const int w = panelW;
    const int h = panelH;
    auto push_band = [&](int y0, int y1, uint16_t color) {
      if (y1 <= y0) return;
      uint16_t* line = (uint16_t*)malloc(sizeof(uint16_t) * w);
      if (!line) return;
      for (int i = 0; i < w; i++) line[i] = color;
      for (int y = y0; y < y1; y++) {
        s_display->writeWindowInclusive(0, (uint16_t)y, (uint16_t)(w - 1), (uint16_t)y, line, w);
      }
      free(line);
      log_line("DIAG", "Band y=%d..%d color=%04X", y0, y1 - 1, color);
    };

    log_line("DIAG", "[portrait] Panel window test: solid white then RGB bands");
    push_band(0, h, 0xFFFF);
    push_band(0, h / 3, 0xF800);           // top red
    push_band(h / 3, (2 * h) / 3, 0x07E0); // mid green
    push_band((2 * h) / 3, h, 0x001F);     // bottom blue

    // Rotation sweep to visually verify orientation; draws text and markers for each rot with 15s pause.
    const char* rotLabel[4] = { "rot0", "rot1", "rot2", "rot3" };
    for (int r = 0; r < 4; r++) {
      s_display->setRotation(r);
      uint16_t rw = s_display->width();
      uint16_t rh = s_display->height();
      dev.startWrite();
      dev.fillScreen(0x0000);
      dev.drawRect(0, 0, rw, rh, 0xFFFF);
      dev.fillRect(0, 0, 20, 20, 0xF800);                // TL red
      dev.fillRect(rw - 20, 0, 20, 20, 0x07E0);           // TR green
      dev.fillRect(0, rh - 20, 20, 20, 0x001F);           // BL blue
      dev.fillRect(rw - 20, rh - 20, 20, 20, 0xFFE0);     // BR yellow
      dev.drawFastHLine(rw / 2 - 30, rh / 2, 60, 0xFFFF); // crosshair H
      dev.drawFastVLine(rw / 2, rh / 2 - 30, 60, 0xFFFF); // crosshair V
      dev.setTextColor(0xFFFF, 0x0000);
      dev.setTextSize(2);
      char msg[64];
      snprintf(msg, sizeof(msg), "ROT=%s %dx%d", rotLabel[r], (int)rw, (int)rh);
      dev.drawString(msg, 10, 10);
      dev.endWrite();
      log_line("DIAG", "Rotation sweep rot=%d -> %dx%d (15s pause)", r, (int)rw, (int)rh);
      delay(15000);
    }
    // Restore chosen rotation after sweep
    s_display->setRotation(adj.rotation % 4);
  }

  s_finalCfg = adj;
  s_hasFinal = true;
  log_line("SELECT", "applied driver=%s res=%dx%d rot=%d bgr=%d spi=%ld", driverName(adj.display_driver), adj.width, adj.height, adj.rotation, adj.bgr ? 1 : 0, (long)adj.spi_freq_write_hz);
  log_line("VERIFY", "LGFX logical=%dx%d cfg_res=%dx%d rot=%d madctl=%02X", panelW, panelH, adj.width, adj.height, adj.rotation % 4, s_display->lastMadctl());
  return true;
}

void sys_display_lvgl_attach(lv_disp_drv_t* out_drv) {
  if (!s_hasFinal) {
    log_line("FAIL", "lvgl attach without final cfg");
    return;
  }
  ensure_display_instance();

  bool psram = HalManager::instance().psramAvailable();
  if (s_finalCfg.psram_hint == 0) psram = false;
  else if (s_finalCfg.psram_hint == 1) psram = true;

  const uint32_t panelW = s_display->width();
  const uint32_t panelH = s_display->height();

  if (!s_buf1) {
    if (s_finalCfg.lvgl_buf_pixels > 0) {
      s_bufPixels = s_finalCfg.lvgl_buf_pixels;
    } else {
      uint32_t px_total = panelW * panelH;
      uint32_t pct = (s_finalCfg.lvgl_buf_pct > 0) ? s_finalCfg.lvgl_buf_pct : 10;
      s_bufPixels = (px_total * pct) / 100;
      if (s_bufPixels < 4096) s_bufPixels = 4096;
    }
    // On non-PSRAM boards keep the LVGL draw buffer small to avoid heap exhaustion.
    if (!psram && s_bufPixels > 4096) s_bufPixels = 4096;
    const size_t bytes = (size_t)s_bufPixels * sizeof(lv_color_t);

    auto alloc = [&](size_t n) -> lv_color_t* {
      if (psram) {
        #if __has_include(<esp_heap_caps.h>)
          void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
          if (p) return (lv_color_t*)p;
        #endif
      }
      #if __has_include(<esp_heap_caps.h>)
        return (lv_color_t*)heap_caps_malloc(n, MALLOC_CAP_8BIT);
      #else
        return (lv_color_t*)malloc(n);
      #endif
    };

    s_buf1 = alloc(bytes);
    s_buf2 = (psram && s_finalCfg.lvgl_double_buffer) ? alloc(bytes) : nullptr;
    if (!s_buf1) {
      s_bufPixels = 0;
      log_line("FAIL", "lvgl buffer alloc");
    } else {
      log_line("TRY", "lvgl buffer=%lu double=%d", (unsigned long)s_bufPixels, s_buf2 ? 1 : 0);
    }
  }

  if (s_buf1 && s_bufPixels) {
    lv_disp_draw_buf_init(&s_drawBuf, s_buf1, s_buf2, s_bufPixels);
  }

  lv_disp_drv_init(&s_lv_drv);
  s_lv_drv.hor_res = panelW;
  s_lv_drv.ver_res = panelH;
  s_lv_drv.rotated = 0; // panel owns rotation; LVGL stays at 0
  s_lv_drv.sw_rotate = 0;
  s_lv_drv.flush_cb = lvgl_flush_cb;
  if (s_buf1 && s_bufPixels) s_lv_drv.draw_buf = &s_drawBuf;
  lv_disp_t* disp = lv_disp_drv_register(&s_lv_drv);
  (void)disp;
  log_line("VERIFY", "LVGL drv_res=%lux%lu lgfx=%lux%lu rot=%d", (unsigned long)s_lv_drv.hor_res, (unsigned long)s_lv_drv.ver_res, (unsigned long)panelW, (unsigned long)panelH, (int)(s_finalCfg.rotation % 4));
  if (out_drv) *out_drv = s_lv_drv;
}

void sys_display_print_report() {
  log_line("REPORT", "---- display diagnostic report ----");
  for (size_t i = 0; i < s_reportCount; i++) {
    Serial.println(s_reportLines[i].line);
  }
}

void sys_display_clear_persisted() {
  LittleFS.remove(kPersistPath);
  log_line("SELECT", "cleared persisted detect");
}
