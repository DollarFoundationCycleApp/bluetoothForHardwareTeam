#ifndef MOCK_ESP_LOG_H
#define MOCK_ESP_LOG_H

#include <stdio.h>

#define ESP_LOG_VERBOSE 5

static inline void esp_log_level_set(const char *tag, int level) {
    (void)tag;
    (void)level;
}

#define ESP_LOGI(tag, format, ...) \
    do { printf("[I][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#define ESP_LOGW(tag, format, ...) \
    do { printf("[W][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#define ESP_LOGE(tag, format, ...) \
    do { printf("[E][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#endif