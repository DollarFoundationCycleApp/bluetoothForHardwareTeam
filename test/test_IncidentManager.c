#include <unity.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// Capture serial_print output so we can check directory logs
static char last_serial_msg[512];
static int serial_call_count = 0;

void serial_print(const char* str) { // overwrite of ibdc.ino for logs. 
    serial_call_count++;
    if (str != NULL) {
        snprintf(last_serial_msg, sizeof(last_serial_msg), "%s", str);
    } else {
        last_serial_msg[0] = '\0';
    }
}

#include "IncidentManager.h"

static int fake_mutex_token = 1;
extern int mock_semphr_locked;

SemaphoreHandle_t incidentMutex = &fake_mutex_token;
extern IncidentNode* pendingIncidentsHead;

// test helpers (scoped to prevent test collisions)
static const char* INCIDENT_TEST_ROOT = "/tmp/incident_mgr_unity_test";

static void make_dir_if_needed(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        TEST_ASSERT_EQUAL_INT(0, mkdir(path, 0777));
    }
}

static void write_dummy_file(const char* path, const char* content) {
    FILE* f = fopen(path, "wb");
    TEST_ASSERT_NOT_NULL(f);
    if (content != NULL) {
        fputs(content, f);
    }
    fclose(f);
}

static void free_all_incident_nodes(void) {
    IncidentNode* curr = pendingIncidentsHead;
    while (curr != NULL) {
        IncidentNode* next = curr->next;
        free(curr);
        curr = next;
    }
    pendingIncidentsHead = NULL;
}

// Private setup/teardown called inside each test instead of global setUp/tearDown
static void incident_mgr_setup(void) {
    serial_call_count = 0;
    last_serial_msg[0] = '\0';
    mock_semphr_locked = 0;

    free_all_incident_nodes();
    remove_dir_recursive(INCIDENT_TEST_ROOT);
    make_dir_if_needed(INCIDENT_TEST_ROOT);
}

static void incident_mgr_teardown(void) {
    free_all_incident_nodes();
    remove_dir_recursive(INCIDENT_TEST_ROOT);
}

void test_queue_incident_folders_finds_matching_and_counts_images(void) {
    incident_mgr_setup();

    // Looks for folders starting with "incident" and counts .jpg / .png
    char inc1[256], inc2[256], other[256]; // todo update with recorded data if we need to when we switch it over to recordedData. 
    snprintf(inc1, sizeof(inc1), "%s/incident101", INCIDENT_TEST_ROOT);
    snprintf(inc2, sizeof(inc2), "%s/INCIDENT202", INCIDENT_TEST_ROOT);
    snprintf(other, sizeof(other), "%s/RecordedData1", INCIDENT_TEST_ROOT);

    make_dir_if_needed(inc1);
    make_dir_if_needed(inc2);
    make_dir_if_needed(other);

    write_dummy_file("/tmp/incident_mgr_unity_test/incident101/image-start-1000ms.jpg", "jpgdata");
    write_dummy_file("/tmp/incident_mgr_unity_test/incident101/debug.png", "pngdata");
    write_dummy_file("/tmp/incident_mgr_unity_test/incident101/data.csv", "1000,12.5\n");

    write_dummy_file("/tmp/incident_mgr_unity_test/INCIDENT202/image-approach-2500ms.jpg", "jpgdata");

    // Non-"incident" folder should be ignored for now
    write_dummy_file("/tmp/incident_mgr_unity_test/RecordedData1/image-start-500ms.jpg", "jpgdata");

    queue_incident_folders(INCIDENT_TEST_ROOT);

    TEST_ASSERT_EQUAL_INT(2, get_pending_incident_count());
    TEST_ASSERT_EQUAL_STRING(inc1, find_target_path(101));
    TEST_ASSERT_EQUAL_STRING(inc2, find_target_path(202));
    TEST_ASSERT_EQUAL_STRING("", find_target_path(999));

    uint32_t count101 = 999, count202 = 999;
    for (IncidentNode* n = pendingIncidentsHead; n != NULL; n = n->next) {
        if (n->eventId == 101) count101 = n->imageCount;
        if (n->eventId == 202) count202 = n->imageCount;
    }
    TEST_ASSERT_EQUAL_UINT32(2, count101);
    TEST_ASSERT_EQUAL_UINT32(1, count202);

    incident_mgr_teardown();
}

