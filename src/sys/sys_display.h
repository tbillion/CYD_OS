#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "sys_config.h"

// Diagnostic modes for display detection
enum class SysDisplayDiagMode {
  AUTO,
  FORCE,
  DIAG_ONLY
};

// Public API for display diagnostics and final configuration
bool sys_display_init_from_profile(const SysConfig& profileCfg);
bool sys_display_probe_bus(const SysConfig& profileCfg);
bool sys_display_try_candidates(const SysConfig& profileCfg);
bool sys_display_run_diagnostics(const SysConfig& profileCfg, SysDisplayDiagMode mode);
bool sys_display_get_final_config(SysConfig& out_cfg);
bool sys_display_apply_final_config(const SysConfig& cfg);
void sys_display_lvgl_attach(lv_disp_drv_t* out_drv);
void sys_display_print_report();

// Utility to force rescan on next boot
void sys_display_clear_persisted();
