#ifndef TUYA_CLIENT_H
#define TUYA_CLIENT_H

#include <libtuya-include/tuyalink_core.h>

int  tuya_client_init(const char *device_id, const char *device_secret);
void tuya_client_loop(void);
void tuya_client_deinit(void);
int tuya_client_report(const char *json);

#endif