#ifndef SERIAL_H
#define SERIAL_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

static char last_serial_msg[512];
static int serial_call_count = 0;

static inline void serial_print(const char* str) {
  serial_call_count++;
  if (str != NULL) {
    snprintf(last_serial_msg, sizeof(last_serial_msg), "%s", str);
  } else {
    last_serial_msg[0] = '\0';
  }
}

#ifdef __cplusplus
}
#endif

#endif