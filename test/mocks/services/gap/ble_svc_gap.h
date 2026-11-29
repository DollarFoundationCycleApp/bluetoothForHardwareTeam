#ifndef MOCK_BLE_SVC_GAP_H
#define MOCK_BLE_SVC_GAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ble_svc_gap_init(void);
int ble_svc_gap_device_name_set(const char *name);
int ble_svc_gap_device_appearance_set(uint16_t appearance);
const char *ble_svc_gap_device_name(void);

#ifdef __cplusplus
}
#endif

#endif