#include <stdio.h>
#include <syslog.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include "tuya_client.h"
#include <libtuya-include/cJSON.h>
#include "memory_info.h"
#include "net_info.h"

#define DELAY_MS 1000.0

static volatile sig_atomic_t stop_requested = 0;
static int reporting_ok = 0;

static void handle_stop_signal(int signo){
    (void)signo;
    stop_requested = 1;
}

int register_signal_handlers(void){
    struct sigaction sa = {0};
    sa.sa_handler = handle_stop_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1 || sigaction(SIGQUIT, &sa, NULL) == -1){
        syslog(LOG_ERR, "sigaction: %s", strerror(errno));
        return LG_SIGACT_ERROR;
    }

    return LG_SUCCESS;
}

static int report_to_tuya(cJSON *root){
    if(root == NULL){
        return LG_BAD_FUNC_ARG;
    }

    char *json = cJSON_PrintUnformatted(root);
    if(json == NULL){
        cJSON_Delete(root);
        return LG_MEMORY_E;
    }
    int ret = tuya_client_report(json);

    cJSON_free(json);
    cJSON_Delete(root);

    return ret;
}

static cJSON *build_report(const struct memory_info *mem, const struct iface_info *ifaces, int count){
    cJSON *root = memory_to_json(mem);
    if(root == NULL){
        return NULL;
    }

    cJSON *list = interfaces_to_json(ifaces, count);
    if(list == NULL){
        cJSON_Delete(root);
        return NULL;
    }

    cJSON *prop = cJSON_AddObjectToObject(root, "network_interfaces");
    if(prop == NULL){
        cJSON_Delete(list);
        cJSON_Delete(root);
        return NULL;
    }
    cJSON_AddItemToObject(prop, "value", list);

    return root;
}

int try_log_shot(double *last_shot_time) {
    if(last_shot_time == NULL){
        return LG_BAD_FUNC_ARG;
    }

    double current_time = get_current_time_ms();
    
    if (current_time - *last_shot_time >= DELAY_MS) {
        *last_shot_time = current_time;

        struct memory_info mem;
        int ret = get_memory_info(&mem);
        if(ret != LG_SUCCESS){
            reporting_ok = 0;
            return ret;
        }

        struct iface_info ifaces[MAX_IFACES];
        int count = 0;
        ret = get_interfaces_info(ifaces, MAX_IFACES, &count);
        if(ret != LG_SUCCESS){
            reporting_ok = 0;
            return ret;
        }

        cJSON *root = build_report(&mem, ifaces, count);
        if(root == NULL){
            syslog(LOG_ERR, "can't build report JSON: out of memory");
            reporting_ok = 0;
            return LG_MEMORY_E;
        }

        ret = report_to_tuya(root);
        if(ret == LG_SUCCESS && !reporting_ok){
            syslog(LOG_INFO, "reporting to Tuya cloud: RAM %.0f/%.0f MB free, CPU %.1f%%, %d interface(s)",
                   mem.free_ram / (1024 * 1024), mem.total_ram / (1024 * 1024), mem.cpu_usage, count);
        }
        reporting_ok = (ret == LG_SUCCESS);
        return ret;
    }

    return LG_NOT_READY_ERROR;
}

uint8_t get_is_stop_requested(){
    return stop_requested;
}
