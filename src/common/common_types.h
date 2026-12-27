#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Status codes shared by all PoC slices (docs/design/design.md §2.1). */
typedef enum {
    COMMON_OK = 0,
    COMMON_ERR_INVALID_ARG,
    COMMON_ERR_NOT_CONFIGURED, /* table/field has no sourced value yet (UNK-*) */
    COMMON_ERR_UNKNOWN_EVENT,  /* code outside the module's defined enum */
    COMMON_ERR_NOT_FOUND,
    COMMON_ERR_FULL,
    COMMON_ERR_EMPTY,
    COMMON_ERR_BLOCKED,        /* a non-blocking contract was violated */
    COMMON_ERR_IO,             /* lower-level bus/IO failure (ADR-17, P-WIF-04) */
    COMMON_ERR_COUNT
} common_status_t;

/* Fault codes for counters, structured logs and host fault injection (REQ-SYS-06).
 * Values are opaque identifiers; they are not hardware encodings. */
typedef enum {
    FAULT_NONE = 0,
    FAULT_UNKNOWN_EVENT,
    FAULT_STALE,
    FAULT_NOT_CONFIGURED,
    FAULT_OVERFLOW,
    FAULT_UNDERFLOW,
    FAULT_TIMEOUT,
    FAULT_HAL,
    FAULT_INJECTED,
    FAULT_BLOCKED,
    FAULT_INVALID_ARG,
    FAULT_COUNT
} fault_code_t;

/* Text required for unsourced fields (design.md §1.3: code may only carry
 * UNKNOWN / UNK-* / P-* placeholders, never a guessed number). */
#define COMMON_UNKNOWN_TAG "UNKNOWN"

const char *fault_code_name(fault_code_t code);
const char *common_status_name(common_status_t status);

#endif