void test_queue_incident_folders_skips_duplicate_event_ids(void) {
    incident_mgr_setup();

    make_dir_if_needed("/tmp/incident_mgr_unity_test/incident77");

    // Scanning twice shouldn't push a duplicate node
    queue_incident_folders(INCIDENT_TEST_ROOT);
    queue_incident_folders(INCIDENT_TEST_ROOT);

    TEST_ASSERT_EQUAL_INT(1, get_pending_incident_count());

    incident_mgr_teardown();
}

void test_queue_incident_folders_missing_dir_handled_safely(void) {
    incident_mgr_setup();

    queue_incident_folders("/tmp/does_not_exist_at_all_999");
    TEST_ASSERT_EQUAL_INT(0, get_pending_incident_count());

    incident_mgr_teardown();
}

void test_remove_incident_node_head_middle_and_missing(void) {
    incident_mgr_setup();


    make_dir_if_needed("/tmp/incident_mgr_unity_test/incident10");
    make_dir_if_needed("/tmp/incident_mgr_unity_test/incident20");
    make_dir_if_needed("/tmp/incident_mgr_unity_test/incident30");
    queue_incident_folders(INCIDENT_TEST_ROOT);
    TEST_ASSERT_EQUAL_INT(3, get_pending_incident_count());

    TEST_ASSERT_EQUAL_UINT8(FALSE, remove_incident_node(404));
    TEST_ASSERT_EQUAL_INT(3, get_pending_incident_count());

    TEST_ASSERT_EQUAL_UINT8(TRUE, remove_incident_node(20));
    TEST_ASSERT_EQUAL_INT(2, get_pending_incident_count());
    TEST_ASSERT_EQUAL_STRING("", find_target_path(20));

    TEST_ASSERT_EQUAL_UINT8(TRUE, remove_incident_node(30));
    TEST_ASSERT_EQUAL_INT(1, get_pending_incident_count());

    TEST_ASSERT_EQUAL_UINT8(TRUE, remove_incident_node(10));
    TEST_ASSERT_EQUAL_INT(0, get_pending_incident_count());

    incident_mgr_teardown();
}

void test_refresh_list_clears_existing_nodes(void) {
    incident_mgr_setup();

    IncidentNode* oldNode = (IncidentNode*)malloc(sizeof(IncidentNode));
    TEST_ASSERT_NOT_NULL(oldNode);
    oldNode->eventId = 555;
    snprintf(oldNode->folderPath, MAX_PATH_LEN, "/tmp/incident_mgr_unity_test/incident555");
    oldNode->imageCount = 3;
    oldNode->active = TRUE;
    oldNode->next = NULL;
    pendingIncidentsHead = oldNode;

    refresh_list();
    TEST_ASSERT_EQUAL_STRING("", find_target_path(555));

    incident_mgr_teardown();
}

void test_mutex_lock_failure_prevents_unsafe_list_access(void) {
    incident_mgr_setup();

    xSemaphoreTake(incidentMutex, 0);

    TEST_ASSERT_EQUAL_INT(0, get_pending_incident_count());
    TEST_ASSERT_EQUAL_STRING("", find_target_path(1));
    TEST_ASSERT_EQUAL_UINT8(FALSE, remove_incident_node(1));

    xSemaphoreGive(incidentMutex);

    incident_mgr_teardown();
}

void test_remove_dir_recursive_removes_files_and_subfolders(void) {
    incident_mgr_setup();

    char subDir[512], csvFile[512], jpgFile[512];
    snprintf(subDir, sizeof(subDir), "%s/incident42/extra", INCIDENT_TEST_ROOT);
    snprintf(csvFile, sizeof(csvFile), "%s/incident42/data.csv", INCIDENT_TEST_ROOT);
    snprintf(jpgFile, sizeof(jpgFile), "%s/incident42/extra/image-start-1200ms.jpg", INCIDENT_TEST_ROOT);

    make_dir_if_needed("/tmp/incident_mgr_unity_test/incident42");
    make_dir_if_needed(subDir);
    write_dummy_file(csvFile, "1200,10.0\n");
    write_dummy_file(jpgFile, "img");

    TEST_ASSERT_EQUAL_UINT8(TRUE, remove_dir_recursive("/tmp/incident_mgr_unity_test/incident42"));

    struct stat st;
    TEST_ASSERT_NOT_EQUAL(0, stat("/tmp/incident_mgr_unity_test/incident42", &st));

    incident_mgr_teardown();
}

