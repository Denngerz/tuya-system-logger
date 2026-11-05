#ifndef UBUS_CONNECTION_H
#define UBUS_CONNECTION_H

#include <libubus.h>

int ubus_conn_init(void);
struct ubus_context *ubus_conn_get(void);
void ubus_conn_free(void);

#endif
