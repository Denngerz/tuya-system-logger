#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include <signal.h>
#include "logger_loop.h"
#include "helper_functions.h"

#define DELAY_MS 500.0

static volatile sig_atomic_t stop_requested = 0;

static void handle_stop_signal(int signo){
    (void)signo;
    stop_requested = 1;
}

uint16_t register_signal_handlers(void){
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

uint16_t try_log_shot(int shot_id, double *last_shot_time) {
    if(last_shot_time == NULL){
        return LG_BAD_FUNC_ARG;
    }

    double current_time = get_current_time_ms();
    
    if (current_time - *last_shot_time >= DELAY_MS) {
        printf("[LOG] Shot %d saved at %.0f ms\n", shot_id, current_time);
        
        *last_shot_time = current_time;
        return LG_SUCCESS;
    }

    return 1;
}