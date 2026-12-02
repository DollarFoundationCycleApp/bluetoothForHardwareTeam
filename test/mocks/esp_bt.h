#ifndef MOCK_ESP_BT_H
#define MOCK_ESP_BT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ESP_BT_MODE_IDLE = 0x00,
    ESP_BT_MODE_BLE = 0x01,
    ESP_BT_MODE_CLASSIC_BT = 0x02,
    ESP_BT_MODE_BTDM = 0x03,
} esp_bt_mode_t;

typedef int esp_err_t;
#define ESP_OK 0

static inline esp_err_t esp_bt_controller_mem_release(esp_bt_mode_t mode) {
    (void)mode;
    return ESP_OK;
}

#ifdef __cplusplus
}
#endif

#endif