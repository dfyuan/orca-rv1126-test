#ifndef CAM_LOG_H
#define CAM_LOG_H

/* Module-local evt_log event ids for EVT_MOD_CAM.
 *
 * One CAM id table shared by the sequence executor and the temperature hook so
 * every EVT_MOD_CAM line decodes unambiguously. Argument encoding:
 *   CAM_LOG_STEP_OK:       arg0 = step index, arg1 = op enum
 *   CAM_LOG_STEP_RETRY:    arg0 = step index, arg1 = retry ordinal (1-based)
 *   CAM_LOG_STEP_TIMEOUT:  arg0 = step index, arg1 = attempt ordinal (1-based)
 *   CAM_LOG_STEP_FAIL:     arg0 = step index, arg1 = hal result enum
 *   CAM_LOG_RUN_DONE:      arg0 = steps_ok (clamped), arg1 = retries (clamped)
 *   CAM_LOG_CFG_MISSING:   arg0 = 1 (retry policy unconfigured), arg1 = 0
 *   CAM_LOG_TEMP_LEVEL:    arg0 = cam_temp_level_t raw value, arg1 = 0
 *   CAM_LOG_TEMP_REJECTED: arg0 = raw rejected level, arg1 = 0
 */
typedef enum {
    CAM_LOG_STEP_OK = 1,
    CAM_LOG_STEP_RETRY = 2,
    CAM_LOG_STEP_TIMEOUT = 3,
    CAM_LOG_STEP_FAIL = 4,
    CAM_LOG_RUN_DONE = 5,
    CAM_LOG_CFG_MISSING = 6,
    CAM_LOG_TEMP_LEVEL = 7,
    CAM_LOG_TEMP_REJECTED = 8
} cam_log_event_t;

#endif
