#include <unity.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include "mocks/serial.h"

#include "BLEHandler.h"
#include "IncidentManager.h"
#include "Nanopb/pb_encode.h"
#include "IBDC_v0.3.2.pb.h"

#define TEST_Q_CAP 10

typedef struct {
  uint16_t len;
  uint8_t data[512];
} TestBleIncomingPacket;

typedef struct {
  TestBleIncomingPacket items[TEST_Q_CAP];
  size_t head;
  size_t tail;
  size_t count;
} FakeCmdQueue;

typedef struct {
  PendingImageRequest items[TEST_Q_CAP];
  size_t head;
  size_t tail;
  size_t count;
} FakeImgQueue;

extern QueueHandle_t bleCmdQueue;
extern uint8_t notificationsEnabled;
extern char recentDevices[MAX_SAVED_DEVICES][MAC_STR_LEN];
extern int savedDeviceCount;
extern int mock_semphr_locked;

static int g_fake_mutex = 0;

typedef struct {
  uint8_t *buf;
  size_t length;
  size_t item_size;
  size_t head;
  size_t tail;
  size_t count;
} MockQueue;

static void set_ble_state(uint8_t connected, uint8_t ready, uint8_t notify_on) {
  deviceConnected = connected;
  deviceReady = ready;
  notificationsEnabled = notify_on;
}

static void ble_setup(void) {
  g_fake_mutex = 0;
  last_serial_msg[0] = '\0';
  mock_semphr_locked = 0;

  savedDeviceCount = 0;
  memset(recentDevices, 0, sizeof(recentDevices));
  set_ble_state(FALSE, FALSE, FALSE);

  bleCmdQueue = xQueueCreate(TEST_Q_CAP, sizeof(TestBleIncomingPacket));
  bleImageReqQueue = xQueueCreate(TEST_Q_CAP, sizeof(PendingImageRequest));
  incidentMutex = (SemaphoreHandle_t)&g_fake_mutex;
}

static void ble_teardown(void) {
  set_ble_state(FALSE, FALSE, FALSE);
  if (bleCmdQueue) {
    MockQueue *q = (MockQueue *)bleCmdQueue;
    delete[] q->buf;
    delete q;
    bleCmdQueue = NULL;
  }
  if (bleImageReqQueue) {
    MockQueue *q = (MockQueue *)bleImageReqQueue;
    delete[] q->buf;
    delete q;
    bleImageReqQueue = NULL;
  }
}

static uint8_t push_app_cmd(const IDBC_AppToDevice* cmd) {
  TestBleIncomingPacket pkt;
  memset(&pkt, 0, sizeof(pkt));

  pb_ostream_t stream = pb_ostream_from_buffer(pkt.data, sizeof(pkt.data));
  if (!pb_encode(&stream, IDBC_AppToDevice_fields, cmd)) {
    return FALSE;
  }
  pkt.len = (uint16_t)stream.bytes_written;
  return (bleCmdQueue && xQueueSend(bleCmdQueue, &pkt, 0) == pdTRUE) ? TRUE : FALSE;
}

