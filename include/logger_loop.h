#ifndef LOGGER_LOOP_H
#define LOGGER_LOOP_H

#include <stdint.h>
#include "lg_error.h"

int try_log_shot(int shot_id, double *last_shot_time);
int register_signal_handlers(void);

uint8_t get_is_stop_requested();

#endif
