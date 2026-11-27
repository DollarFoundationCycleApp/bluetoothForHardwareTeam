#ifndef MOCK_FREERTOS_QUEUE_H
#define MOCK_FREERTOS_QUEUE_H

#include <stddef.h>
#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void* QueueHandle_t;

#ifndef pdMS_TO_TICKS
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#endif

#ifndef portTICK_PERIOD_MS
#define portTICK_PERIOD_MS ((TickType_t)1)
#endif

#ifndef vTaskDelay
static inline void vTaskDelay(TickType_t ticksToDelay) {
    (void)ticksToDelay;
}
#endif

static inline TickType_t xTaskGetTickCount(void) {
    return 0;
}

static inline BaseType_t xTaskCreatePinnedToCore(
    void (*pvTaskCode)(void*),
    const char* const pcName,
    const uint32_t usStackDepth,
    void* const pvParameters,
    uint32_t uxPriority,
    void* const pvCreatedTask,
    const int xCoreID) {
    (void)pvTaskCode;
    (void)pcName;
    (void)usStackDepth;
    (void)pvParameters;
    (void)uxPriority;
    (void)pvCreatedTask;
    (void)xCoreID;
    return pdTRUE;
}

QueueHandle_t xQueueCreate(size_t uxQueueLength, size_t uxItemSize);
BaseType_t xQueueSend(QueueHandle_t xQueue, const void* pvItemToQueue, TickType_t xTicksToWait);
BaseType_t xQueueReceive(QueueHandle_t xQueue, void* pvBuffer, TickType_t xTicksToWait);

#ifdef __cplusplus
}
#endif

#endif