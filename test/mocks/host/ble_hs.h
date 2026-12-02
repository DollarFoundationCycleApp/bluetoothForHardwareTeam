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

#define BLE_GAP_EVENT_CONNECT        0
#define BLE_GAP_EVENT_DISCONNECT     1
#define BLE_GAP_EVENT_SUBSCRIBE      3
#define BLE_GAP_EVENT_ENC_CHANGE     10
#define BLE_GAP_EVENT_PASSKEY_ACTION 13

#define BLE_GAP_CONN_MODE_UND        2
#define BLE_GAP_DISC_MODE_GEN        2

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

typedef struct {
    uint8_t val[6];
} ble_addr_t;

struct ble_gap_conn_desc {
    ble_addr_t peer_id_addr;
};

struct ble_gap_upd_params {
    uint16_t itvl_min;
    uint16_t itvl_max;
    uint16_t latency;
    uint16_t supervision_timeout;
};

struct ble_gap_adv_params {
    uint8_t conn_mode;
    uint8_t disc_mode;
};

struct ble_gap_event {
    int type;
    union {
        struct {
            int status;
            uint16_t conn_handle;
        } connect;
        struct {
            uint16_t attr_handle;
            uint8_t cur_notify;
        } subscribe;
        struct {
            int status;
        } enc_change;
        struct {
            uint16_t conn_handle;
            struct ble_sm_io params;
        } passkey;
    };
};

struct os_mbuf* ble_hs_mbuf_from_flat(const void* data, uint16_t len);
int ble_sm_inject_io(uint16_t conn_handle, struct ble_sm_io* pkey);
int ble_hs_mbuf_to_flat(const struct os_mbuf *om, void *dst, uint16_t max_len, uint16_t *out_len);
int ble_gap_conn_find(uint16_t conn_handle, struct ble_gap_conn_desc *out_desc);
int ble_gap_update_params(uint16_t conn_handle, const struct ble_gap_upd_params *params);
int ble_gap_adv_stop(void);
int ble_gap_adv_set_fields(const struct ble_hs_adv_fields *adv_fields);
int ble_gap_adv_rsp_set_fields(const struct ble_hs_adv_fields *rsp_fields);
int ble_gap_adv_start(uint8_t own_addr_type, const ble_addr_t *direct_addr,
                      int32_t duration_ms, const struct ble_gap_adv_params *adv_params,
                      int (*cb)(struct ble_gap_event *event, void *arg), void *cb_arg);

#ifdef __cplusplus
}
#endif

#endif