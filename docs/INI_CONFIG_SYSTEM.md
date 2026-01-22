# ESP32 CYD LVGL – INI-Based Hardware Configuration

Single firmware, many boards. Hardware is selected at runtime by INI profiles on LittleFS; no per-board builds. Recent additions:
- XPT2046 resistive touch driver + probe + LVGL indev
- Reworked boot UI (progress/ticks/steps) and top-bar stub on home
- Compile-time diagnostics: DIAG_LVGL (LVGL pipeline proof) and DIAG_TFT (panel-only LGFX test), both off by default

## Quick Start

### 1. Initial Setup

```bash
cd esp32_cyd_lvgl_template

# Build and upload firmware + filesystem (pick the env matching your flash size)
platformio run -e cyd_esp32_4mb_balanced_ota
platformio run -t uploadfs -e cyd_esp32_4mb_balanced_ota
```

The `uploadfs` task stores the INI profiles (`data/profiles/*.ini`) to the device's LittleFS.

### 2. First Boot

On first boot:
1. Device detects no profile selected
2. Opens a **Serial menu** (no display required) to choose a profile
3. Lists all available profiles (e.g., `2432S028R.ini`, `8048S050.ini`)
4. Saves the selection to `/selected_profile.txt`
5. Reboots with the chosen profile active

### 3. Subsequent Boots

Device loads `/selected_profile.txt`, applies the saved profile, and boots to the home screen. If the profile file is corrupted, it re-enters the serial menu.

## Boot Recovery & Safe Mode

If the device experiences 30+ consecutive boot failures (tracked in `/bootcnt.dat`):

1. Enters **SAFE MODE** on the next boot
2. Skips display/touch initialization
3. Presents the **Serial menu** for diagnostics and profile re-selection
4. Allows switching to a different profile without hardware changes

This ensures the device is always recoverable via serial even if the wrong profile is selected.

## INI Profile Format

Each profile is a simple text file in `/profiles/<variant_id>.ini` with sections and key=value pairs:

```ini
[meta]
variant_id = 2432S028R
label = ESP32-2432S028R (320x240 ILI9341 Resistive)
chip_family = esp32
flash_category = 4mb
notes = Classic 320x240 resistive touch, 2.8" display

[display]
bus = spi
driver = ili9341
width = 320
height = 240
rotation = 0
...

[touch]
type = resistive_xpt2046
spi_host = VSPI
pin_cs = 14
...

[i2c]
default_sda = 21
default_scl = 22
scan_on_boot = 0

[battery]
adc_pin = -1
adc_atten = 2
...

[ui]
density = normal
status_bar = 1

[safety]
headless_timeout_sec = 30
selector_timeout_sec = 30
max_boot_failures = 30
```

Supported sections: `meta`, `display`, `touch`, `i2c`, `battery`, `ui`, `safety`.

## Available Board Profiles

| ID | Resolution | Display | Touch | Flash | Chip |
|----|-----------|---------|-------|-------|------|
| `2432S028R.ini` | 320×240 | ILI9341 SPI | Resistive XPT2046 | 4MB | ESP32 |
| `2432S028C.ini` | 320×240 | ILI9341 SPI | Capacitive GT911 | 4MB | ESP32 |
| `2432S022C.ini` | 240×320 | ST7789 SPI | Capacitive GT911 | 4MB | ESP32 |
| `2432S032.ini` | 320×240 | ILI9341 SPI | Dual-Touch | 4MB | ESP32 |
| `3248S035.ini` | 480×320 | ST7796 SPI | Capacitive GT911 | 8MB | ESP32 |
| `4827S043.ini` | 480×272 | NV3047 SPI | Capacitive GT911 | 8MB | ESP32 |
| `8048S050.ini` | 800×480 | RGB Parallel | Capacitive GT911 | 8MB | ESP32-S3 |
| `8048S070.ini` | 800×480 | RGB Parallel | Capacitive GT911 | 8MB | ESP32-S3 |
| `ESP32S3_DEV.ini` | 320×240 | Template | None | 8MB | ESP32-S3 |

