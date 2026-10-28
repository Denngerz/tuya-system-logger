#include <stdio.h>
#include "lg_error.h"

const char *lg_get_error_string(int error){
    switch(error){
        case LG_SUCCESS:
            break;

        case LG_MEMORY_E:
            break;

        case LG_SIGACT_ERROR:
            break;

        case LG_BAD_FUNC_ARG:
            break;
        
        default:
            break;
    }

    return NULL;
}