static void create_incident_fixture(const char* folder_path, uint32_t event_id,
                                    uint32_t img_count, const char* img_name,
                                    const char* csv_line) {
  char cmd[600];
  snprintf(cmd, sizeof(cmd), "mkdir -p \"%s\"", folder_path);
  TEST_ASSERT_EQUAL_INT(0, system(cmd));

  if (csv_line) {
    char path[600];
    snprintf(path, sizeof(path), "%s/data.csv", folder_path);
    FILE* f = fopen(path, "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs(csv_line, f);
    fclose(f);
  }

  if (img_name) {
    char path[600];
    snprintf(path, sizeof(path), "%s/%s", folder_path, img_name);
    FILE* f = fopen(path, "wb");
    TEST_ASSERT_NOT_NULL(f);
    fputs("fake_jpeg_bytes", f);
    fclose(f);
  }

  IncidentNode* node = (IncidentNode*)calloc(1, sizeof(IncidentNode));
  TEST_ASSERT_NOT_NULL(node);
  node->eventId = event_id;
  snprintf(node->folderPath, MAX_PATH_LEN, "%s", folder_path);
  node->imageCount = img_count;
  node->active = TRUE;
  node->next = pendingIncidentsHead;
  pendingIncidentsHead = node;
}

static void cleanup_incidents_and_dir(const char* root_dir) {
  IncidentNode* curr = pendingIncidentsHead;
  while (curr) {
    IncidentNode* next = curr->next;
    free(curr);
    curr = next;
  }
  pendingIncidentsHead = NULL;

  if (root_dir && root_dir[0] != '\0') {
    char cmd[600];
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", root_dir);
    (void)system(cmd);
  }
}

extern "C" {
  void test_ble_device_update_order(void);
  void test_ble_failed_or_not_ready_connection_states(void);
  void test_ble_proto_image_transfer_request(void);
  void test_ble_proto_event_info_request(void);
  void test_ble_proto_bad_packet(void);
  void test_ble_proto_event_transfer_ack(void);
}

void test_ble_device_update_order(void) {
  ble_setup();

  save_device_address("AA:BB:CC:DD:EE:01");
  save_device_address("AA:BB:CC:DD:EE:02");
  save_device_address("AA:BB:CC:DD:EE:03");
  TEST_ASSERT_EQUAL_INT(3, savedDeviceCount);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:03", recentDevices[0]);

  save_device_address("AA:BB:CC:DD:EE:01");
  TEST_ASSERT_EQUAL_INT(3, savedDeviceCount);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:01", recentDevices[0]);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:03", recentDevices[1]);

  save_device_address("AA:BB:CC:DD:EE:04");
  TEST_ASSERT_EQUAL_INT(3, savedDeviceCount);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:04", recentDevices[0]);

  ble_teardown();
}

void test_ble_failed_or_not_ready_connection_states(void) {
  ble_setup();

  set_ble_state(FALSE, TRUE, FALSE);
  notify_phone_of_event(10, 150, 250, 3, IDBC_ImageFormat_IMAGE_FORMAT_JPEG);
  TEST_ASSERT_EQUAL_UINT8(FALSE, deviceConnected);

  ble_teardown();
}

void test_ble_proto_image_transfer_request(void) {
  const char* root = "/tmp/ble_proto_img_req";
  const char* folder = "/tmp/ble_proto_img_req/incident101";

  ble_setup();
  cleanup_incidents_and_dir(root);
  create_incident_fixture(folder, 101, 2, "image-start-1000ms.jpg", "1000,10.0\n");
  set_ble_state(TRUE, TRUE, TRUE);

  IDBC_AppToDevice cmd = IDBC_AppToDevice_init_default;
  cmd.which_payload = IDBC_AppToDevice_image_transfer_request_tag;
  cmd.payload.image_transfer_request.event_id = 101;
  cmd.payload.image_transfer_request.start_from_image = 0;
  cmd.payload.image_transfer_request.start_from_chunk = 2;

  TEST_ASSERT_EQUAL_UINT8(TRUE, push_app_cmd(&cmd));
  //handle_pending_bluetooth_tasks();
  TEST_ASSERT_NOT_NULL(bleImageReqQueue);
  TEST_ASSERT_EQUAL_UINT32(1, (uint32_t)((MockQueue *)bleCmdQueue)->count);
  handle_pending_bluetooth_tasks();
  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleCmdQueue)->count);
  TEST_ASSERT_EQUAL_STRING(folder, find_target_path(101));
  PendingImageRequest req;
  memset(&req, 0, sizeof(req));
  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleImageReqQueue)->count);
  TEST_ASSERT_EQUAL_UINT8(TRUE, activeStream.active);
  TEST_ASSERT_EQUAL_UINT8(TRUE, activeStream.active);
  TEST_ASSERT_EQUAL_UINT32(101, activeStream.eventId);
  TEST_ASSERT_EQUAL_UINT32(0, activeStream.currentImageIndex);
  TEST_ASSERT_EQUAL_UINT32(2, activeStream.currentChunk);
  TEST_ASSERT_EQUAL_STRING(folder, activeStream.folderPath);

  cleanup_incidents_and_dir(root);
  ble_teardown();
}

