#include "aud_sm.h"

#include <string.h>

#include "../common/evt_log.h"

/* Recording state machine (WP-S3-AUD-04, design.md §4.1/§4.5/§4.7).
 *
 * Every codec transaction goes through hal_with_retry(): at most
 * 1 + retry_limit attempts (P-AUD-04, caller configuration). When the budget
 * is spent the machine enters ERROR, records the fault and publishes an ERROR
 * event; recovery is a new aud_sm_open() command, never an unbounded retry. */

aud_status_t aud_ops_valid(const aud_ops_t *ops)
{
    if (ops == NULL)
        return AUD_ERR_INVALID_ARG;
    if (ops->open == NULL || ops->close == NULL || ops->set_mute == NULL ||
        ops->set_gain_step == NULL || ops->start == NULL || ops->stop == NULL)
        return AUD_ERR_NOT_CONFIGURED;
    return AUD_OK;
}

static bool state_is_open(aud_state_t s)
{
    return s == AUD_STATE_READY || s == AUD_STATE_RECORDING || s == AUD_STATE_STOPPING;
}

static uint32_t evt_log_id(aud_evt_kind_t kind)
{
    switch (kind) {
    case AUD_EVT_KIND_STATE:
        return (uint32_t)AUD_EVT_ID_STATE;
    case AUD_EVT_KIND_MUTE:
        return (uint32_t)AUD_EVT_ID_MUTE;
    case AUD_EVT_KIND_CLOSED:
        return (uint32_t)AUD_EVT_ID_CLOSED;
    case AUD_EVT_KIND_ERROR:
        return (uint32_t)AUD_EVT_ID_ERROR;
    case AUD_EVT_KIND_NONE:
    case AUD_EVT_KIND_COUNT:
    default:
        return 0;
    }
}

/* Publishes one event to the optional callback and the optional evt_log; the
 * snapshot is taken after the reported change so observers see the result. */
static void emit_event(aud_sm_t *sm, aud_evt_kind_t kind, fault_code_t fault, uint32_t arg)
{
    aud_state_t st = atomic_load_explicit(&sm->state, memory_order_acquire);
    aud_evt_t evt;
    evt.kind = kind;
    evt.state = st;
    evt.muted = atomic_load_explicit(&sm->muted, memory_order_acquire);
    evt.closed = !state_is_open(st);
    evt.priority = AUD_PRIO_UNKNOWN; /* no source ranks audio events (design §4) */
    evt.fault = fault;
    evt.arg = arg;

    sm->stats.events++;
    if (sm->on_evt != NULL)
        sm->on_evt(sm->on_evt_ctx, &evt);
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_AUD, evt_log_id(kind), fault,
                           (uint32_t)st, arg);
}

static void apply_state(aud_sm_t *sm, aud_state_t next, fault_code_t fault)
{
    aud_state_t prev = atomic_load_explicit(&sm->state, memory_order_acquire);
    if (prev == next)
        return;

    atomic_store_explicit(&sm->state, next, memory_order_release);
    sm->stats.state_changes++;
    emit_event(sm, next == AUD_STATE_ERROR ? AUD_EVT_KIND_ERROR : AUD_EVT_KIND_STATE,
               fault, 0);
    bool closed_before = !state_is_open(prev);
    bool closed_after = !state_is_open(next);
    if (closed_before != closed_after)
        emit_event(sm, AUD_EVT_KIND_CLOSED, fault, closed_after ? 1u : 0u);
}

static void set_muted_flag(aud_sm_t *sm, bool value, fault_code_t fault)
{
    bool before = atomic_exchange_explicit(&sm->muted, value, memory_order_acq_rel);
    if (before == value)
        return;
    sm->stats.mute_changes++;
    emit_event(sm, AUD_EVT_KIND_MUTE, fault, value ? 1u : 0u);
}

static void enter_error(aud_sm_t *sm, fault_code_t fault)
{
    aud_state_t prev = atomic_load_explicit(&sm->state, memory_order_acquire);
    sm->last_fault = fault;
    if (prev != AUD_STATE_ERROR) {
        apply_state(sm, AUD_STATE_ERROR, fault);
        sm->stats.error_entries++;
    } else {
        /* Repeated failure while already in ERROR still reports the fault. */
        emit_event(sm, AUD_EVT_KIND_ERROR, fault, 0);
    }
    /* Fail-safe: an errored path stays muted. */
    set_muted_flag(sm, true, fault);
}

static void log_retry(aud_sm_t *sm, aud_hal_op_t op, uint32_t failed_attempt)
{
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_AUD, (uint32_t)AUD_EVT_ID_HAL_RETRY, FAULT_HAL,
                           (uint32_t)op, failed_attempt);
}

/* One codec attempt. The injection point (when registered) is checked first
 * so S4 can force a NACK on any operation without touching the mock. */
