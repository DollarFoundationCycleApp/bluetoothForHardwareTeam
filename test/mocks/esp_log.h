#ifndef MOCK_ESP_LOG_H
#define MOCK_ESP_LOG_H

#include <stdio.h>

#define ESP_LOGI(tag, format, ...) \
    do { printf("[I][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#define ESP_LOGW(tag, format, ...) \
    do { printf("[W][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#define ESP_LOGE(tag, format, ...) \
    do { printf("[E][%s] " format "\n", (tag), ##__VA_ARGS__); } while (0)

#endif