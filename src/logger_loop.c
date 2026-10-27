#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include "logger_loop.h"
#include "helper_functions.h"

#define DELAY_MS 500.0

uint8_t try_log_shot(int shot_id, double *last_shot_time) {
    if(last_shot_time == NULL){
        return 2;
    }

    double current_time = get_current_time_ms();
    
    if (current_time - *last_shot_time >= DELAY_MS) {
        printf("[LOG] Shot %d saved at %.0f ms\n", shot_id, current_time);
        
        *last_shot_time = current_time; 
        return 0;
    }

    return 1;
}