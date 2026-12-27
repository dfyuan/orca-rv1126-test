#include "common_types.h"

const char *fault_code_name(fault_code_t code)
{
    static const char *const names[FAULT_COUNT] = {
        [FAULT_NONE] = "NONE",
        [FAULT_UNKNOWN_EVENT] = "UNKNOWN_EVENT",
        [FAULT_STALE] = "STALE",
        [FAULT_NOT_CONFIGURED] = "NOT_CONFIGURED",
        [FAULT_OVERFLOW] = "OVERFLOW",
        [FAULT_UNDERFLOW] = "UNDERFLOW",
        [FAULT_TIMEOUT] = "TIMEOUT",
        [FAULT_HAL] = "HAL",
        [FAULT_INJECTED] = "INJECTED",
        [FAULT_BLOCKED] = "BLOCKED",
        [FAULT_INVALID_ARG] = "INVALID_ARG",
    };
    if ((unsigned)code >= (unsigned)FAULT_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[code];
}

const char *common_status_name(common_status_t status)
{
    static const char *const names[COMMON_ERR_COUNT] = {
        [COMMON_OK] = "OK",
        [COMMON_ERR_INVALID_ARG] = "INVALID_ARG",
        [COMMON_ERR_NOT_CONFIGURED] = "NOT_CONFIGURED",
        [COMMON_ERR_UNKNOWN_EVENT] = "UNKNOWN_EVENT",
        [COMMON_ERR_NOT_FOUND] = "NOT_FOUND",
        [COMMON_ERR_FULL] = "FULL",
        [COMMON_ERR_EMPTY] = "EMPTY",
        [COMMON_ERR_BLOCKED] = "BLOCKED",
        [COMMON_ERR_IO] = "IO",
    };
    if ((unsigned)status >= (unsigned)COMMON_ERR_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[status];
}
