# Building (VS Code + PlatformIO)

## Quick Start (VS Code)
- Install the **PlatformIO IDE** extension from the VS Code Marketplace (Extensions panel → search "PlatformIO IDE" → Install). PlatformIO will add the left-hand alien-head icon and the bottom status bar item.
- Open the workspace folder: **File → Open Folder…** and pick the repo root.
- PlatformIO toolbar/commands: use the left-hand PlatformIO icon for shortcuts to **Build**, **Upload**, **Monitor**, and **Open PlatformIO Core CLI**. The bottom status bar shows the active environment.
- Select an environment: open the PlatformIO sidebar → **Project Tasks** → **env:** list → choose the desired env → pick **Build/Upload/Monitor**. You can also set the default in [targets.ini](targets.ini).

## PlatformIO Environment Model
- An **environment** is a named configuration block in [platformio.ini](platformio.ini) that sets board, partitions, and build flags. It decides which chip/flash layout you compile for; runtime hardware details still come from LittleFS INI profiles.
- Default environment: defined in [targets.ini](targets.ini) as `default_envs = cyd_esp32_4mb_balanced_ota`. Change it by editing that line.
- Environment list (from platformio.ini):
  - cyd_esp32_4mb_balanced_ota
  - cyd_esp32_4mb_huge_app_no_ota
  - cyd_esp32_4mb_min_ota_large_fs
  - cyd_esp32_8mb_pro_ota
  - cyd_esp32s3_8mb_pro_ota
  - cyd_esp32s3_8mb_max_app_ota
  - cyd_esp32s3_8mb_massive_fs_no_ota
  - cyd_esp32s3_16mb_enterprise_ota
  - cyd_esp32s3_16mb_factory_recovery
  - esp32_diag_lvgl
  - esp32_diag_tft
  - esp32_touch_xpt2046
  - kitchen_sink
  - minimal

## Environment Matrix (purpose + key flags)
| Env | Board / Flash | Partition | Purpose / Key Flags |
| --- | --- | --- | --- |
| cyd_esp32_4mb_balanced_ota | esp32dev / 4MB | 4mb_balanced_ota | Default; OTA + balanced FS; `TARGET_CHIP_ESP32`, `TARGET_FLASH_MB=4` |
| cyd_esp32_4mb_huge_app_no_ota | esp32dev / 4MB | 4mb_huge_app_no_ota | Max app size, no OTA; `TARGET_CHIP_ESP32`, `TARGET_FLASH_MB=4` |
| cyd_esp32_4mb_min_ota_large_fs | esp32dev / 4MB | 4mb_min_ota_large_fs | Bigger FS, OTA-safe; `TARGET_CHIP_ESP32`, `TARGET_FLASH_MB=4` |
| cyd_esp32_8mb_pro_ota | esp32dev / 8MB | 8mb_pro_ota | ESP32 (non-S3) with OTA; `TARGET_CHIP_ESP32`, `TARGET_FLASH_MB=8` |
| cyd_esp32s3_8mb_pro_ota | esp32-s3-devkitc-1 / 8MB | 8mb_pro_ota | S3 balanced OTA; `TARGET_CHIP_ESP32S3`, USB CDC |
| cyd_esp32s3_8mb_max_app_ota | esp32-s3-devkitc-1 / 8MB | 8mb_max_app_ota | Larger app + OTA; `TARGET_CHIP_ESP32S3`, USB CDC |
| cyd_esp32s3_8mb_massive_fs_no_ota | esp32-s3-devkitc-1 / 8MB | 8mb_massive_fs_no_ota | Big FS, no OTA; `TARGET_CHIP_ESP32S3`, USB CDC |
| cyd_esp32s3_16mb_enterprise_ota | esp32-s3-devkitc-1 / 16MB | 16mb_enterprise_ota | High-end, plenty of space; `TARGET_CHIP_ESP32S3`, USB CDC |
| cyd_esp32s3_16mb_factory_recovery | esp32-s3-devkitc-1 / 16MB | 16mb_factory_recovery | Factory + dual OTA + FS; `TARGET_CHIP_ESP32S3`, USB CDC |
| esp32_diag_lvgl | esp32dev / 4MB | 4mb_balanced_ota | LVGL-only diag; `DIAG_LVGL=1` |
| esp32_diag_tft | esp32dev / 4MB | 4mb_balanced_ota | Display panel diag; `DIAG_TFT=1` |
| esp32_touch_xpt2046 | esp32dev / 4MB | 4mb_balanced_ota | Touch HAL for XPT2046; `TOUCH_HAL=1`, `TOUCH_XPT2046=1` |
| kitchen_sink | esp32-s3-devkitc-1 / 16MB | 16mb_enterprise_ota | Everything on + diags; enables touch, battery, SD, LVGL+TFT diag, SD debug |
| minimal | esp32dev / 4MB | 4mb_huge_app_no_ota | Fast/headless-ish; touch/battery/SD/status/WiFi/clock off |

## Kitchen Sink vs Minimal
- Kitchen sink: use **env:kitchen_sink**. Includes all HALs (display, touch, battery, SD), diagnostics (`DIAG_LVGL`, `DIAG_TFT`, `DEBUG_SD`, `DEBUG_SD_DIAG`), 16MB S3 target with USB CDC. Max compile time and size; best for full hardware validation.
- Minimal: use **env:minimal**. Disables touch, battery, SD, status bar, WiFi status, clock. Keeps LVGL core (required) and uses 4MB ESP32 with huge-app partition for quick builds and lower RAM/flash use.

