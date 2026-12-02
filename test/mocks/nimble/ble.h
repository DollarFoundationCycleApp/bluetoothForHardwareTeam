#ifndef MOCK_NIMBLE_BLE_H
#define MOCK_NIMBLE_BLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t type;
} ble_uuid_t;

typedef struct {
    ble_uuid_t u;
    uint16_t value;
} ble_uuid16_t;

typedef struct {
    ble_uuid_t u;
    uint8_t value[16];
} ble_uuid128_t;

#define BLE_UUID16_INIT(val) \
    { .u = { .type = 16 }, .value = (val) }

#define BLE_UUID128_INIT(b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11, b12, b13, b14, b15) \
    { .u = { .type = 128 }, .value = { (b0), (b1), (b2), (b3), (b4), (b5), (b6), (b7), (b8), (b9), (b10), (b11), (b12), (b13), (b14), (b15) } }

struct os_mbuf {
    uint16_t om_len;
    uint8_t om_data[512];
    struct os_mbuf* om_next;
};

#define OS_MBUF_PKTLEN(om) ((om) ? (om)->om_len : 0)
#define BLE_ATT_ERR_INVALID_HANDLE         0x01
#define BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN 0x0d
#define BLE_ATT_ERR_UNLIKELY               0x0e
#define BLE_ATT_ERR_INSUFFICIENT_RES       0x11

int os_msys_num_free(void);
int os_mbuf_append(struct os_mbuf* om, const void* data, uint16_t len);
void os_mbuf_free_chain(struct os_mbuf* om);

#ifdef __cplusplus
}
#endif

#endif