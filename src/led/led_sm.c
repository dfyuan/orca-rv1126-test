#include "led_types.h"

#include <string.h>

/* Single-consumer arbitration state machine (REQ-LED-02/03/05, SR-11).
 *
 * The stack holds every active claim, sorted by ascending precedence, so the
 * winner is always stack[depth - 1]. A higher claim simply lands on top
 * (preemption); removing the top exposes the previous claim again (restore).
 * Inputs are events only: nothing here reads another module's state. */

static bool state_is_display(led_state_t state)
{
    return (unsigned)state > (unsigned)LED_STATE_NONE && (unsigned)state < (unsigned)LED_STATE_COUNT;
}

static bool out_equal(led_out_t a, led_out_t b)
{
    return a.action == b.action && a.pattern == b.pattern;
}

/* Higher priority wins. Equal priority can only come from two sources asserting
 * the same state; the fixed source enum order breaks the tie deterministically. */
static bool outranks(led_src_t src_a, led_priority_t prio_a, led_src_t src_b, led_priority_t prio_b)
{
    if (prio_a != prio_b)
        return prio_a > prio_b;
    return src_a < src_b;
}

static void log_emit(led_sm_t *sm, uint32_t event_id, fault_code_t fault, uint32_t a0, uint32_t a1)
{
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_LED, event_id, fault, a0, a1);
}

static uint32_t pack_winner(const led_sm_frame_t *frame)
{
    if (frame == NULL)
        return 0; /* no active claim */
    return ((uint32_t)frame->state << 16) | ((uint32_t)frame->priority << 8) | (uint32_t)frame->source;
}

static uint32_t pack_out(uint32_t flags, led_out_t out)
{
    return (flags << 16) | ((uint32_t)out.action << 8) | (uint32_t)out.pattern;
}

static int find_source(const led_sm_t *sm, led_src_t src)
{
    for (size_t i = 0; i < sm->depth; ++i) {
        if (sm->stack[i].source == src)
            return (int)i;
    }
    return -1;
}

static void remove_at(led_sm_t *sm, size_t index)
{
    if (index + 1 < sm->depth) {
        memmove(&sm->stack[index], &sm->stack[index + 1],
                (sm->depth - index - 1) * sizeof(sm->stack[0]));
    }
    sm->depth--;
}

/* Inserts a claim keeping ascending precedence. Returns false when the claim was
 * dropped because the stack was at capacity (P-LED-03) and did not outrank the
 * lowest frame; a higher claim evicts the lowest frame to make room. */
static bool insert_claim(led_sm_t *sm, led_sm_frame_t frame)
{
    uint32_t log_a0 = ((uint32_t)frame.state << 8) | (uint32_t)frame.source;
    if (sm->depth >= sm->stack_capacity) {
        sm->stats.stack_overflow++;
        if (!outranks(frame.source, frame.priority, sm->stack[0].source, sm->stack[0].priority)) {
            log_emit(sm, LED_EVT_ID_STACK_OVERFLOW, FAULT_OVERFLOW, log_a0, 1);
            return false;
        }
        remove_at(sm, 0);
        log_emit(sm, LED_EVT_ID_STACK_OVERFLOW, FAULT_OVERFLOW, log_a0, 0);
    }

    size_t pos = 0;
    while (pos < sm->depth &&
           outranks(frame.source, frame.priority, sm->stack[pos].source, sm->stack[pos].priority)) {
        pos++;
    }
    if (pos < sm->depth) {
        memmove(&sm->stack[pos + 1], &sm->stack[pos], (sm->depth - pos) * sizeof(sm->stack[0]));
    }
    sm->stack[pos] = frame;
    sm->depth++;
    return true;
}

common_status_t led_sm_init(led_sm_t *sm, const led_sink_ops_t *sink, void *sink_ctx,
                            led_id_t led_id, led_sm_frame_t *stack_storage,
                            size_t stack_capacity, led_sink_guard_t *guard, evt_log_t *log)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(sm, 0, sizeof(*sm));
    if (stack_storage == NULL || stack_capacity == 0)
        return COMMON_ERR_INVALID_ARG;
    common_status_t valid = led_sink_ops_valid(sink);
    if (valid != COMMON_OK)
        return valid;

    sm->sink = sink;
    sm->sink_ctx = sink_ctx;
    sm->led_id = led_id;
    sm->guard = guard;
    sm->log = log;
    sm->stack = stack_storage;
    sm->stack_capacity = stack_capacity;
    return COMMON_OK;
}

common_status_t led_policy_bind(led_sm_t *sm, const led_policy_tbl_t *tbl)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    /* Rebinding after a winner was resolved would leave the applied output
     * computed under the previous table until some later winner change. */
    if (sm->stats.winner_changes != 0)
        return COMMON_ERR_INVALID_ARG;
    common_status_t valid = led_policy_tbl_valid(tbl);
    if (valid != COMMON_OK)
        return valid;
    sm->policy = tbl; /* NULL restores the default table */
    return COMMON_OK;
}

common_status_t led_sm_apply_default(led_sm_t *sm)
{
    if (sm == NULL || sm->sink == NULL)
        return COMMON_ERR_INVALID_ARG;

    led_out_t out = led_policy_default_out(); /* P-LED-04 */
    common_status_t st = led_sink_write(sm->sink, sm->sink_ctx, sm->led_id, out, sm->guard);
    sm->applied = out;
    sm->applied_valid = true;
    sm->stats.sink_writes++;
    log_emit(sm, LED_EVT_ID_DEFAULT_APPLIED, (st == COMMON_OK) ? FAULT_NONE : FAULT_BLOCKED, 0,
             pack_out(0, out));
    return st;
}

