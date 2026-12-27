#ifndef LED_TYPES_H
#define LED_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"

/* Placeholder provenance for this slice:
 *   P-LED-01   state -> priority -> pattern table is a proposed placeholder
 *              (REQ-LED-01 is A*, not a product decision).
 *   P-LED-03   preemption-stack depth ceiling: supplied by the caller as
 *              stack_capacity, no value is embedded here.
 *   P-LED-04   power-on/default action placeholder = all-off (safe default).
 *   P-LED-08   policy table injection seam: led_policy_bind() with NULL =
 *              built-in default table; injected entries stay symbolic.
 *   UNK-LED-03 LED channel/pin ids unsourced -> LED_ID_UNKNOWN.
 *   UNK-LED-04 pattern definitions (blink period/duty/brightness) unsourced ->
 *              LED_PATTERN_UNKNOWN, which the policy maps to LED_ACTION_OFF.
 *              No pattern timing value exists anywhere in this slice.
 */

/* ---------- Events (input contract: SR-11 / REQ-SHR-13) ---------- */

typedef enum {
    LED_SRC_SYS = 0,
    LED_SRC_BAT,
    LED_SRC_CAM,
    LED_SRC_WIF,
    LED_SRC_AUD,
    LED_SRC_IMU,
    LED_SRC_USB,
    LED_SRC_COUNT
} led_src_t;

/* The 8 placeholder display states (REQ-LED-01). LED_STATE_NONE is the sentinel
 * for "the whole state this source holds" in CLEAR events; it is not a display
 * state and is not in the policy table. */
typedef enum {
    LED_STATE_NONE = 0,
    LED_STATE_POWER_ON,
    LED_STATE_READY,
    LED_STATE_CONNECTED,
    LED_STATE_PROVISIONING,
    LED_STATE_RECORDING,
    LED_STATE_CHARGING,
    LED_STATE_ERROR,
    LED_STATE_LOW_BATTERY,
    LED_STATE_COUNT
} led_state_t;

/* design.md §6.1 lists `level` as the third led_evt_t field without defining
 * its values. PoC reads it as assertion vs withdrawal of `state`; see the
 * design-gap note in the S3 report before treating this as settled. */
typedef enum {
    LED_LEVEL_ASSERT = 0,
    LED_LEVEL_CLEAR,
    LED_LEVEL_COUNT
} led_evt_level_t;

typedef struct {
    led_src_t source;      /* publishing module */
    led_state_t state;     /* asserted state, or state being withdrawn */
    led_evt_level_t level; /* assert or clear */
} led_evt_t;

/* ---------- Priority (A-10 baseline, assumption A-LED-01) ---------- */

typedef enum {
    LED_PRIO_POWER_ON = 0, /* A-10 does not rank power-on; lowest as boot default */
    LED_PRIO_READY,
    LED_PRIO_CONNECTED,
    LED_PRIO_PROVISIONING,
    LED_PRIO_RECORDING,
    LED_PRIO_CHARGING,
    LED_PRIO_ERROR,
    LED_PRIO_LOW_BATTERY, /* highest, per A-10 */
    LED_PRIO_COUNT
} led_priority_t;

/* ---------- Output action / pattern ---------- */

typedef enum {
    LED_ACTION_OFF = 0,
    LED_ACTION_ON,
    LED_ACTION_BLINK_PATTERN
} led_action_t;

typedef enum {
    LED_PATTERN_UNKNOWN = 0, /* UNK-LED-04: no pattern definition sourced */
    LED_PATTERN_ON,          /* steady on; carries no timing parameter */
    LED_PATTERN_BLINK,       /* timed blink; period/duty = UNK-LED-04 */
    LED_PATTERN_BREATHE,     /* PWM breathe; timing/brightness = UNK-LED-04 */
    LED_PATTERN_COUNT
} led_pattern_id_t;

typedef struct {
    led_action_t action;
    led_pattern_id_t pattern; /* meaningful only for LED_ACTION_BLINK_PATTERN */
} led_out_t;

