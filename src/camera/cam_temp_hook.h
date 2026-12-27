#ifndef CAM_TEMP_HOOK_H
#define CAM_TEMP_HOOK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"
#include "cam_error.h"

/* CAM temperature-linked degrade hook (WP-S3-CAM-05, design.md §3.5,
 * REQ-CAM-09, SR-10).
 *
 * BAT is the single thermal authority: it publishes the thermal level and the
 * numeric thresholds are UNK-BAT-06. CAM only consumes the published level and
 * forwards a placeholder degrade callback; this slice defines no threshold,
 * derate amount or timing value. The caller wires the BAT event subscriber
 * (BAT_EVT_THERMAL_LEVEL) to cam_temp_hook_on_level(). NORMAL is forwarded too
 * so a subscriber can release a prior derate; UNKNOWN/out-of-range levels are
 * rejected and counted without calling the hook. */

typedef enum {
    CAM_TEMP_LEVEL_UNKNOWN = 0,
    CAM_TEMP_LEVEL_NORMAL,
    CAM_TEMP_LEVEL_WARN,
    CAM_TEMP_LEVEL_CRITICAL,
    CAM_TEMP_LEVEL_COUNT
} cam_temp_level_t;

typedef void (*cam_degrade_hook_fn_t)(void *ctx, cam_temp_level_t level);

typedef enum {
    CAM_TEMP_LOG_LEVEL = 1,
    CAM_TEMP_LOG_REJECTED = 2
} cam_temp_log_event_t;

typedef struct {
    evt_log_t *log; /* optional structured log */
    cam_degrade_hook_fn_t degrade_hook;
    void *degrade_ctx;
    cam_temp_level_t level;
    uint64_t temp_events;
    uint64_t degrade_calls;
    uint64_t rejected_events;
} cam_temp_hook_t;

cam_status_t cam_temp_hook_init(cam_temp_hook_t *hook, evt_log_t *log);
void cam_temp_hook_bind(cam_temp_hook_t *hook, cam_degrade_hook_fn_t fn, void *ctx);

/*   CAM_OK                  level accepted (NORMAL/WARN/CRITICAL)
 *   CAM_ERR_UNKNOWN_EVENT   UNKNOWN or outside the enum; no hook call
 *   CAM_ERR_INVALID_ARG     hook is NULL */
cam_status_t cam_temp_hook_on_level(cam_temp_hook_t *hook, cam_temp_level_t level);
const char *cam_temp_level_name(cam_temp_level_t level);

#endif