## Build Flags (real sources)
- Defaults live in [include/config_features.h](include/config_features.h). Key switches: `FEATURE_LVGL`, `FEATURE_TOUCH`, `FEATURE_STATUS_BAR`, `FEATURE_WIFI_STATUS`, `FEATURE_I2C_MONITOR`, `FEATURE_BATTERY_MONITOR`, `HAL_BATTERY`, `HAL_SD_ENABLED`, per-driver battery flags, `HAL_DISPLAY_ENABLED`, `HAL_TOUCH_ENABLED`, `DEBUG_SD`, `DEBUG_SD_DIAG`, `DIAG_LVGL`, `DIAG_TFT`, `FEATURE_CLOCK`.
- Per-env flags come from [platformio.ini](platformio.ini) blocks; all envs inherit the base `env.build_flags` (LVGL include path, sdkconfig override, `CORE_DEBUG_LEVEL=0`, etc.).
- Override at CLI with `pio run -e <env> --project-option="build_flags+=<flag>"` (appends without touching existing flags). Multiple `--project-option` entries can be used.
- Extra configs: `targets.ini` only sets `default_envs`; no extra build flags there.

### Flag recipes (copy/paste)
- Enable LVGL diag only: `pio run -e cyd_esp32_4mb_balanced_ota --project-option="build_flags+=-D DIAG_LVGL=1"`
- Enable display hardware diag only: `pio run -e cyd_esp32_4mb_balanced_ota --project-option="build_flags+=-D DIAG_TFT=1"`
- Enable SD HAL + SD diag (SdFat only): `pio run -e cyd_esp32_4mb_balanced_ota --project-option="build_flags+=-D HAL_SD_ENABLED=1 -D DEBUG_SD=1 -D DEBUG_SD_DIAG=1"`
- Enable touch HAL for ESP32_32E_35: `pio run -e esp32_touch_xpt2046` (or add `--project-option="build_flags+=-D TOUCH_HAL=1 -D TOUCH_XPT2046=1"` to another env)
- Disable UI pipeline headless (keep LVGL core on): `pio run -e minimal --project-option="build_flags+=-D FEATURE_STATUS_BAR=0 -D FEATURE_BOOT_PROGRESS=0 -D FEATURE_FIRST_RUN_SELECT=0"`
- Enable verbose logging: append `--project-option="build_flags+=-D CORE_DEBUG_LEVEL=5 -D DEBUG_SD=1"`

## Build, Upload, Monitor
- CLI (from repo root):
  - Build: `pio run -e <env>`
  - Upload: `pio run -e <env> -t upload`
  - Monitor: `pio device monitor -p <PORT> -b 115200`
- VS Code UI:
  - **PlatformIO: Build** (status bar or PlatformIO sidebar → Project Tasks → env → Build)
  - **PlatformIO: Upload** (same menu; set port if needed)
  - **PlatformIO: Monitor** (Project Tasks → env → Monitor)
- Set COM port: in VS Code, PlatformIO sidebar → Project Tasks → env → Upload → configure `upload_port`; or add `upload_port = COM9` under the env in [platformio.ini](platformio.ini). Monitor uses the same port unless overridden.

## Build Multiple Envs
- Build all defined envs (long):
  - `pio run -e cyd_esp32_4mb_balanced_ota -e cyd_esp32_4mb_huge_app_no_ota -e cyd_esp32_4mb_min_ota_large_fs -e cyd_esp32_8mb_pro_ota -e cyd_esp32s3_8mb_pro_ota -e cyd_esp32s3_8mb_max_app_ota -e cyd_esp32s3_8mb_massive_fs_no_ota -e cyd_esp32s3_16mb_enterprise_ota -e cyd_esp32s3_16mb_factory_recovery -e esp32_diag_lvgl -e esp32_diag_tft -e esp32_touch_xpt2046 -e kitchen_sink -e minimal`
- CI-like quick sweep: `pio run -e cyd_esp32_4mb_balanced_ota -e cyd_esp32s3_8mb_pro_ota -e kitchen_sink -e minimal`
- To script in VS Code tasks, add a shell task that calls `pio run` with the env list above.

## “I don’t know what env I’m on”
- VS Code status bar (bottom) shows the active PlatformIO env. You can switch via PlatformIO sidebar → Project Tasks → env list.
- Runtime prints: the boot log includes chip/flash selection; you can also add `Serial.printf("ENV: %s\n", PIOENV);` in setup if needed.
- Remember: compile env selects chip/flash/features; runtime INI profile (LittleFS `/data/profiles/*.ini`) selects display/touch/bus pins and drivers at boot.

## Troubleshooting
- Wrong env selected: check the status bar and [targets.ini](targets.ini) `default_envs`; rebuild with the intended env.
- Flags not taking effect: ensure you used `build_flags+=` (append) not overwrite; verify there are no duplicate definitions across env and CLI.
- Library conflicts: use SdFat only; avoid including Arduino `SD.h` in your code.
- Out of flash/RAM: switch to a larger partition env (e.g., `cyd_esp32s3_16mb_enterprise_ota`) or disable features (`minimal` or custom flags).
- Monitor baud mismatch: default is 115200 (`monitor_speed` in [platformio.ini](platformio.ini)); match it in the monitor command.
- Stale cache: `pio run -t clean` to wipe build artifacts before rebuilding.
- Duplicate defines: if a macro is set in both `config_features.h` and `build_flags`, the CLI/env `build_flags` wins; keep a single source of truth per feature.
