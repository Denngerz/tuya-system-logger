#ifndef LOGGER_LOOP_H
#define LOGGER_LOOP_H

#include <stdint.h>
#include "lg_error.h"

uint16_t try_log_shot(int shot_id, double *last_shot_time);
uint16_t register_signal_handlers(void);

#endif
