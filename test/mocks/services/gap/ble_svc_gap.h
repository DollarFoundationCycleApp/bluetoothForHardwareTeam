#ifndef MOCK_BLE_GATT_H
#define MOCK_BLE_GATT_H

#include <stdint.h>
#include "nimble/ble.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BLE_GATT_SVC_TYPE_PRIMARY      1

#define BLE_GATT_CHR_F_READ            0x0002
#define BLE_GATT_CHR_F_WRITE_NO_RSP    0x0004
#define BLE_GATT_CHR_F_WRITE           0x0008
#define BLE_GATT_CHR_F_NOTIFY          0x0010

#define BLE_ATT_F_READ                 0x01

#define BLE_ATT_ERR_INVALID_HANDLE     0x01
#define BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN 0x0d
#define BLE_ATT_ERR_UNLIKELY           0x0e
#define BLE_ATT_ERR_INSUFFICIENT_RES   0x11

#define BLE_GATT_ACCESS_OP_READ_CHR    0
#define BLE_GATT_ACCESS_OP_READ_DSC    2

struct ble_gatt_access_ctxt {
    uint8_t op;
    struct os_mbuf* om;
};

typedef int ble_gatt_access_fn(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt* ctxt, void* arg);

struct ble_gatt_dsc_def {
    const ble_uuid_t* uuid;
    uint8_t att_flags;
    ble_gatt_access_fn* access_cb;
    void* arg;
};

struct ble_gatt_chr_def {
    const ble_uuid_t* uuid;
    ble_gatt_access_fn* access_cb;
    void* arg;
    struct ble_gatt_dsc_def* descriptors;
    uint16_t flags;
    uint16_t min_key_size;
    uint16_t* val_handle;
};

struct ble_gatt_svc_def {
    uint8_t type;
    const ble_uuid_t* uuid;
    const struct ble_gatt_svc_def* includes;
    struct ble_gatt_chr_def* characteristics;
};

int ble_gatts_count_cfg(const struct ble_gatt_svc_def* svcs);
int ble_gatts_add_svcs(const struct ble_gatt_svc_def* svcs);
int ble_gatts_notify_custom(uint16_t conn_handle, uint16_t attr_handle, struct os_mbuf* om);

#ifdef __cplusplus
}
#endif

#endif