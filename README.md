# ESP32 CYD LVGL Template (INI-driven, multi-board)

Single firmware targets many ESP32 / ESP32-S3 boards. Hardware is selected at runtime from INI profiles on LittleFS; no per-board builds. Recent state highlights:
- XPT2046 resistive touch driver with probe + LVGL input
- Reworked boot UI (step/status/progress dots) and top-bar stub on home
- Opt-in diagnostics: DIAG_LVGL (LVGL pipeline proof) and DIAG_TFT (panel-only LGFX test)

## Quick start
```bash
# Build + upload firmware (pick the env matching your board/flash)
platformio run -e cyd_esp32_4mb_balanced_ota -t upload --upload-port COM9
# Upload profiles (LittleFS)
platformio run -t uploadfs -e cyd_esp32_4mb_balanced_ota --upload-port COM9
```
On first boot, select a profile via serial menu; selection persists.

## Runtime flow
1) LVGL init → CPU/FS init → boot recovery counter
2) Load selected INI (or serial menu if missing); apply preset + profile to SysConfig
3) Display diagnostics/probe → attach LVGL driver
4) Touch init (if enabled), WiFi/I2C/Battery/Clock as flagged
5) Mark boot success → home screen
Safe mode after repeated boot failures shows the serial menu (no display/touch).

## Diagnostics (compile-time, off by default)
- DIAG_LVGL=1: black screen + "LVGL DIAG" label, moving square, logs tick/handler/flush/ready counters, PASS/FAIL after ~5s
- DIAG_TFT=1: LGFX-only fills, border, corners, 6 bars, rotation/mirror test; restores configured rotation; PASS if completes
- DIAG_HALT_AFTER=1: stop after diagnostics
Enable per build without changing partitions:
```bash
$env:PLATFORMIO_BUILD_FLAGS='-D DIAG_LVGL=1'      # or DIAG_TFT, or both
platformio run -e cyd_esp32_4mb_balanced_ota -t upload --upload-port COM9
```
Optional aliases: `esp32_diag_lvgl`, `esp32_diag_tft` (4MB balanced) include the flags.

## Project layout
- src/main.cpp: boot flow, profile load, diagnostics hooks, boot UI, home
- src/sys/: LVGL port, display detect/attach, boot recovery, profile INI, serial selector, battery/clock/i2c/wifi status
- src/hal/: LovyanGFX display, touch (incl. XPT2046), HAL manager, variants
- src/ui/: boot UI, home/top bar stub, density helpers
- src/diagnostics/: diag_common, diag_lvgl, diag_tft (gated)
- data/profiles/: board profiles (LittleFS)
- include/: feature flags, lv_conf, config model
- docs/INI_CONFIG_SYSTEM.md: full INI/config system and diagnostics details

## Profiles
Profiles live in data/profiles/*.ini and define display/touch/i2c/battery/ui/safety. Selection is persisted to /selected_profile.txt. Always re-upload LittleFS after profile edits: `platformio run -t uploadfs -e <env>`.

## Feature flags (include/config_features.h)
Toggle subsystems to save space: LVGL, touch, boot progress UI, status bar, WiFi status, I2C monitor, battery monitor, clock, first-run selector.

## Recovery & safety
- Boot counter in /bootcnt.dat; after 30 fails, safe mode → serial menu only
- Serial menu always usable to reselect a profile even if display/touch fail

## Useful links
- Detailed INI/config system: docs/INI_CONFIG_SYSTEM.md
- Build targets/partitions: platformio.ini + targets.ini