typedef uint32_t led_id_t;
#define LED_ID_UNKNOWN ((led_id_t)0) /* UNK-LED-03: channel/pin assignment unsourced */

/* ---------- Policy table (led_policy.c) ---------- */

typedef struct {
    led_state_t state;
    const char *name;
    led_priority_t priority;
    led_pattern_id_t pattern;
} led_policy_entry_t;

/* P-LED-08 injection seam: caller-supplied policy table (state -> priority ->
 * pattern id). A NULL table wherever one is accepted selects the built-in
 * default table (all patterns UNKNOWN, every state outputs OFF). Entries carry
 * symbolic pattern ids only; no timing value belongs here (UNK-LED-04). */
typedef struct {
    const led_policy_entry_t *entries;
    size_t count;
} led_policy_tbl_t;

extern const led_policy_entry_t led_policy_table[];
extern const size_t led_policy_table_count;

const led_policy_entry_t *led_policy_for_state(led_state_t state);
/* Maps a state to its output; an UNKNOWN pattern always yields the safe OFF
 * action (design.md §6 failure table). */
led_out_t led_policy_out_for_state(led_state_t state);
/* P-LED-04 power-on/default action placeholder. */
led_out_t led_policy_default_out(void);

/* Table variants; `tbl == NULL` selects the default table. `valid` returns
 * COMMON_OK for the default table, COMMON_ERR_INVALID_ARG when a non-NULL table
 * has no entries or an entry with a non-display state, out-of-range priority
 * or pattern, or a duplicate state. */
common_status_t led_policy_tbl_valid(const led_policy_tbl_t *tbl);
const led_policy_entry_t *led_policy_tbl_entry(const led_policy_tbl_t *tbl, led_state_t state);
led_out_t led_policy_tbl_out_for_state(const led_policy_tbl_t *tbl, led_state_t state);

/* ---------- Sink abstraction (led_sink.c / led_sink_mock.c) ---------- */

typedef struct {
    /* Writes one output to hardware or a mock. Must not sleep, block or
     * allocate (LED-04). Only led_sink_write() calls this. */
    void (*set)(void *ctx, led_id_t id, led_out_t out);
} led_sink_ops_t;

typedef struct {
    uint64_t checks;
    uint64_t violations;
    uint64_t max_elapsed_ns;
} led_sink_guard_t;

common_status_t led_sink_ops_valid(const led_sink_ops_t *ops);

/* The single hardware write path. When `guard` is non-NULL and a clock source
 * is installed, the elapsed virtual time across the sink call is measured; any
 * elapsed time means the sink waited (blocking), which is a LED-04 violation
 * and returns COMMON_ERR_BLOCKED. Zero elapsed is the contract itself, not a
 * sourced timing budget. Only deterministic injected clocks make this check
 * meaningful. */
common_status_t led_sink_write(const led_sink_ops_t *ops, void *ctx, led_id_t id,
                               led_out_t out, led_sink_guard_t *guard);

typedef struct {
    led_id_t id;
    led_out_t out;
} led_sink_mock_rec_t;

typedef struct {
    led_sink_mock_rec_t *hist; /* caller-provided ring storage */
    size_t hist_cap;
    size_t hist_head;
    size_t hist_count;
    uint64_t set_calls;
    uint64_t dropped_records;
} led_sink_mock_t;

void led_sink_mock_init(led_sink_mock_t *mock, led_sink_mock_rec_t *storage, size_t cap);
const led_sink_ops_t *led_sink_mock_ops(void);
size_t led_sink_mock_count(const led_sink_mock_t *mock);
/* index 0 = oldest retained record; NULL when out of range. */
const led_sink_mock_rec_t *led_sink_mock_at(const led_sink_mock_t *mock, size_t index);

/* ---------- Arbitration state machine (led_sm.c) ---------- */

typedef struct {
    led_src_t source;
    led_state_t state;
    led_priority_t priority;
} led_sm_frame_t;

