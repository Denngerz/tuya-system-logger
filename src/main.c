#include <stdio.h>
#include <unistd.h>
#include <syslog.h>
#include <argp.h>
#include "logger_loop.h"
#include "lg_error.h"
#include "tuya_client.h"

struct log_info
{
    const char *device_id;
    const char *device_secret;
    const char *product_id;
    int daemon;
};

static struct argp_option options[] = {
      {"device-id",     'i', "ID",       0, "Tuya device ID",             0},
      {"device-secret", 's', "SECRET",   0, "Tuya device secret",         0},
      {"product-id",    'p', "ID",       0, "Tuya product ID",            0},
      {"daemon",        'd', 0,          0, "Run as a background daemon", 0},
      {0}
};

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    struct log_info *info = state->input;

    switch (key) {
    case 'i': info->device_id = arg; break;
    case 's': info->device_secret = arg; break;
    case 'p': info->product_id = arg; break;
    case 'd': info->daemon = 1; break;
    case ARGP_KEY_END:
        if (!info->device_id || !info->device_secret || !info->product_id)
            argp_error(state, "--device-id, --device-secret and --product-id are required");
        else if (!*info->device_id || !*info->device_secret || !*info->product_id)
            argp_error(state, "--device-id, --device-secret and --product-id can't be empty");
        break;
    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

static struct argp argp = {
    .options = options,
    .parser  = parse_opt,
    .doc     = "System logger daemon for Tuya IoT cloud.",
};

int main(int argc, char *argv[]) {
    struct log_info log_info = {0};

    if(argp_parse(&argp, argc, argv, 0, 0, &log_info) != 0){
        return 1;
    }

    if(log_info.daemon && daemon(0, 0) == -1){
        perror("daemon");
        return 1;
    }

    openlog("system_logger", LOG_PID, LOG_DAEMON);
    syslog(LOG_INFO, "started (device %s)", log_info.device_id);

    if(register_signal_handlers() != LG_SUCCESS){
        syslog(LOG_ERR, "register_signal_handlers: can't register signal handlers");
        closelog();
        return 1;
    }

    double last_shot_time = 0.0;
    
    if (tuya_client_init(log_info.device_id, log_info.device_secret) != LG_SUCCESS) {
        closelog();
        return 1;
    }

    while (!get_is_stop_requested()) {
        tuya_client_loop();
        try_log_shot(&last_shot_time);
    }

    tuya_client_deinit();
    syslog(LOG_INFO, "stopped");
    closelog();
    return 0;
}