Example in use (logs): `ESP32_32E_35.ini` – ST7796 over HSPI with XPT2046 resistive touch and backlight on IO27.

## Adding a Custom Profile

1. Copy an existing profile as a template:
   ```bash
   cp data/profiles/2432S028R.ini data/profiles/MYBOARD.ini
   ```

2. Edit the INI file with your pin assignments and display settings

3. Rebuild and upload:
   ```bash
   platformio run -t uploadfs -e cyd_esp32_4mb_balanced_ota
   ```

4. On next boot, the serial menu will show `MYBOARD.ini` as an option

## Serial Menu Commands

When the serial menu appears (on first boot or in safe mode):

- **`l`** - List all profiles
- **`a`** - Auto-detect board (stub, suggests 2432S028R)
- **`s`** - Show current selected profile
- **`<filename>`** - Enter a profile filename (e.g., `2432S028C.ini`)
- **`q`** - Quit (use last selection)

Example session:
```
[Profile Select] Serial menu
Press 'l' to list profiles
Press 'a' to attempt auto-detect
Press 's' to show current profile
Press 'q' to quit (use last selection)
Or enter profile filename (e.g., 2432S028R.ini)
> l
[Profiles] Available profiles:
  0) 2432S028R.ini (456 bytes)
  1) 2432S028C.ini (478 bytes)
  2) 2432S022C.ini (461 bytes)
  ...
> 1
Profile saved: 2432S028C.ini
(device reboots)
```

## Boot Failure Recovery Workflow

### Scenario: Wrong Profile Selected

```
Device boots → Display shows garbled/no output → Serial menu still works
Press 'l' → Choose correct profile → Device reboots with new profile
```

### Scenario: 30 Boot Failures (Corrupted LittleFS, etc.)

```
Boot attempt #1 → Fails silently
Boot attempt #2 → Fails silently
...
Boot attempt #30 → Enters SAFE MODE
[BootRecovery] SAFE MODE ACTIVE
[Profile Select] Serial menu
> l
(can now diagnose and choose a recovery profile)
```

## Architecture

### New Files

- **`src/sys/profile_ini.h/.cpp`** - INI file parser (heap-allocated, ~12KB max)
- **`src/sys/boot_recovery.h/.cpp`** - Boot counter + safe mode manager
- **`src/sys/profile_select_serial.h/.cpp`** - Serial profile selection UI
- **`data/profiles/*.ini`** - Hardware variant definitions (9 profiles)

### Key Features

- ✅ **WDT-safe**: All loops call `lv_timer_handler()`, `yield()`, `delay(2)`
- ✅ **30-second timeouts**: Serial menu auto-exits; selector has fallback
- ✅ **Heap-allocated**: ProfileINI uses dynamic memory, not stack
- ✅ **Serial fallback**: Works even if display init fails
- ✅ **Recovery mode**: Automatic safe mode after repeated failures
- ✅ **No web**: All features offline, minimal RAM/flash usage
- ✅ **Feature flags**: Compile-time control via `include/config_features.h`
- ✅ **Diagnostics**: Opt-in DIAG_LVGL / DIAG_TFT to prove LVGL pipeline or raw panel behavior

## Diagnostics (compile-time opt-in)

Diagnostics are off by default. Enable per build so the correct board/partition stays intact:

### LVGL diagnostic (DIAG_LVGL=1)
- Verifies lv_tick_get advances, lv_timer_handler runs, flush_cb fires, lv_disp_flush_ready is called for each flush (with bail counting).
- Renders a black screen with "LVGL DIAG" label and a small box sweeping horizontally.
- Runs ~5s, prints 1s summaries and PASS/FAIL; ignores touch.

