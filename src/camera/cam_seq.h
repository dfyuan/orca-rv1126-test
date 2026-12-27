#ifndef CAM_SEQ_H
#define CAM_SEQ_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"
#include "cam_profile.h"

/* CAM sequence model, finite retry and executor contracts
 * (WP-S3-CAM-03/04, design.md §3.3/§3.5/§3.7).
 *
 * Order model (A-CAM-01, proposed): power rail -> clock -> reset/pwdn release
 * -> I2C init writes -> stream start. The default rule below lists that order;
 * callers may supply a different cam_order_rule_t to validate a product variant.
 * Only operation order is checked: no delay, pulse, timeout or retry value is
 * assumed or embedded. Every step's timing fields stay UNKNOWN/UNK-* until a
 * sourced profile supplies them.
 *
 * Retry model (P-CAM-03 placeholder): a caller-configured finite number of
 * retries after the first failed attempt. No default count exists. If the
 * policy is absent/unconfigured, the executor makes exactly one attempt and
 * records the missing configuration instead of inventing a retry budget.
 *
 * Timing contract for hw-reviewer (WP-S3-CAM-03):
 *   - Covered sequence: sensor power-up/init, i.e. power rail -> clock ->
 *     reset/pwdn release -> I2C init write(s) -> stream start. The stop/capture
 *     state machines are NOT_RUN/OUT in this PoC slice (CAM-12 out); this
 *     module implements none of them and assumes no capture/stop timing.
 *   - Run state machine (single-threaded): validate schema/source -> validate
 *     order -> run steps in rank order -> completed (all ok) or aborted (first
 *     unrecoverable step failure). A failure never advances to a later step.
 *   - Steps execute strictly in validated order; a step is retried only in
 *     place (same index) before advancing, with no concurrent step state.
 *   - The executor never sleeps/waits: a step's delay/timeout values are data
 *     only and any timeout comparison uses the injected mono_clock_ns().
 *   - A failed step (HAL failure or timeout, after retries) aborts the whole
 *     run with CAM_ERR_HAL; later steps are not attempted. No stop sequence is
 *     synthesised on failure (real hardware recovery is NOT_RUN).
 *   - A timeout check is possible only when the profile step marks timeout
 *     known and a monotonic clock source is installed; otherwise the HAL
 *     result alone decides. No hardware time is assumed.
 *   - No delay, pulse, timeout or retry count literal is embedded; retries are
 *     caller-configured finite values (P-CAM-03 placeholder) and an
 *     unconfigured policy means exactly one attempt, logged as cfg_missing.
 */

/* ---------- Order validation (WP-S3-CAM-03) ---------- */

typedef struct {
    cam_step_op_t op;
    bool repeatable; /* consecutive repeats allowed inside this rank */
    bool required;   /* rank must be visited before advancing past it / at end */
} cam_order_entry_t;

typedef struct {
    const cam_order_entry_t *entries;
    size_t entry_count;
} cam_order_rule_t;

/* Built-in A-CAM-01 order rule; never contains timing or hardware values. */
const cam_order_rule_t *cam_order_default_rule(void);

typedef struct {
    size_t index;              /* offending/missing step position */
    cam_step_op_t observed;    /* CAM_STEP_COUNT when a required rank is absent */
    cam_step_op_t expected;    /* first missing rank, or repeated/misordered op */
    bool missing_required;     /* true when a required rank was skipped/missing */
} cam_order_report_t;

/* `rule == NULL` selects cam_order_default_rule().
 *   CAM_OK                order matches the configured rule
 *   CAM_ERR_INVALID_ARG   NULL steps with non-zero count, or malformed rule
 *   CAM_ERR_UNKNOWN_OP    a step op is outside cam_step_op_t
 *   CAM_ERR_ORDER         step rank goes backwards, a non-repeatable op repeats
 *                         consecutively, or a required rank is missing
 * `report` is optional; when present it is zeroed first and filled on error. */
cam_status_t cam_order_validate(const cam_order_rule_t *rule, const cam_step_t *steps,
                                size_t step_count, cam_order_report_t *report);

/* ---------- Finite retry policy (WP-S3-CAM-03) ---------- */

#define CAM_RETRY_UNSET UINT32_MAX

typedef struct {
    bool configured;      /* false = caller supplied no sourced policy */
    uint32_t max_retries; /* finite retries after the first failed attempt */
} cam_retry_policy_t;

/*   CAM_OK                 configured and max_retries != CAM_RETRY_UNSET
 *   CAM_ERR_NOT_CONFIGURED policy is NULL or marked !configured
 *   CAM_ERR_INVALID_ARG    configured but max_retries == CAM_RETRY_UNSET */
cam_status_t cam_retry_policy_valid(const cam_retry_policy_t *policy);

/* ---------- HAL contract and mock (WP-S3-CAM-04) ---------- */

typedef enum {
    CAM_HAL_OK = 0,
    CAM_HAL_FAIL,       /* device/bus operation failed */
    CAM_HAL_TIMEOUT,    /* operation timed out (injected or clock-measured) */
    CAM_HAL_UNSUPPORTED,
    CAM_HAL_RESULT_COUNT
} cam_hal_result_t;

const char *cam_hal_result_name(cam_hal_result_t result);

/* One HAL step. The mock and any future adapter receive the profile step as
 * data; unsourced target/payload/timing fields remain UNKNOWN placeholders and
 * are never interpreted as numeric hardware values by this slice. */
typedef struct {
    cam_hal_result_t (*step)(void *ctx, size_t step_index, const cam_step_t *step);
} cam_hal_ops_t;

