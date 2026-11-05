#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <syslog.h>
#include <argp.h>
#include "logger_loop.h"
#include "lg_error.h"
#include "tuya_client.h"
#include "ubus_connection.h"

struct log_info
{
    char device_id[64];
    char device_secret[64];
    char product_id[64];
};

static char doc[] = "sys-logger - sends router system information to the Tuya IoT cloud";

static struct argp_option options[] = {
    { "device-id",     'i', "ID",     0, "Tuya device ID",     0 },
    { "product-id",    'p', "ID",     0, "Tuya product ID",    0 },
    { "device-secret", 's', "SECRET", 0, "Tuya device secret", 0 },
    { 0 }
};

static void copy_arg(char *dst, size_t size, const char *arg, const char *name, struct argp_state *state)
{
    if (strlen(arg) >= size) {
        argp_error(state, "%s is too long (max %zu characters)", name, size - 1);
    }
    snprintf(dst, size, "%s", arg);
}

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    struct log_info *log_info = state->input;

    switch (key) {
    case 'i':
        copy_arg(log_info->device_id, sizeof(log_info->device_id), arg, "device-id", state);
        break;
    case 'p':
        copy_arg(log_info->product_id, sizeof(log_info->product_id), arg, "product-id", state);
        break;
    case 's':
        copy_arg(log_info->device_secret, sizeof(log_info->device_secret), arg, "device-secret", state);
        break;
    case ARGP_KEY_END:
        if (!*log_info->device_id || !*log_info->product_id || !*log_info->device_secret) {
            argp_error(state, "--device-id, --product-id and --device-secret are required");
        }
        break;
    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

static struct argp argp = { options, parse_opt, NULL, doc, NULL, NULL, NULL };

int main(int argc, char **argv) {
    struct log_info log_info = {0};

    openlog("sys-logger", LOG_PID, LOG_DAEMON);

    if (argp_parse(&argp, argc, argv, 0, NULL, &log_info) != 0) {
        syslog(LOG_ERR, "invalid command line arguments");
        closelog();
        return 1;
    }

    syslog(LOG_INFO, "arguments parsed: device_id=%s product_id=%s device_secret=(set)",
           log_info.device_id, log_info.product_id);
    syslog(LOG_INFO, "started (device %s)", log_info.device_id);

    if(register_signal_handlers() != LG_SUCCESS){
        syslog(LOG_ERR, "register_signal_handlers: can't register signal handlers");
        closelog();
        return 1;
    }

    double last_shot_time = 0.0;

    if (ubus_conn_init() != LG_SUCCESS) {
        closelog();
        return 1;
    }

    if (tuya_client_init(log_info.device_id, log_info.device_secret) != LG_SUCCESS) {
        ubus_conn_free();
        closelog();
        return 1;
    }

    while (!get_is_stop_requested()) {
        tuya_client_loop();
        try_log_shot(&last_shot_time);
    }

    tuya_client_deinit();
    ubus_conn_free();
    syslog(LOG_INFO, "stopped");
    closelog();
    return 0;
}
