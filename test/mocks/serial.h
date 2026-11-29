#ifndef SERIAL_H
#define SERIAL_H

#ifdef __cplusplus
extern "C" {
#endif

extern char last_serial_msg[512];
extern int serial_call_count;

void serial_print(const char* str);

#ifdef __cplusplus
}
#endif

#endif