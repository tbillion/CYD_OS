#pragma once
// Override selected sdkconfig defaults cleanly: include SDK config, then
// undef/redefine to avoid redefinition warnings. This forces UART core dumps
// and disables flash dumping, so crashes emit over serial without needing a
// core dump partition.
#include <sdkconfig.h>

#ifdef CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH
#undef CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH
#endif
#define CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH 0

#ifdef CONFIG_ESP_COREDUMP_ENABLE_TO_UART
#undef CONFIG_ESP_COREDUMP_ENABLE_TO_UART
#endif
#define CONFIG_ESP_COREDUMP_ENABLE_TO_UART 1

#ifdef CONFIG_ESP_COREDUMP_DEST_UART
#undef CONFIG_ESP_COREDUMP_DEST_UART
#endif
#define CONFIG_ESP_COREDUMP_DEST_UART 1

#ifdef CONFIG_ESP_COREDUMP_ENABLE
#undef CONFIG_ESP_COREDUMP_ENABLE
#endif
#define CONFIG_ESP_COREDUMP_ENABLE 1
