#include <stdlib.h>
#include <stdio.h>
#include <signal.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include <sys/sysinfo.h>
#include "tuyalink_core.h"
#include "tuya_error_code.h"
#include "tuya_cacert.h"
#include "cpu_info.h"

#define DELAY_MS 200.0

static volatile sig_atomic_t stop_requested = 0;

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
        
        printf("Total RAM:%ld Free RAM:%ld Uptime:%ld CPU usage:%f\n", info->totalram, info->freeram, info->uptime, cpu_usage);
        *last_shot_time = current_time;
        free(info);
    }

    return LG_SUCCESS;
}

uint8_t get_is_stop_requested(){
    return stop_requested;
}