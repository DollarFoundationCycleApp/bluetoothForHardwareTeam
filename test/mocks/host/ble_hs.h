#ifndef MOCK_BLE_HS_H
#define MOCK_BLE_HS_H

#include <stdint.h>
#include "nimble/ble.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BLE_HS_IO_NO_INPUT_OUTPUT 3
#define BLE_HS_ADV_F_DISC_GEN     0x02
#define BLE_HS_ADV_F_BREDR_UNSUP  0x04
#define BLE_OWN_ADDR_PUBLIC       0
#define BLE_HS_FOREVER            (-1)

#define BLE_SM_IOACT_NUMCMP       1
#define BLE_SM_IOACT_DISP         2

typedef void (*ble_hs_reset_fn)(int reason);
typedef void (*ble_hs_sync_fn)(void);

struct ble_hs_cfg_struct {
    ble_hs_reset_fn reset_cb;
    ble_hs_sync_fn sync_cb;
    uint8_t sm_bonding;
    uint8_t sm_io_cap;
    uint8_t sm_mitm;
    uint8_t sm_sc;
};

extern struct ble_hs_cfg_struct ble_hs_cfg;

struct ble_hs_adv_fields {
    uint8_t flags;
    const uint8_t* name;
    uint8_t name_len;
    uint8_t name_is_complete;
    ble_uuid128_t* uuids128;
    uint8_t num_uuids128;
    uint8_t uuids128_is_complete;
};

struct ble_sm_io {
    uint8_t action;
    uint8_t numcmp_accept;
    uint32_t passkey;
};

struct os_mbuf* ble_hs_mbuf_from_flat(const void* data, uint16_t len);
int ble_sm_inject_io(uint16_t conn_handle, struct ble_sm_io* pkey);

#ifdef __cplusplus
}
#endif

#endif