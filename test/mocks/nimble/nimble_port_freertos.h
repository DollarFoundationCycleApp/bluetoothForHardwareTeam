#ifndef MOCK_NIMBLE_PORT_FREERTOS_H
#define MOCK_NIMBLE_PORT_FREERTOS_H

#ifdef __cplusplus
extern "C" {
#endif

void nimble_port_freertos_init(void (*host_task)(void*));
int nimble_port_freertos_deinit(void);

#ifdef __cplusplus
}
#endif

#endif