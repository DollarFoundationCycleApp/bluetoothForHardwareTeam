#ifndef MOCK_FREERTOS_SEMPHR_H
#define MOCK_FREERTOS_SEMPHR_H

#include <stddef.h>
#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void* SemaphoreHandle_t;

extern int mock_semphr_locked;

static inline SemaphoreHandle_t xSemaphoreCreateMutex(void) {
    static int default_mutex = 1;
    return (SemaphoreHandle_t)&default_mutex;
}

static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t mutex, TickType_t blockTime) {
    (void)blockTime;
    if (mutex == NULL || mock_semphr_locked) {
        return pdFALSE;
    }
    mock_semphr_locked = 1;
    return pdTRUE;
}

static inline void xSemaphoreGive(SemaphoreHandle_t mutex) {
    if (mutex != NULL) {
        mock_semphr_locked = 0;
    }
}

#ifdef __cplusplus
}
#endif

#endif