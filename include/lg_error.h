#ifndef LIST_ERROR_H
#define LIST_ERROR_H

typedef enum {
    LG_SUCCESS = 0,
    LG_MEMORY_E = -125,
    LG_BAD_FUNC_ARG = -173,
    LG_SIGACT_ERROR = -339,
    SSL_ERROR_SYSCALL = 5
} LgErrorCode;

const char *lg_get_error_string(int error);

#endif