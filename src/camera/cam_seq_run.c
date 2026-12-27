#include "cam_seq.h"

#include "../common/mono_clock.h"

#include <string.h>

/* CAM sequence executor (WP-S3-CAM-04, design.md §3.4/§3.5/§3.7).
 *
 * Single-threaded, non-blocking step walk:
 *   - schema/source validation then order validation run before any HAL call;
 *   - each step is invoked in place, retried only with a configured finite
 *     budget (no literal default retry count);
 *   - timeout detection is symbolic (CAM_HAL_TIMEOUT) or, only when the step
 *     declares a known timeout and a monotonic clock is installed, measured
 *     with mono_clock_ns() around the HAL call;
 *   - a final failure/timeout aborts the run with CAM_ERR_HAL.
 * The executor never sleeps and never fabricates a timing value. */

static void run_log(cam_seq_runner_t *runner, cam_run_log_event_t event_id,
                    fault_code_t fault, uint32_t a0, uint32_t a1)
{
    if (runner->log != NULL)
        (void)evt_log_emit(runner->log, EVT_MOD_CAM, (uint32_t)event_id, fault, a0, a1);
}

static uint32_t clamp_u32(uint64_t v)
{
    return (v > (uint64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)v;
}

cam_status_t cam_seq_runner_init(cam_seq_runner_t *runner, const cam_hal_ops_t *ops,
                                 void *ops_ctx, const cam_retry_policy_t *retry,
                                 evt_log_t *log)
{
    if (runner == NULL)
        return CAM_ERR_INVALID_ARG;
    memset(runner, 0, sizeof(*runner));
    if (ops == NULL || ops->step == NULL)
        return CAM_ERR_INVALID_ARG;

    bool configured = false;
    uint32_t max_retries = CAM_RETRY_UNSET;
    if (retry != NULL) {
        cam_status_t st = cam_retry_policy_valid(retry);
        if (st == CAM_ERR_INVALID_ARG)
            return st;
        if (st == CAM_OK) {
            configured = true;
            max_retries = retry->max_retries;
        }
    }

    runner->ops = ops;
    runner->ops_ctx = ops_ctx;
    runner->retry_configured = configured;
    runner->max_retries = max_retries;
    runner->log = log;
    return CAM_OK;
}

cam_status_t cam_seq_run(cam_seq_runner_t *runner, const cam_profile_t *profile,
                         const cam_order_rule_t *order_rule)
{
    if (runner == NULL || profile == NULL || runner->ops == NULL ||
        runner->ops->step == NULL)
        return CAM_ERR_INVALID_ARG;

    memset(&runner->stats, 0, sizeof(runner->stats));

    cam_status_t st = cam_profile_validate(profile);
    if (st != CAM_OK)
        return st;
    st = cam_order_validate(order_rule, profile->steps, profile->step_count, NULL);
    if (st != CAM_OK)
        return st;

    if (!runner->retry_configured) {
        runner->stats.cfg_missing = 1u;
        run_log(runner, CAM_RUN_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED, 1u, 0u);
    }

    for (size_t i = 0u; i < profile->step_count; ++i) {
        const cam_step_t *step = &profile->steps[i];
        uint64_t retries_used = 0u;

        for (;;) {
            uint64_t t0 = MONO_CLOCK_NS_UNSET;
            uint64_t t1 = MONO_CLOCK_NS_UNSET;
            bool measure = step->timeout.known && mono_clock_source_installed();
            if (measure)
                t0 = mono_clock_ns();

            cam_hal_result_t result = runner->ops->step(runner->ops_ctx, i, step);
            runner->stats.hal_calls++;

            if ((unsigned)result >= (unsigned)CAM_HAL_RESULT_COUNT)
                result = CAM_HAL_FAIL;

            if (measure) {
                t1 = mono_clock_ns();
                if (t0 != MONO_CLOCK_NS_UNSET && t1 != MONO_CLOCK_NS_UNSET &&
                    t1 >= t0 && (t1 - t0) > step->timeout.ns)
                    result = CAM_HAL_TIMEOUT;
            }

            bool timed_out = (result == CAM_HAL_TIMEOUT);
            if (result == CAM_HAL_OK) {
                runner->stats.steps_ok++;
                runner->stats.current_index = i + 1u;
                run_log(runner, CAM_RUN_LOG_STEP_OK, FAULT_NONE, clamp_u32((uint64_t)i),
                        (uint32_t)step->op);
                break;
            }

            if (timed_out)
                runner->stats.timeouts++;

            bool can_retry = runner->retry_configured &&
                             retries_used < (uint64_t)runner->max_retries;
            if (can_retry) {
                retries_used++;
                runner->stats.retries++;
                run_log(runner, CAM_RUN_LOG_STEP_RETRY,
                        timed_out ? FAULT_TIMEOUT : FAULT_HAL,
                        clamp_u32((uint64_t)i), clamp_u32(retries_used));
                continue;
            }

            runner->stats.steps_fail++;
            runner->stats.current_index = i;
            uint64_t attempt_ordinal = retries_used + 1u;
            if (timed_out) {
                run_log(runner, CAM_RUN_LOG_STEP_TIMEOUT, FAULT_TIMEOUT,
                        clamp_u32((uint64_t)i), clamp_u32(attempt_ordinal));
            } else {
                run_log(runner, CAM_RUN_LOG_STEP_FAIL, FAULT_HAL,
                        clamp_u32((uint64_t)i), (uint32_t)result);
            }
            return CAM_ERR_HAL;
        }
    }

    runner->stats.completed = true;
    run_log(runner, CAM_RUN_LOG_RUN_DONE, FAULT_NONE, clamp_u32(runner->stats.steps_ok),
            clamp_u32(runner->stats.retries));
    return CAM_OK;
}
