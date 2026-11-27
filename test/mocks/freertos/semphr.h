#ifndef MOCK_FREERTOS_SEMPHR_H
#define MOCK_FREERTOS_SEMPHR_H

#include "FreeRTOS.h"

typedef void* SemaphoreHandle_t;

static int mock_semphr_locked = 0;

static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t mutex, TickType_t blockTime) {
    (void)blockTime;
    if (mutex == nullptr || mock_semphr_locked) {
        return pdFALSE;
    }
    mock_semphr_locked = 1;
    return pdTRUE;
}

static inline void xSemaphoreGive(SemaphoreHandle_t mutex) {
    if (mutex != nullptr) {
        mock_semphr_locked = 0;
    }
}

#endif