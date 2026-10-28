#include <stdlib.h>
#include <stdio.h>
#include <signal.h>
#include <sys/sysinfo.h>
#include <syslog.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include "cpu_info.h"
#include "tuya_client.h"
#include "cJSON.h"


#define DELAY_MS 1000.0

static volatile sig_atomic_t stop_requested = 0;

static void handle_stop_signal(int signo){
    (void)signo;
    stop_requested = 1;
}

static void add_property(cJSON *root, const char *id, double value)
{
    cJSON *prop = cJSON_AddObjectToObject(root, id);
    cJSON_AddNumberToObject(prop, "value", value);
}

int register_signal_handlers(void){
    struct sigaction sa = {0};
    sa.sa_handler = handle_stop_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1 || sigaction(SIGQUIT, &sa, NULL) == -1){
        perror("register_signal_handlers: sigaction");
        return LG_SIGACT_ERROR;
    }

    return LG_SUCCESS;
}

int try_log_shot(int shot_id, double *last_shot_time) {
    if(last_shot_time == NULL){
        return LG_BAD_FUNC_ARG;
    }

    double current_time = get_current_time_ms();
    
    if (current_time - *last_shot_time >= DELAY_MS) {
        struct sysinfo *info = malloc(sizeof(struct sysinfo));
        if(info == NULL){
            return LG_MEMORY_E;
        }

        if(sysinfo(info) != 0){
            free(info);
            return LG_SSL_ERROR_SYSCALL;
        }

        double cpu_usage = 0;
        if(get_cpu_usage(&cpu_usage) != LG_SUCCESS){
            free(info);
            return LG_FREAD_ERROR;
        }

        cJSON *root = cJSON_CreateObject();
        if(root == NULL){
            free(info);
            return LG_MEMORY_E;
        }

        add_property(root, "total_ram", (double)info->totalram * info->mem_unit);
        add_property(root, "free_ram",  (double)info->freeram  * info->mem_unit);
        add_property(root, "uptime",    info->uptime);
        add_property(root, "cpu_usage", cpu_usage);
        
        char *json = cJSON_PrintUnformatted(root);
        int ret = tuya_client_report(json);

        cJSON_free(json);
        cJSON_Delete(root);

        free(info);

        *last_shot_time = current_time;
        return ret;
    }

    return LG_NOT_READY_ERROR;
}

uint8_t get_is_stop_requested(){
    return stop_requested;
}