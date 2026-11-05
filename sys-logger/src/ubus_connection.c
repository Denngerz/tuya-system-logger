#include <syslog.h>
#include <libubus.h>
#include "lg_error.h"
#include "ubus_connection.h"

static struct ubus_context *ctx = NULL;

int ubus_conn_init(void){
    if (ctx != NULL){
        return LG_SUCCESS;
    }

    ctx = ubus_connect(NULL);
    if (ctx == NULL){
        syslog(LOG_ERR, "ubus: can't connect to ubusd (is it running?)");
        return LG_UBUS_CONNECT_ERROR;
    }

    syslog(LOG_INFO, "ubus: connected");
    return LG_SUCCESS;
}

struct ubus_context *ubus_conn_get(void){
    return ctx;
}

void ubus_conn_free(void){
    if (ctx != NULL){
        ubus_free(ctx);
        ctx = NULL;
    }
}
