#include "MemStats.h"
#if ENABLE_MEM_STATS
#include <stdio.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void serial_print(const char *str);

extern "C" void mem_stats_print(const char *label) {
    char buf[200];
    snprintf(buf, sizeof(buf), "[MEM] %s | heap free=%u  min=%u  maxblk=%u | psram free=%u min=%u maxblk=%u", label,
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
        (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
    serial_print(buf);
}

extern "C" void mem_stats_print_stack(void) {
    char buf[96];
    snprintf(buf, sizeof(buf), "[MEM] stack %s: %u bytes never used", pcTaskGetName(NULL),
        (unsigned)uxTaskGetStackHighWaterMark(NULL));
    serial_print(buf);
}
#endif