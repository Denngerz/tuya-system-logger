#include <stdio.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include "lg_error.h"

int main(int argc, char *argv[]) {
    double last_shot_time = 0.0;
    int current_shot_id = 0;

    if(register_signal_handlers() != LG_SUCCESS){
        printf("register_signal_handlers: can`t register signal handlers");
        return 1;
    }

    uint8_t status = 0;
    while (status == 0) {
        status = get_is_stop_requested();
        if(try_log_shot(current_shot_id, &last_shot_time) == LG_SUCCESS){
            current_shot_id++;
        }
    }
}