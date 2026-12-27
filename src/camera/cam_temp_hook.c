#include "cam_temp_hook.h"

#include <string.h>

/* Temperature-linked degrade hook placeholder (WP-S3-CAM-05, CAM-09, SR-10).
 *
 * No threshold or derate number exists here: BAT publishes the level and this
 * hook forwards WARN/CRITICAL/NORMAL to a caller-bound callback. UNKNOWN and
 * out-of-range values are rejected and counted; a prior level is unchanged. */

static void temp_log(cam_temp_hook_t *hook, cam_temp_log_event_t event_id,
                     fault_code_t fault, uint32_t a0, uint32_t a1)
{
    if (hook->log != NULL)
        (void)evt_log_emit(hook->log, EVT_MOD_CAM, (uint32_t)event_id, fault, a0, a1);
}

cam_status_t cam_temp_hook_init(cam_temp_hook_t *hook, evt_log_t *log)
{
    if (hook == NULL)
        return CAM_ERR_INVALID_ARG;
    memset(hook, 0, sizeof(*hook));
    hook->log = log;
    hook->level = CAM_TEMP_LEVEL_UNKNOWN;
    return CAM_OK;
}

void cam_temp_hook_bind(cam_temp_hook_t *hook, cam_degrade_hook_fn_t fn, void *ctx)
{
    if (hook == NULL)
        return;
    hook->degrade_hook = fn;
    hook->degrade_ctx = ctx;
}

cam_status_t cam_temp_hook_on_level(cam_temp_hook_t *hook, cam_temp_level_t level)
{
    if (hook == NULL)
        return CAM_ERR_INVALID_ARG;

    unsigned raw = (unsigned)level;
    if (raw == (unsigned)CAM_TEMP_LEVEL_UNKNOWN || raw >= (unsigned)CAM_TEMP_LEVEL_COUNT) {
        hook->rejected_events++;
        temp_log(hook, CAM_TEMP_LOG_REJECTED, FAULT_UNKNOWN_EVENT, raw, 0u);
        return CAM_ERR_UNKNOWN_EVENT;
    }

    hook->level = level;
    hook->temp_events++;
    temp_log(hook, CAM_TEMP_LOG_LEVEL, FAULT_NONE, raw, 0u);
    if (hook->degrade_hook != NULL) {
        hook->degrade_calls++;
        hook->degrade_hook(hook->degrade_ctx, level);
    }
    return CAM_OK;
}

const char *cam_temp_level_name(cam_temp_level_t level)
{
    switch (level) {
    case CAM_TEMP_LEVEL_UNKNOWN:
        return COMMON_UNKNOWN_TAG;
    case CAM_TEMP_LEVEL_NORMAL:
        return "NORMAL";
    case CAM_TEMP_LEVEL_WARN:
        return "WARN";
    case CAM_TEMP_LEVEL_CRITICAL:
        return "CRITICAL";
    case CAM_TEMP_LEVEL_COUNT:
    default:
        return COMMON_UNKNOWN_TAG;
    }
}
