#ifndef SYS_INIT_ORDER_H
#define SYS_INIT_ORDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Shared init order placeholder table (REQ-SHR-06, A-SHR-01 proposed,
 * shared-resources.md §2). Only the step order carries meaning; every delay,
 * rail, clock and bus value is unsourced (UNK-SHR-05/07/08) and stays UNSET.
 *
 * P-SHR-01: identifier for this placeholder table, assigned by handoff.md
 * WP-S3-SYS-01 ("sys_init_order[] 占位表（字段 UNKNOWN/P-SHR）"). Not a product
 * specification. */

#define SYS_INIT_DELAY_UNSET UINT64_MAX

typedef enum {
    SYS_INIT_POWER_RAIL = 0, /* 1: power rails up */
    SYS_INIT_CLOCK,          /* 2: clock sources / gates */
    SYS_INIT_RESET_RELEASE,  /* 3: reset release */
    SYS_INIT_BUS,            /* 4: buses (I2C/SDIO/SPI ...) */
    SYS_INIT_FUNCTION_LINK,  /* 5: module chains (CAM/AUD/WIF/BAT ...) */
    SYS_INIT_STAGE_COUNT
} sys_init_stage_t;

typedef struct {
    sys_init_stage_t stage;
    const char *step_name;
    bool delay_known;         /* false until UNK-SHR-05 is closed with a source */
    uint64_t delay_ns;        /* SYS_INIT_DELAY_UNSET while unsourced */
    const char *unknown_ref;  /* UNK id(s) that gate this step */
    const char *proposed_ref; /* P-SHR placeholder tag for the ordering itself */
} sys_init_order_entry_t;

extern const sys_init_order_entry_t sys_init_order[];
extern const size_t sys_init_order_count;

/* Returns the entry for a stage, or NULL when the stage is not in the table. */
const sys_init_order_entry_t *sys_init_order_at(sys_init_stage_t stage);

#endif
