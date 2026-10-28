#include <stdio.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include "lg_error.h"

int main(int argc, char *argv[]) {
    double last_shot_time = 0.0;
    int current_shot_id = 0;

    if(register_signal_handlers() != LG_SUCCESS){
        return 1;
    }

    while (current_shot_id <= 5) {
        if(try_log_shot(current_shot_id, &last_shot_time) == 0){
            current_shot_id++;
        }
    }
}