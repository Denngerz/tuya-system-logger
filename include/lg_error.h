#ifndef LG_ERROR_H
#define LG_ERROR_H

typedef enum {
    LG_SUCCESS = 0,
    LG_MEMORY_E = -125,
    LG_BAD_FUNC_ARG = -173,
    LG_SIGACT_ERROR = -339,
    LG_SSL_ERROR_SYSCALL = 5,
    LG_BAD_PATH_ERROR = -244,
    LG_FREAD_ERROR = -315,
    LG_SOCKET_ERROR_E = -308,
    LG_NOT_READY_ERROR = -324
} LgErrorCode;

const char *lg_get_error_string(int error);

#endif