### TFT diagnostic (DIAG_TFT=1)
- LGFX-only: solid fills (R/G/B/W/K), 1px border, corner marks, 6 vertical bars, rotation screens (0–3), mirror test ("L" left, "R" right).
- Restores configured rotation/color order before exiting; prints PASS if it completes without fault.

### How to enable (choose one)
1) Ad-hoc flags (keeps your usual env/partition):
   - PowerShell example:
     ```
     $env:PLATFORMIO_BUILD_FLAGS='-D DIAG_LVGL=1'
     platformio run -e cyd_esp32_4mb_balanced_ota -t upload --upload-port COM9
     ```
   - Swap or add `-D DIAG_TFT=1` or both `-D DIAG_LVGL=1 -D DIAG_TFT=1`. Add `-D DIAG_HALT_AFTER=1` to stop after diag.

2) Optional env aliases in platformio.ini:
   - `esp32_diag_lvgl` (4MB balanced, LVGL diag on)
   - `esp32_diag_tft` (4MB balanced, TFT diag on)
   - Use your normal board env if you need a different partition.

### Hooks in boot
- TFT diag runs right after display init; LVGL diag runs after LVGL attach and before normal UI. If DIAG_HALT_AFTER=1, device waits after the diagnostic completes.

## Troubleshooting

### Device bootloops after uploading

1. **Open serial monitor** (115200 baud):
   ```bash
   platformio device monitor -p COM9
   ```

2. **Look for safe mode message**:
   ```
   [BootRecovery] SAFE MODE ACTIVE
   [Profile Select] Serial menu
   ```

3. **If no serial output**, wait 10 seconds then check again (boot can take time)

4. **If still nothing**, erase flash and re-upload:
   ```bash
   platformio run -t erase
   platformio run -t upload --upload-port COM9
   platformio run -t uploadfs
   ```

### Wrong display shows on boot

1. Open serial monitor (115200 baud)
2. When prompted, type the correct profile (e.g., `2432S028C.ini`)
3. Device will reboot with the new profile

### Profile not found

Ensure `profileio run -t uploadfs` was executed for the target environment.

## Feature Flags

Control what gets compiled via `include/config_features.h`:

```cpp
#define FEATURE_LVGL 1                    // Always required
#define FEATURE_TOUCH 1                   // Touch support
#define FEATURE_FIRST_RUN_SELECT 1        // LVGL selector (WDT-safe)
#define FEATURE_BOOT_PROGRESS 1           // Boot screen
#define FEATURE_STATUS_BAR 1              // Top status bar
#define FEATURE_WIFI_STATUS 1             // WiFi RSSI in status bar
#define FEATURE_I2C_MONITOR 1             // I2C device scanning
#define FEATURE_BATTERY_MONITOR 1         // Battery %
#define FEATURE_CLOCK 1                   // Time display
```

Set any to `0` to reduce code size.

Diagnostics flags (not in config_features.h): define `DIAG_LVGL`, `DIAG_TFT`, and optionally `DIAG_HALT_AFTER` at build time. They default to 0 via `diag_common.h`.

## Memory Usage

- ProfileINI: ~12KB heap (entries)
- Boot counter: 1 file, ~10 bytes
- Selected profile path: 1 file, ~32 bytes
- LittleFS overhead: minimal (~64KB)

Total filesystem overhead: <100KB

## Next Steps

1. **Test on your hardware**: Upload a profile that matches your board
2. **Add custom profiles**: Modify a template profile and upload
3. **Run diagnostics when needed**: Enable DIAG_LVGL and/or DIAG_TFT for quick bring-up
4. **Monitor safe mode**: Force repeated failures to test recovery
5. **Integrate HAL**: Keep HAL reading pins from ProfileINI; avoid hardcoded board configs

## Related Docs

- `include/config_features.h` - Compile-time feature control
- `platformio.ini` - Build configuration + environments
- `targets.ini` - Hardware target selector
- `src/main.cpp` - Boot sequence and INI integration
