#pragma once

#include <stddef.h>
#include <stdint.h>

namespace SysLFS {
  // Return total/used bytes via esp_littlefs_info when available.
  bool fsInfo(size_t& total, size_t& used);

  // Best-effort garbage-collection trigger. Returns false if not supported by the platform.
  bool fsGC();

  // Traverse all used blocks; callback receives block index. Returns false if unsupported.
  using TraverseCb = bool (*)(uint32_t block, void* user);
  bool fsTraverse(TraverseCb cb, void* user);
}