typedef enum {
    LED_SM_FLAG_PREEMPT = 1u << 0,
    LED_SM_FLAG_RESTORE = 1u << 1,
    LED_SM_FLAG_DEFAULT = 1u << 2
} led_sm_flag_t;

/* Module-local evt_log event ids. ARBITRATE encoding:
 *   arg0 = winner: (state << 16) | (priority << 8) | source; 0 = no active claim
 *   arg1 = (flags << 16) | (action << 8) | pattern
 * UNKNOWN: arg0 = (level << 8) | source, arg1 = state.
 * STALE_CLEAR: arg0 = (held_state << 8) | source, arg1 = withdrawn state.
 * STACK_OVERFLOW: arg0 = (state << 8) | source, arg1 = 1 when the new claim was
 * dropped, 0 when the lowest-priority frame was evicted to admit it. */
typedef enum {
    LED_EVT_ID_ARBITRATE = 1,
    LED_EVT_ID_UNKNOWN = 2,
    LED_EVT_ID_STALE_CLEAR = 3,
    LED_EVT_ID_STACK_OVERFLOW = 4,
    LED_EVT_ID_SINK_BLOCKED = 5,
    LED_EVT_ID_DEFAULT_APPLIED = 6
} led_log_event_t;

typedef struct {
    uint64_t events;
    uint64_t winner_changes;
    uint64_t no_change; /* accepted, winner unchanged (idempotent or shadowed) */
    uint64_t unknown_events;
    uint64_t stale_clears;
    uint64_t preempts;
    uint64_t restores;
    uint64_t stack_overflow;
    uint64_t ties;
    uint64_t sink_writes;
} led_sm_stats_t;

typedef struct {
    const led_sink_ops_t *sink;
    void *sink_ctx;
    led_id_t led_id;
    led_sink_guard_t *guard; /* optional LED-04 guard */
    evt_log_t *log;          /* optional structured log */
    const led_policy_tbl_t *policy; /* P-LED-08 seam; NULL = default table */
    led_sm_frame_t *stack;   /* caller storage; capacity = P-LED-03 config value */
    size_t stack_capacity;
    size_t depth;            /* frames[0] lowest precedence, frames[depth-1] winner */
    led_out_t applied;
    bool applied_valid;
    led_sm_stats_t stats;
} led_sm_t;

common_status_t led_sm_init(led_sm_t *sm, const led_sink_ops_t *sink, void *sink_ctx,
                            led_id_t led_id, led_sm_frame_t *stack_storage,
                            size_t stack_capacity, led_sink_guard_t *guard, evt_log_t *log);

/* P-LED-08 policy injection seam for one state machine. `tbl == NULL` restores
 * the built-in default table, so led_sm_init() followed by no bind is exactly
 * the default behaviour. Init-time only: once an event has resolved a winner
 * the applied output was computed under the previous table, so a later bind is
 * rejected with COMMON_ERR_INVALID_ARG and leaves the binding unchanged (a
 * malformed table is rejected the same way). */
common_status_t led_policy_bind(led_sm_t *sm, const led_policy_tbl_t *tbl);

/* Boot behaviour (REQ-LED-03): writes the P-LED-04 default output once. */
common_status_t led_sm_apply_default(led_sm_t *sm);

/* Consumes one event on the single consumer. Never blocks; performs at most one
 * sink write, and only when the resolved output actually changes.
 * Returns COMMON_OK on apply or no-op, COMMON_ERR_UNKNOWN_EVENT for an unknown
 * code (ignored + counted), COMMON_ERR_NOT_FOUND for a clear of a state the
 * source does not hold, COMMON_ERR_FULL when a claim was dropped at the
 * P-LED-03 stack capacity, COMMON_ERR_BLOCKED when the sink guard fired. */
common_status_t led_sm_post(led_sm_t *sm, const led_evt_t *evt);

const led_out_t *led_sm_current_out(const led_sm_t *sm);
size_t led_sm_stack_depth(const led_sm_t *sm);

#endif