/* Mock step-log record: keeps index/op/target/payload/source/sim-ts/result
 * for every HAL call. History is caller-provided bounded storage; on overflow
 * the oldest record is overwritten (evt_log ring convention) and counted. */
typedef struct {
    size_t index;
    cam_step_op_t op;
    const char *target;
    const char *payload;
    const char *source;
    cam_hal_result_t result;
    uint64_t sim_ts_ns; /* mono_clock_ns() at call; MONO_CLOCK_NS_UNSET if none */
} cam_hal_mock_record_t;

#define CAM_HAL_MOCK_FOREVER UINT32_MAX

typedef struct {
    size_t step_index; /* ignored when any_step is true */
    bool any_step;
    cam_hal_result_t result;
    uint32_t remaining; /* >= 1 finite remaining fires, or CAM_HAL_MOCK_FOREVER */
} cam_hal_mock_fault_t;

typedef struct {
    cam_hal_mock_record_t *history;
    size_t history_cap;
    size_t history_head;
    size_t history_count;
    uint64_t dropped;
    cam_hal_mock_fault_t *faults;
    size_t fault_cap;
    size_t fault_count;
    cam_hal_result_t default_result;
    uint64_t calls;
} cam_hal_mock_t;

/* history/faults may be NULL with matching capacity 0. The default result is
 * CAM_HAL_OK; fault entries override it until finite fires run out/cleared. */
cam_status_t cam_hal_mock_init(cam_hal_mock_t *mock, cam_hal_mock_record_t *history,
                               size_t history_cap, cam_hal_mock_fault_t *faults,
                               size_t fault_cap);
/* Adds an injection rule. `times` >= 1 or CAM_HAL_MOCK_FOREVER; 0 is rejected.
 * `step_index` may be any index; any_step=true matches every step. */
cam_status_t cam_hal_mock_inject(cam_hal_mock_t *mock, size_t step_index, bool any_step,
                                 cam_hal_result_t result, uint32_t times);
void cam_hal_mock_clear_injections(cam_hal_mock_t *mock);
const cam_hal_ops_t *cam_hal_mock_ops(void);
size_t cam_hal_mock_history_count(const cam_hal_mock_t *mock);
const cam_hal_mock_record_t *cam_hal_mock_history_at(const cam_hal_mock_t *mock,
                                                     size_t index);
uint64_t cam_hal_mock_dropped(const cam_hal_mock_t *mock);
uint64_t cam_hal_mock_calls(const cam_hal_mock_t *mock);

/* ---------- Executor (WP-S3-CAM-04) ---------- */

/* evt_log event ids (EVT_MOD_CAM). Argument encoding:
 *   RUN_LOG_STEP_OK:     arg0 = step index, arg1 = op enum
 *   RUN_LOG_STEP_RETRY:  arg0 = step index, arg1 = retry ordinal (1-based)
 *   RUN_LOG_STEP_TIMEOUT:arg0 = step index, arg1 = attempt ordinal (1-based)
 *   RUN_LOG_STEP_FAIL:   arg0 = step index, arg1 = hal result enum
 *   RUN_LOG_RUN_DONE:    arg0 = steps_ok (clamped), arg1 = retries (clamped)
 *   RUN_LOG_CFG_MISSING: arg0 = 1 (retry policy unconfigured), arg1 = 0 */
typedef enum {
    CAM_RUN_LOG_STEP_OK = 1,
    CAM_RUN_LOG_STEP_RETRY = 2,
    CAM_RUN_LOG_STEP_TIMEOUT = 3,
    CAM_RUN_LOG_STEP_FAIL = 4,
    CAM_RUN_LOG_RUN_DONE = 5,
    CAM_RUN_LOG_CFG_MISSING = 6
} cam_run_log_event_t;

typedef struct {
    uint64_t steps_ok;
    uint64_t steps_fail;   /* final failed step (1 on a failed run) */
    uint64_t retries;      /* retries actually attempted */
    uint64_t hal_calls;    /* HAL step invocations */
    uint64_t timeouts;     /* timed-out attempts (result or clock-measured) */
    uint64_t cfg_missing;  /* 1 once when retry policy was unconfigured */
    size_t current_index;  /* next step index, or failed index on error */
    bool completed;
} cam_run_stats_t;

typedef struct {
    const cam_hal_ops_t *ops;
    void *ops_ctx;
    bool retry_configured;
    uint32_t max_retries; /* CAM_RETRY_UNSET when !retry_configured */
    evt_log_t *log;
    cam_run_stats_t stats;
} cam_seq_runner_t;

/* Validates ops->step and retry policy. retry NULL/!configured is accepted as
 * "unconfigured" (logged, single attempt); configured but UNSET is invalid. */
cam_status_t cam_seq_runner_init(cam_seq_runner_t *runner, const cam_hal_ops_t *ops,
                                 void *ops_ctx, const cam_retry_policy_t *retry,
                                 evt_log_t *log);

/* Validates profile schema/source and order (default rule when order_rule is
 * NULL), then executes steps sequentially with in-place finite retries.
 * Resets stats for this run. Returns CAM_ERR_SCHEMA/SOURCE/UNKNOWN_OP/ORDER
 * before touching the HAL when validation fails, CAM_ERR_HAL on a final step
 * failure/timeout (run aborted), CAM_OK when all steps completed. */
cam_status_t cam_seq_run(cam_seq_runner_t *runner, const cam_profile_t *profile,
                         const cam_order_rule_t *order_rule);

#endif
