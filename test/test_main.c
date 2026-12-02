#include <unity.h>

void test_image_chunk_protobuf_roundtrip();
void test_normal_image_1000_bytes();
void test_fifo_device_storage_limit();
void test_duplicate_device_deduplication();
void test_incidentManager_full();
extern void run_all_ble_tests();

void setUp(void) {}
void tearDown(void) {}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_image_chunk_protobuf_roundtrip);
    RUN_TEST(test_normal_image_1000_bytes);

    test_incidentManager_full(); //todo solve a way to get freeRTOS/freertos.h and freeRTOS/semphr.h into the pio native files
    run_all_ble_tests();
    return UNITY_END();
}