static bool hal_attempt(aud_sm_t *sm, aud_hal_op_t op, bool mute_arg,
                        aud_codec_step_t step_arg, fault_code_t *fault_out)
{
    fault_inject_point_t *point = sm->inject[op];
    fault_code_t injected = FAULT_NONE;
    if (point != NULL && fault_inject_check(point, &injected)) {
        *fault_out = injected;
        return false;
    }

    bool ok = false;
    switch (op) {
    case AUD_HAL_OP_OPEN:
        ok = sm->ops->open(sm->ops_ctx, &sm->codec_cfg);
        break;
    case AUD_HAL_OP_CLOSE:
        ok = sm->ops->close(sm->ops_ctx);
        break;
    case AUD_HAL_OP_SET_MUTE:
        ok = sm->ops->set_mute(sm->ops_ctx, mute_arg);
        break;
    case AUD_HAL_OP_SET_GAIN:
        ok = sm->ops->set_gain_step(sm->ops_ctx, step_arg);
        break;
    case AUD_HAL_OP_START:
        ok = sm->ops->start(sm->ops_ctx);
        break;
    case AUD_HAL_OP_STOP:
        ok = sm->ops->stop(sm->ops_ctx);
        break;
    case AUD_HAL_OP_COUNT:
    default:
        *fault_out = FAULT_INVALID_ARG;
        return false;
    }
    if (!ok)
        *fault_out = FAULT_HAL;
    return ok;
}

/* Bounded retry (P-AUD-04): attempts = 1 + retry_limit. init() guarantees
 * retry_limit != AUD_RETRY_UNSET, so the arithmetic cannot wrap. */
static bool hal_with_retry(aud_sm_t *sm, aud_hal_op_t op, bool mute_arg,
                           aud_codec_step_t step_arg, fault_code_t *fault_out)
{
    const uint32_t attempts = sm->retry_limit + 1u;
    for (uint32_t i = 0; i < attempts; ++i) {
        sm->stats.hal_calls++;
        fault_code_t fault = FAULT_NONE;
        if (hal_attempt(sm, op, mute_arg, step_arg, &fault))
            return true;
        sm->stats.hal_failures++;
        *fault_out = fault;
        if (i + 1u < attempts) {
            sm->stats.hal_retries++;
            log_retry(sm, op, i + 1u);
        }
    }
    return false;
}

aud_status_t aud_sm_init(aud_sm_t *sm, const aud_sm_cfg_t *cfg)
{
    if (sm == NULL || cfg == NULL)
        return AUD_ERR_INVALID_ARG;
    memset(sm, 0, sizeof(*sm));
    /* Keep a failed init safe to query: IDLE, mute gate closed, no ops bound
     * (commands then fail with AUD_ERR_NOT_CONFIGURED). */
    atomic_init(&sm->state, AUD_STATE_IDLE);
    atomic_init(&sm->muted, true); /* safe default: muted until opened/unmuted */

    aud_status_t ops_ok = aud_ops_valid(cfg->ops);
    if (ops_ok != AUD_OK)
        return ops_ok;
    if (cfg->retry_limit == AUD_RETRY_UNSET)
        return AUD_ERR_NOT_CONFIGURED; /* P-AUD-04 retry budget is caller-supplied */
    if (cfg->codec_cfg.params == NULL || cfg->codec_cfg.params_size == 0)
        return AUD_ERR_NOT_CONFIGURED; /* UNK-AUD-06/07 params are caller-supplied */

    sm->ops = cfg->ops;
    sm->ops_ctx = cfg->ops_ctx;
    sm->codec_cfg = cfg->codec_cfg;
    sm->retry_limit = cfg->retry_limit;
    sm->ring = cfg->ring;
    sm->gain_map = cfg->gain_map;
    sm->log = cfg->log;
    sm->on_evt = cfg->on_evt;
    sm->on_evt_ctx = cfg->on_evt_ctx;
    sm->last_fault = FAULT_NONE;

    if (cfg->inject_reg != NULL) {
        static const char *const names[AUD_HAL_OP_COUNT] = {
            AUD_INJECT_OPEN, AUD_INJECT_CLOSE, AUD_INJECT_MUTE,
            AUD_INJECT_GAIN, AUD_INJECT_START, AUD_INJECT_STOP
        };
        for (size_t i = 0; i < (size_t)AUD_HAL_OP_COUNT; ++i)
            sm->inject[i] = fault_inject_register(cfg->inject_reg, names[i]);
    }
    return AUD_OK;
}

