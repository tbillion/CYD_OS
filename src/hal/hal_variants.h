#pragma once
#include <cstddef>
#include "hal_types.h"

// Preset table (hard-coded defaults).
// These are written into config.json on first-run selection.

const BoardPreset* hal_getPresetTable(size_t* outCount);
const BoardPreset* hal_findPresetById(BoardId id);
const BoardPreset* hal_findPresetByName(const char* name);