common_status_t led_sm_post(led_sm_t *sm, const led_evt_t *evt)
{
    if (sm == NULL || evt == NULL || sm->stack == NULL || sm->stack_capacity == 0 || sm->sink == NULL)
        return COMMON_ERR_INVALID_ARG;

    sm->stats.events++;

    bool level_ok = (unsigned)evt->level < (unsigned)LED_LEVEL_COUNT;
    bool src_ok = (unsigned)evt->source < (unsigned)LED_SRC_COUNT;
    bool state_ok = false;
    if (level_ok) {
        if (evt->level == LED_LEVEL_ASSERT)
            state_ok = state_is_display(evt->state);
        else
            state_ok = evt->state == LED_STATE_NONE || state_is_display(evt->state);
    }
    if (!level_ok || !src_ok || !state_ok) {
        sm->stats.unknown_events++;
        log_emit(sm, LED_EVT_ID_UNKNOWN, FAULT_UNKNOWN_EVENT,
                 ((uint32_t)evt->level << 8) | (uint32_t)evt->source, (uint32_t)evt->state);
        return COMMON_ERR_UNKNOWN_EVENT;
    }

    bool had_old = sm->depth > 0;
    led_sm_frame_t old_top;
    if (had_old)
        old_top = sm->stack[sm->depth - 1];

    int idx = find_source(sm, evt->source);
    bool dropped = false;

    if (evt->level == LED_LEVEL_ASSERT) {
        if (idx >= 0 && sm->stack[idx].state == evt->state) {
            sm->stats.no_change++; /* repeated claim: idempotent */
            return COMMON_OK;
        }
        const led_policy_entry_t *entry = led_policy_tbl_entry(sm->policy, evt->state);
        if (entry == NULL) {
            /* state_is_display() passed, so the active table (default or
             * injected) has no entry for this state. */
            sm->stats.unknown_events++;
            log_emit(sm, LED_EVT_ID_UNKNOWN, FAULT_NOT_CONFIGURED,
                     ((uint32_t)evt->level << 8) | (uint32_t)evt->source, (uint32_t)evt->state);
            return COMMON_ERR_NOT_CONFIGURED;
        }
        if (idx >= 0)
            remove_at(sm, (size_t)idx);

        for (size_t i = 0; i < sm->depth; ++i) {
            if (sm->stack[i].priority == entry->priority) {
                sm->stats.ties++;
                break;
            }
        }
        led_sm_frame_t frame = { evt->source, evt->state, entry->priority };
        dropped = !insert_claim(sm, frame);
    } else { /* LED_LEVEL_CLEAR */
        if (idx < 0) {
            sm->stats.no_change++; /* nothing held: idempotent clear */
            return COMMON_OK;
        }
        led_state_t held = sm->stack[idx].state;
        if (evt->state != LED_STATE_NONE && evt->state != held) {
            sm->stats.stale_clears++;
            log_emit(sm, LED_EVT_ID_STALE_CLEAR, FAULT_STALE,
                     ((uint32_t)held << 8) | (uint32_t)evt->source, (uint32_t)evt->state);
            return COMMON_ERR_NOT_FOUND;
        }
        remove_at(sm, (size_t)idx);
    }

    bool has_new = sm->depth > 0;
    led_sm_frame_t new_top;
    if (has_new)
        new_top = sm->stack[sm->depth - 1];

    common_status_t result = dropped ? COMMON_ERR_FULL : COMMON_OK;

    if (had_old == has_new && (!had_old || (old_top.source == new_top.source && old_top.state == new_top.state))) {
        /* Winner unchanged: only shadowed frames moved. */
        sm->stats.no_change++;
        return result;
    }

    uint32_t flags = 0;
    if (has_new) {
        if (had_old && new_top.priority > old_top.priority) {
            sm->stats.preempts++;
            flags |= LED_SM_FLAG_PREEMPT;
        } else if (had_old && new_top.priority < old_top.priority) {
            sm->stats.restores++;
            flags |= LED_SM_FLAG_RESTORE;
        }
        /* Equal priority with a different winner is tie-break movement. */
    } else {
        sm->stats.restores++;
        flags |= LED_SM_FLAG_RESTORE | LED_SM_FLAG_DEFAULT;
    }

    led_out_t new_out = has_new ? led_policy_tbl_out_for_state(sm->policy, new_top.state)
                                : led_policy_default_out();
    sm->stats.winner_changes++;
    log_emit(sm, LED_EVT_ID_ARBITRATE, FAULT_NONE, pack_winner(has_new ? &new_top : NULL),
             pack_out(flags, new_out));

    /* Single write path; skip the write when the resolved output is unchanged
     * (all patterns are UNK-LED-04 today, so many winner changes stay OFF). */
    if (!sm->applied_valid || !out_equal(sm->applied, new_out)) {
        common_status_t st = led_sink_write(sm->sink, sm->sink_ctx, sm->led_id, new_out, sm->guard);
        sm->applied = new_out;
        sm->applied_valid = true;
        sm->stats.sink_writes++;
        if (st != COMMON_OK) {
            log_emit(sm, LED_EVT_ID_SINK_BLOCKED, FAULT_BLOCKED,
                     pack_winner(has_new ? &new_top : NULL), pack_out(flags, new_out));
            result = st;
        }
    }
    return result;
}

const led_out_t *led_sm_current_out(const led_sm_t *sm)
{
    if (sm == NULL || !sm->applied_valid)
        return NULL;
    return &sm->applied;
}

size_t led_sm_stack_depth(const led_sm_t *sm)
{
    if (sm == NULL)
        return 0;
    return sm->depth;
}
