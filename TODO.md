# TODO / Scope Tracker

## What this project does
- Single-firmware, multi-board runtime config via LittleFS INI profiles (no per-board builds).
- Display bring-up with LovyanGFX, rotation owner in LGFX, LVGL attached post-rotation.
- Touch: resistive XPT2046 driver + probe + LVGL indev; capacitive/resistive plumbing via profiles/HAL.
- Boot recovery with boot counter and SAFE MODE serial selector.
- Serial profile selector usable headless; persisted selection in /selected_profile.txt.
- Boot UI with progress/steps/ticks; home screen with top-bar stub (hamburger/clock/icons).
- Opt-in diagnostics: DIAG_TFT (panel-only LGFX), DIAG_LVGL (tick/handler/flush pipeline proof), DIAG_HALT_AFTER.

## What this project does not (yet)
- No networking UX beyond WiFi RSSI status stub; no OTA workflows wired.
- No full app/navigation shell beyond home stub; no app switching or pages.
- No persistent settings editor UI; profiles are external INI only.
- No touch calibration UI for XPT2046; relies on raw mapping.
- No RTC/time sync flow; clock data is stubbed in UI.
- No battery percentage UI beyond plumbing hook.

## Missing / open TODOs
- Home screen: implement real top bar (clock/time sync, WiFi/battery/I2C indicators) and main content/app launcher.
- Wire real clock source (NTP/RTC) into UI; replace stub toggles.
- Touch: add calibration/axis swap mapping for XPT2046; expose via INI or UI.
- Add LVGL status to diagnostics summary (optional) and integrate touch-off guard in diag runs.
- Expand profile set/docs for new boards if needed; ensure uploadfs reminder in workflows.
- Add OTA or USB mass storage update guidance (if desired).
- Add tests or CI lint/build matrix for key envs.
- Document per-env partition sizes and the recommended diag invocation pattern for each.
- Optional: add per-env `*_diag` overlays for all existing envs to avoid manual flags.