void test_ble_proto_event_info_request(void) {
  const char* root = "/tmp/ble_proto_info_req";
  const char* folder = "/tmp/ble_proto_info_req/incident202";

  ble_setup();
  cleanup_incidents_and_dir(root);
  create_incident_fixture(folder, 202, 1, "image-approach-1500ms.jpg", "1500,10.0\n");
  set_ble_state(TRUE, TRUE, TRUE);

  IDBC_AppToDevice cmd = IDBC_AppToDevice_init_default;
  cmd.which_payload = IDBC_AppToDevice_event_info_request_tag;
  cmd.payload.event_info_request.event_id = 202;

  TEST_ASSERT_EQUAL_UINT8(TRUE, push_app_cmd(&cmd));
  handle_pending_bluetooth_tasks();

  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleCmdQueue)->count);
  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleImageReqQueue)->count);
  TEST_ASSERT_TRUE(serial_call_count >= 1);
  TEST_ASSERT_TRUE(last_serial_msg[0] != '\0');

  cleanup_incidents_and_dir(root);
  ble_teardown();
}

void test_ble_proto_bad_packet(void) {
  ble_setup();
  set_ble_state(TRUE, TRUE, TRUE);

  TestBleIncomingPacket bad_pkt;
  memset(&bad_pkt, 0, sizeof(bad_pkt));
  bad_pkt.len = 4;
  bad_pkt.data[0] = 0xFF;
  bad_pkt.data[1] = 0xFF;
  bad_pkt.data[2] = 0xFF;
  bad_pkt.data[3] = 0x07;

  TEST_ASSERT_EQUAL_INT(pdTRUE, xQueueSend(bleCmdQueue, &bad_pkt, 0));
  handle_pending_bluetooth_tasks();

  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleCmdQueue)->count);
  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleImageReqQueue)->count);
  TEST_ASSERT_TRUE(serial_call_count >= 1);
  TEST_ASSERT_TRUE(last_serial_msg[0] != '\0');

  ble_teardown();
}

void test_ble_proto_event_transfer_ack(void) {
  const char* root = "/tmp/ble_proto_ack_req";
  const char* folder = "/tmp/ble_proto_ack_req/incident303";

  ble_setup();
  cleanup_incidents_and_dir(root);
  create_incident_fixture(folder, 303, 1, "image-start-2000ms.jpg", "2000,8.0\n");
  set_ble_state(TRUE, TRUE, TRUE);

  TEST_ASSERT_EQUAL_INT(1, get_pending_incident_count());
  TEST_ASSERT_EQUAL_INT(0, access(folder, F_OK));

  IDBC_AppToDevice cmd = IDBC_AppToDevice_init_default;
  cmd.which_payload = IDBC_AppToDevice_event_transfer_ack_tag;
  cmd.payload.event_transfer_ack.event_id = 303;

  TEST_ASSERT_EQUAL_UINT8(TRUE, push_app_cmd(&cmd));
  handle_pending_bluetooth_tasks();

  TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)((MockQueue *)bleCmdQueue)->count);
  TEST_ASSERT_EQUAL_INT(0, get_pending_incident_count());
  TEST_ASSERT_NOT_EQUAL_INT(0, access(folder, F_OK));

  cleanup_incidents_and_dir(root);
  ble_teardown();
}

extern "C" void run_all_ble_tests(void) {
  RUN_TEST(test_ble_device_update_order);
  RUN_TEST(test_ble_failed_or_not_ready_connection_states);
  RUN_TEST(test_ble_proto_image_transfer_request);
  RUN_TEST(test_ble_proto_event_info_request);
  RUN_TEST(test_ble_proto_bad_packet);
  RUN_TEST(test_ble_proto_event_transfer_ack);
}