void test_remove_dir_recursive_missing_folder_returns_false(void) {
    incident_mgr_setup();

    TEST_ASSERT_EQUAL_UINT8(FALSE, remove_dir_recursive("/tmp/missing_incident_folder_abc"));

    incident_mgr_teardown();
}


void test_get_ms_from_image_title_valid_names(void) {
    incident_mgr_setup();

    uint32_t ms = 0;

    TEST_ASSERT_EQUAL_UINT8(TRUE, get_ms_from_image_title("image-4141ms.jpg", &ms));
    TEST_ASSERT_EQUAL_UINT32(4141, ms);

    TEST_ASSERT_EQUAL_UINT8(TRUE, get_ms_from_image_title("image-start-0ms.jpg", &ms));
    TEST_ASSERT_EQUAL_UINT32(0, ms);

    TEST_ASSERT_EQUAL_UINT8(TRUE, get_ms_from_image_title("image-approach-987654ms.jpg", &ms));
    TEST_ASSERT_EQUAL_UINT32(987654, ms);

    incident_mgr_teardown();
}

void test_get_ms_from_image_title_invalid_and_overflow_cases(void) {
    incident_mgr_setup();

    uint32_t ms = 777;

    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title(NULL, &ms));
    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("image-100ms.jpg", NULL));
    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("image-100ms.png", &ms));
    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("image-100ms.jpg.tmp", &ms));
    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("image-ms.jpg", &ms));
    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("ms.jpg", &ms));

    TEST_ASSERT_EQUAL_UINT8(FALSE, get_ms_from_image_title("image-99999999999999ms.jpg", &ms));

    incident_mgr_teardown();
}


void test_parse_incident_metadata_and_scan_directory(void) {
    incident_mgr_setup();

    char folder[256], csvPath[512], imgPath[512];
    snprintf(folder, sizeof(folder), "%s/incident_meta", INCIDENT_TEST_ROOT);
    snprintf(csvPath, sizeof(csvPath), "%s/data.csv", folder);
    snprintf(imgPath, sizeof(imgPath), "%s/image-start-500ms.jpg", folder);
    make_dir_if_needed(folder);

    write_dummy_file(csvPath, "500,10.00\n");
    write_dummy_file(imgPath, "jpg");

    TEST_ASSERT_EQUAL_UINT8(FALSE, parse_incident_metadata(NULL));
    TEST_ASSERT_EQUAL_UINT8(TRUE, parse_incident_metadata(folder));
    TEST_ASSERT_TRUE(serial_call_count >= 1);
    TEST_ASSERT_NOT_NULL(strstr(last_serial_msg, "image-start-500ms.jpg"));

    incident_mgr_teardown();
}

void test_incidentManager_full(void) {
    RUN_TEST(test_queue_incident_folders_finds_matching_and_counts_images);
    RUN_TEST(test_queue_incident_folders_skips_duplicate_event_ids);
    RUN_TEST(test_queue_incident_folders_missing_dir_handled_safely);
    RUN_TEST(test_remove_incident_node_head_middle_and_missing);
    RUN_TEST(test_refresh_list_clears_existing_nodes);
    RUN_TEST(test_mutex_lock_failure_prevents_unsafe_list_access);
    RUN_TEST(test_remove_dir_recursive_removes_files_and_subfolders);
    RUN_TEST(test_remove_dir_recursive_missing_folder_returns_false);
    RUN_TEST(test_get_ms_from_image_title_valid_names);
    RUN_TEST(test_get_ms_from_image_title_invalid_and_overflow_cases);
    RUN_TEST(test_parse_incident_metadata_and_scan_directory);
}