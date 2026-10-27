#include "helper_functions.h"
#include <time.h>

double get_current_time_ms(void){
    return ((double)clock() / CLOCKS_PER_SEC) * 1000.0;
}