aud_status_t aud_sm_open(aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    aud_state_t st = atomic_load_explicit(&sm->state, memory_order_acquire);
    if (st != AUD_STATE_IDLE && st != AUD_STATE_ERROR) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_OPEN, false, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    /* READY is muted: apply the safe gate before reporting READY. */
    if (!hal_with_retry(sm, AUD_HAL_OP_SET_MUTE, true, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    apply_state(sm, AUD_STATE_READY, FAULT_NONE);
    set_muted_flag(sm, true, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_close(aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    if (atomic_load_explicit(&sm->state, memory_order_acquire) != AUD_STATE_READY) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_CLOSE, false, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    apply_state(sm, AUD_STATE_IDLE, FAULT_NONE);
    set_muted_flag(sm, true, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_start(aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    if (atomic_load_explicit(&sm->state, memory_order_acquire) != AUD_STATE_READY) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_START, false, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    apply_state(sm, AUD_STATE_RECORDING, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_stop(aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    if (atomic_load_explicit(&sm->state, memory_order_acquire) != AUD_STATE_RECORDING) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_STOP, false, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    apply_state(sm, AUD_STATE_STOPPING, FAULT_NONE);
    if (sm->ring == NULL || aud_ring_count(sm->ring) == 0)
        apply_state(sm, AUD_STATE_READY, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_stop_finish(aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    if (atomic_load_explicit(&sm->state, memory_order_acquire) != AUD_STATE_STOPPING) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }
    if (sm->ring != NULL && aud_ring_count(sm->ring) > 0)
        return AUD_ERR_BUSY;
    apply_state(sm, AUD_STATE_READY, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_set_mute(aud_sm_t *sm, bool muted)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    aud_state_t st = atomic_load_explicit(&sm->state, memory_order_acquire);
    if (!state_is_open(st)) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }
    if (atomic_load_explicit(&sm->muted, memory_order_acquire) == muted)
        return AUD_OK; /* idempotent: no HAL traffic */

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_SET_MUTE, muted, AUD_CODEC_STEP_UNKNOWN, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    set_muted_flag(sm, muted, FAULT_NONE);
    return AUD_OK;
}

aud_status_t aud_sm_apply_gain(aud_sm_t *sm, aud_gain_tier_t tier,
                               aud_gain_result_t *result_out)
{
    if (sm == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    aud_state_t st = atomic_load_explicit(&sm->state, memory_order_acquire);
    if (!state_is_open(st)) {
        sm->stats.rejected++;
        return AUD_ERR_STATE;
    }
    if (sm->gain_map == NULL)
        return AUD_ERR_NOT_CONFIGURED;

    aud_gain_result_t result;
    aud_status_t looked = aud_gain_map_lookup(sm->gain_map, tier, &result);
    if (looked != AUD_OK)
        return looked; /* AUD_ERR_NOT_CONFIGURED (UNK-AUD-05) or INVALID_ARG */

    fault_code_t fault = FAULT_NONE;
    if (!hal_with_retry(sm, AUD_HAL_OP_SET_GAIN, false, result.codec_step, &fault)) {
        enter_error(sm, fault);
        return AUD_ERR_HAL;
    }
    sm->last_fault = FAULT_NONE;
    if (result_out != NULL)
        *result_out = result;
    return AUD_OK;
}

aud_status_t aud_sm_pull(aud_sm_t *sm, void *elem_out)
{
    if (sm == NULL || elem_out == NULL)
        return AUD_ERR_INVALID_ARG;
    if (sm->ops == NULL)
        return AUD_ERR_NOT_CONFIGURED; /* init() failed or never ran */
    aud_state_t st = atomic_load_explicit(&sm->state, memory_order_acquire);
    if (st != AUD_STATE_RECORDING && st != AUD_STATE_STOPPING)
        return AUD_ERR_STATE;
    if (sm->ring == NULL)
        return AUD_ERR_NOT_CONFIGURED;

    aud_status_t popped = aud_ring_pop(sm->ring, elem_out);
    if (popped != AUD_OK)
        return popped;

    /* Mute gate read as a single atomic flag so a concurrent set_mute cannot
     * yield a mixed decision (design.md §4 failure table). */
    if (atomic_load_explicit(&sm->muted, memory_order_acquire))
        return AUD_ERR_MUTED;

    if (sm->ops->aec_hook != NULL)
        sm->ops->aec_hook(sm->ops_ctx, elem_out, sm->ring->elem_size);
    return AUD_OK;
}

aud_state_t aud_sm_state(const aud_sm_t *sm)
{
    if (sm == NULL)
        return AUD_STATE_ERROR; /* invalid handle: report the closed state */
    return atomic_load_explicit(&sm->state, memory_order_acquire);
}

bool aud_sm_is_muted(const aud_sm_t *sm)
{
    if (sm == NULL)
        return true;
    return atomic_load_explicit(&sm->muted, memory_order_acquire);
}

bool aud_sm_is_closed(const aud_sm_t *sm)
{
    return !state_is_open(aud_sm_state(sm));
}

fault_code_t aud_sm_last_fault(const aud_sm_t *sm)
{
    if (sm == NULL)
        return FAULT_INVALID_ARG;
    return sm->last_fault;
}

aud_sm_stats_t aud_sm_stats(const aud_sm_t *sm)
{
    aud_sm_stats_t zero;
    memset(&zero, 0, sizeof(zero));
    if (sm == NULL)
        return zero;
    return sm->stats;
}

const char *aud_state_name(aud_state_t state)
{
    switch (state) {
    case AUD_STATE_IDLE:
        return "IDLE";
    case AUD_STATE_READY:
        return "READY";
    case AUD_STATE_RECORDING:
        return "RECORDING";
    case AUD_STATE_STOPPING:
        return "STOPPING";
    case AUD_STATE_ERROR:
        return "ERROR";
    case AUD_STATE_COUNT:
    default:
        return COMMON_UNKNOWN_TAG;
    }
}
