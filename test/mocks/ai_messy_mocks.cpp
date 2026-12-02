#include <stdint.h>
#include <stdio.h>
#include <cstring>
#include <string.h>
#include <time.h>
#include <sys/time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "host/ble_hs.h"
#include "host/ble_gatt.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "nimble/ble.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_timer.h"

int mock_semphr_locked = 0;

struct ble_hs_cfg_struct ble_hs_cfg = {};

extern "C" {

char last_serial_msg[512] = {0};
int serial_call_count = 0;

void serial_print(const char *str) {
  serial_call_count++;
  if (str != nullptr) {
    snprintf(last_serial_msg, sizeof(last_serial_msg), "%s", str);
  } else {
    last_serial_msg[0] = '\0';
  }
}

// --- Queue stubs ---
typedef struct {
  uint8_t *buf;
  size_t length;
  size_t item_size;
  size_t head;
  size_t tail;
  size_t count;
} MockQueue;

QueueHandle_t xQueueCreate(size_t uxQueueLength, size_t uxItemSize) {
  MockQueue *q = new MockQueue();
  q->length = uxQueueLength;
  q->item_size = uxItemSize;
  q->head = 0;
  q->tail = 0;
  q->count = 0;
  q->buf = new uint8_t[uxQueueLength * uxItemSize];
  return (QueueHandle_t)q;
}

BaseType_t xQueueSend(QueueHandle_t xQueue, const void *pvItemToQueue, TickType_t xTicksToWait) {
  (void)xTicksToWait;
  MockQueue *q = (MockQueue *)xQueue;
  if (!q || !pvItemToQueue || q->count >= q->length) return pdFALSE;
  memcpy(q->buf + (q->tail * q->item_size), pvItemToQueue, q->item_size);
  q->tail = (q->tail + 1) % q->length;
  q->count++;
  return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t xQueue, void *pvBuffer, TickType_t xTicksToWait) {
  (void)xTicksToWait;
  MockQueue *q = (MockQueue *)xQueue;
  if (!q || !pvBuffer || q->count == 0) return pdFALSE;
  memcpy(pvBuffer, q->buf + (q->head * q->item_size), q->item_size);
  q->head = (q->head + 1) % q->length;
  q->count--;
  return pdTRUE;
}

//memStat stub
C++
void mem_stats_print(const char *tag) {
  (void)tag;
}

void mem_stats_print_stack(void) {
}

// --- Timer stub ---
int64_t esp_timer_get_time(void) {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000000LL + (int64_t)tv.tv_usec;
}

// --- NVS stubs ---
esp_err_t nvs_flash_init(void) { return 0; }
esp_err_t nvs_flash_erase(void) { return 0; }
esp_err_t nvs_open(const char *name, nvs_open_mode_t open_mode, nvs_handle_t *out_handle) {
  (void)name;
  (void)open_mode;
  if (out_handle) *out_handle = 1;
  return 0;
}
void nvs_close(nvs_handle_t handle) { (void)handle; }
esp_err_t nvs_get_i32(nvs_handle_t handle, const char *key, int32_t *out_value) {
  (void)handle;
  (void)key;
  if (out_value) *out_value = 0;
  return -1;
}
esp_err_t nvs_set_i32(nvs_handle_t handle, const char *key, int32_t value) {
  (void)handle;
  (void)key;
  (void)value;
  return 0;
}
esp_err_t nvs_get_str(nvs_handle_t handle, const char *key, char *out_value, size_t *length) {
  (void)handle;
  (void)key;
  (void)out_value;
  (void)length;
  return -1;
}
esp_err_t nvs_set_str(nvs_handle_t handle, const char *key, const char *value) {
  (void)handle;
  (void)key;
  (void)value;
  return 0;
}
esp_err_t nvs_commit(nvs_handle_t handle) {
  (void)handle;
  return 0;
}

// --- NimBLE mbuf / GAP / GATT / port stubs ---
static char mock_device_name[32] = "Bike_CAM";

int os_mbuf_append(struct os_mbuf *om, const void *data, uint16_t len) {
  if (!om || !data) return -1;
  if ((size_t)om->om_len + len > sizeof(om->om_data)) return -1;
  memcpy(om->om_data + om->om_len, data, len);
  om->om_len += len;
  return 0;
}

void os_mbuf_free_chain(struct os_mbuf *om) {
  delete om;
}

struct os_mbuf *ble_hs_mbuf_from_flat(const void *data, uint16_t len) {
  if (!data || len > sizeof(((struct os_mbuf *)0)->om_data)) return nullptr;
  struct os_mbuf *om = new os_mbuf();
  om->om_len = len;
  om->om_next = nullptr;
  memcpy(om->om_data, data, len);
  return om;
}

int ble_hs_mbuf_to_flat(const struct os_mbuf *om, void *dst, uint16_t max_len, uint16_t *out_len) {
  if (!om || !dst) return -1;
  uint16_t copy_len = (om->om_len < max_len) ? om->om_len : max_len;
  memcpy(dst, om->om_data, copy_len);
  if (out_len) *out_len = copy_len;
  return 0;
}

int ble_gap_conn_find(uint16_t conn_handle, struct ble_gap_conn_desc *out_desc) {
  (void)conn_handle;
  if (out_desc) memset(out_desc, 0, sizeof(*out_desc));
  return 0;
}

int ble_gap_update_params(uint16_t conn_handle, const struct ble_gap_upd_params *params) {
  (void)conn_handle;
  (void)params;
  return 0;
}

int ble_gap_adv_stop(void) { return 0; }

int ble_gap_adv_set_fields(const struct ble_hs_adv_fields *adv_fields) {
  (void)adv_fields;
  return 0;
}

int ble_gap_adv_rsp_set_fields(const struct ble_hs_adv_fields *rsp_fields) {
  (void)rsp_fields;
  return 0;
}

int ble_gap_adv_start(uint8_t own_addr_type, const ble_addr_t *direct_addr,
                      int32_t duration_ms, const struct ble_gap_adv_params *adv_params,
                      int (*cb)(struct ble_gap_event *event, void *arg), void *cb_arg) {
  (void)own_addr_type;
  (void)direct_addr;
  (void)duration_ms;
  (void)adv_params;
  (void)cb;
  (void)cb_arg;
  return 0;
}

int ble_sm_inject_io(uint16_t conn_handle, struct ble_sm_io *pkey) {
  (void)conn_handle;
  (void)pkey;
  return 0;
}

int ble_gatts_count_cfg(const struct ble_gatt_svc_def *svcs) {
  (void)svcs;
  return 0;
}

int ble_gatts_add_svcs(const struct ble_gatt_svc_def *svcs) {
  (void)svcs;
  return 0;
}

int ble_gatts_notify_custom(uint16_t conn_handle, uint16_t attr_handle, struct os_mbuf *om) {
  (void)conn_handle;
  (void)attr_handle;
  os_mbuf_free_chain(om);
  return 0;
}

void ble_svc_gap_init(void) {}

int ble_svc_gap_device_name_set(const char *name) {
  if (!name) return -1;
  snprintf(mock_device_name, sizeof(mock_device_name), "%s", name);
  return 0;
}

int ble_svc_gap_device_appearance_set(uint16_t appearance) {
  (void)appearance;
  return 0;
}

const char *ble_svc_gap_device_name(void) {
  return mock_device_name;
}

void ble_svc_gatt_init(void) {}

void nimble_port_init(void) {}
void nimble_port_run(void) {}
void nimble_port_freertos_init(void (*host_task)(void *)) { (void)host_task; }
void nimble_port_freertos_deinit(void) {}

int os_msys_num_free(void) { return 16; }

} // extern "C"