/**
 * @file MemStats.cpp
 * @author Austin Hale
 * @brief Memory usage snapshots for testing (heap, PSRAM, task stack headroom).
 *
 * Provides MEMSTAT_SNAPSHOT(label) and MEMSTAT_STACK(), which print free heap,
 * minimum free heap, largest free block, PSRAM figures, and the calling task's
 * unused stack to serial. Intended for T#169 baseline measurements.
 * @version 1.0
 * @date 12/01/26
 *
 * @copyright Copyright (c) 2026
 */
#pragma once
#include <stdint.h>

// Set to 0 to compile all memory statistics out.
#define ENABLE_MEM_STATS 1

#if ENABLE_MEM_STATS
#ifdef __cplusplus
extern "C" {
#endif
void mem_stats_print(const char *label);
void mem_stats_print_stack(void);
#ifdef __cplusplus
}
#endif
#define MEMSTAT_SNAPSHOT(label) mem_stats_print(label)
#define MEMSTAT_STACK() mem_stats_print_stack()
#else
#define MEMSTAT_SNAPSHOT(label) ((void)0)
#define MEMSTAT_STACK() ((void)0)
#endif