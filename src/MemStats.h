/**
 * Helper class to store and display device statistics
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
#define MEM_STATS(label) mem_stats_print(label)
#define MEM_STATS_STACK() mem_stats_print_stack()
#else
#define MEM_STATS(label) ((void)0)
#define MEM_STATS_STACK() ((void)0)
#endif