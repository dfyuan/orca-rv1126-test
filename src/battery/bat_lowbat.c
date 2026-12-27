#include "bat_types.h"

#include <string.h>

/* Low-battery state machine and shutdown order (BAT-03, BAT-04, BAT-05,
 * REQ-SHR-09/11, SR-09).
 *
 * Low-battery levels escalate OK -> WARN (broadcast) -> SHUTDOWN (forced,
 * terminal). Thresholds are injected; with none supplied the level stays
 * UNKNOWN and no action is taken. Entering SHUTDOWN starts the shutdown
 * sequence, which walks the fixed REQ-BAT-05 order
 *   flush business -> WiFi off -> peripherals off -> power off
 * one step attempt per poll. A step that does not finish is skipped after the
 * P-BAT-03 timeout and recorded so the sequence cannot hang (design §9.5). */

static void log_emit(bat_lowbat_t *l, uint32_t event_id, fault_code_t fault,
                     uint32_t a0, uint32_t a1)
{
    if (l->log != NULL)
        (void)evt_log_emit(l->log, EVT_MOD_BAT, event_id, fault, a0, a1);
}

/* ---------- Shutdown sequence ---------- */

static void seq_log_emit(bat_shutdown_seq_t *seq, uint32_t event_id, fault_code_t fault,
                         uint32_t a0, uint32_t a1)
{
    if (seq->log != NULL)
        (void)evt_log_emit(seq->log, EVT_MOD_BAT, event_id, fault, a0, a1);
}

static void seq_publish_step(const bat_shutdown_seq_t *seq, bat_shutdown_step_t step,
                             bat_shutdown_step_result_t result)
{
    if (seq->pub != NULL)
        (void)bat_evt_pub_publish(seq->pub, BAT_EVT_SHUTDOWN_STEP, (uint32_t)step,
                                  (uint32_t)result);
}

static void seq_record(bat_shutdown_seq_t *seq, bat_shutdown_step_result_t result)
{
    fault_code_t fault = FAULT_NONE;
    if (result == BAT_STEP_TIMEOUT)
        fault = FAULT_TIMEOUT;
    else if (result != BAT_STEP_DONE)
        fault = FAULT_NOT_CONFIGURED;
    seq_log_emit(seq, BAT_LOG_SHUTDOWN_STEP, fault, (uint32_t)seq->current, (uint32_t)result);
    seq_publish_step(seq, seq->current, result);
}

static void seq_advance(bat_shutdown_seq_t *seq)
{
    seq->attempt_made = false;
    seq->step_started_ns = BAT_SHUTDOWN_TIMEOUT_UNSET;
    if ((uint32_t)seq->current + 1u >= (uint32_t)BAT_SHUTDOWN_STEP_COUNT) {
        seq->active = false;
        seq->done = true;
        seq->stats.finished++;
        return;
    }
    seq->current = (bat_shutdown_step_t)((uint32_t)seq->current + 1u);
}

bat_status_t bat_shutdown_seq_init(bat_shutdown_seq_t *seq, const bat_shutdown_ops_t *ops,
                                   void *ops_ctx, bat_evt_pub_t *pub, evt_log_t *log,
                                   const bat_shutdown_cfg_t *cfg)
{
    if (seq == NULL)
        return BAT_ERR_INVALID_ARG;
    memset(seq, 0, sizeof(*seq));
    if (ops == NULL || ops->run == NULL)
        return BAT_ERR_INVALID_ARG;

    if (cfg != NULL) {
        if (cfg->timeout_known) {
            if (cfg->timeout_ns == BAT_SHUTDOWN_TIMEOUT_UNSET)
                return BAT_ERR_INVALID_ARG;
        } else if (cfg->timeout_ns != BAT_SHUTDOWN_TIMEOUT_UNSET) {
            return BAT_ERR_INVALID_ARG;
        }
        seq->timeout_known = cfg->timeout_known;
        seq->timeout_ns = cfg->timeout_ns;
    }

    seq->ops = ops;
    seq->ops_ctx = ops_ctx;
    seq->pub = pub;
    seq->log = log;
    seq->current = BAT_SHUTDOWN_STEP_FLUSH_BUSINESS;
    seq->step_started_ns = BAT_SHUTDOWN_TIMEOUT_UNSET;
    if (!seq->timeout_known)
        seq_log_emit(seq, BAT_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED,
                     (uint32_t)BAT_CFG_SHUTDOWN_TIMEOUT, 0u);
    return BAT_OK;
}

bat_status_t bat_shutdown_seq_start(bat_shutdown_seq_t *seq)
{
    if (seq == NULL || seq->ops == NULL || seq->ops->run == NULL)
        return BAT_ERR_INVALID_ARG;
    if (seq->active || seq->done)
        return BAT_OK; /* idempotent: already running or already powered off */

    seq->active = true;
    seq->done = false;
    seq->current = BAT_SHUTDOWN_STEP_FLUSH_BUSINESS;
    seq->attempt_made = false;
    seq->step_started_ns = BAT_SHUTDOWN_TIMEOUT_UNSET;
    seq->stats.started++;
    return BAT_OK;
}

bat_status_t bat_shutdown_seq_poll(bat_shutdown_seq_t *seq)
{
    if (seq == NULL || seq->ops == NULL || seq->ops->run == NULL)
        return BAT_ERR_INVALID_ARG;
    if (!seq->active)
        return BAT_OK;
    seq->stats.polls++;

    if (seq->ops->run(seq->ops_ctx, seq->current)) {
        seq->stats.steps_done++;
        seq_record(seq, BAT_STEP_DONE);
        seq_advance(seq);
        return BAT_OK;
    }

    if (!seq->timeout_known) {
        /* No sourced timeout: the sequence cannot wait. One attempt per step,
         * recorded, then continue so POWER_OFF is still reached. */
        seq->stats.steps_abandoned_unconfigured++;
        seq_record(seq, BAT_STEP_ABANDONED_UNCONFIGURED);
        seq_advance(seq);
        return BAT_ERR_NOT_CONFIGURED;
    }

    if (!mono_clock_source_installed()) {
        /* Without the injected time base the timeout cannot be measured. */
        seq->stats.steps_abandoned_no_clock++;
        seq_record(seq, BAT_STEP_ABANDONED_NO_CLOCK);
        seq_advance(seq);
        return BAT_ERR_NOT_CONFIGURED;
    }

    if (!seq->attempt_made) {
        seq->attempt_made = true;
        seq->step_started_ns = mono_clock_ns();
        return BAT_ERR_BLOCKED;
    }

    uint64_t now = mono_clock_ns();
    if (now >= seq->step_started_ns && now - seq->step_started_ns >= seq->timeout_ns) {
        seq->stats.steps_timeout++;
        seq_record(seq, BAT_STEP_TIMEOUT);
        seq_advance(seq);
        return BAT_ERR_TIMEOUT;
    }
    return BAT_ERR_BLOCKED;
}

bool bat_shutdown_seq_active(const bat_shutdown_seq_t *seq)
{
    return (seq != NULL) && seq->active;
}

bool bat_shutdown_seq_done(const bat_shutdown_seq_t *seq)
{
    return (seq != NULL) && seq->done;
}

bat_shutdown_step_t bat_shutdown_seq_current(const bat_shutdown_seq_t *seq)
{
    return (seq != NULL) ? seq->current : BAT_SHUTDOWN_STEP_COUNT;
}

/* ---------- Low-battery state machine ---------- */

static bat_lowbat_level_t evaluate(const bat_lowbat_thresholds_t *th, uint8_t percent)
{
    if (percent <= th->shutdown_percent)
        return BAT_LOWBAT_SHUTDOWN;
    if (percent <= th->warn_percent)
        return BAT_LOWBAT_WARN;
    return BAT_LOWBAT_OK;
}

static void lowbat_transition(bat_lowbat_t *l, bat_lowbat_level_t level, uint32_t percent_arg,
                              fault_code_t fault)
{
    if (l->level == level)
        return;
    l->level = level;
    l->stats.level_changes++;
    l->pending_valid = false;
    l->pending_count = 0u;
    log_emit(l, BAT_LOG_LOWBAT_LEVEL, fault, (uint32_t)level, percent_arg);
    if (l->pub != NULL)
        (void)bat_evt_pub_publish(l->pub, BAT_EVT_LOWBAT_LEVEL, (uint32_t)level, percent_arg);

    if (level == BAT_LOWBAT_SHUTDOWN) {
        l->stats.shutdowns++;
        l->shutdown_latched = true;
        if (l->shutdown != NULL)
            (void)bat_shutdown_seq_start(l->shutdown);
    } else if (level == BAT_LOWBAT_WARN) {
        l->stats.warns++;
    }
}

bat_status_t bat_lowbat_init(bat_lowbat_t *l, const bat_lowbat_thresholds_t *thresholds,
                             bat_shutdown_seq_t *shutdown, bat_evt_pub_t *pub, evt_log_t *log)
{
    if (l == NULL)
        return BAT_ERR_INVALID_ARG;
    memset(l, 0, sizeof(*l));
    if (thresholds != NULL) {
        if ((uint32_t)thresholds->warn_percent > BAT_PERCENT_MAX ||
            (uint32_t)thresholds->shutdown_percent > BAT_PERCENT_MAX ||
            thresholds->shutdown_percent >= thresholds->warn_percent)
            return BAT_ERR_INVALID_ARG;
    }

    l->thresholds = thresholds;
    l->shutdown = shutdown;
    l->pub = pub;
    l->log = log;
    l->level = BAT_LOWBAT_UNKNOWN;
    if (thresholds == NULL)
        log_emit(l, BAT_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED,
                 (uint32_t)BAT_CFG_LOWBAT_THRESHOLDS, 0u);
    return BAT_OK;
}

bat_status_t bat_lowbat_update(bat_lowbat_t *l, bool percent_valid, uint8_t percent)
{
    if (l == NULL)
        return BAT_ERR_INVALID_ARG;
    l->stats.inputs++;

    if (l->shutdown_latched) {
        /* SHUTDOWN is terminal: recovery of the percentage does not resume. */
        if (percent_valid && l->thresholds != NULL &&
            evaluate(l->thresholds, percent) != BAT_LOWBAT_SHUTDOWN)
            l->stats.latch_holds++;
        return BAT_OK;
    }

    if (l->thresholds == NULL) {
        l->stats.unconfigured++;
        l->pending_valid = false;
        l->pending_count = 0u;
        lowbat_transition(l, BAT_LOWBAT_UNKNOWN, BAT_PERCENT_UNKNOWN, FAULT_NOT_CONFIGURED);
        return BAT_ERR_NOT_CONFIGURED;
    }

    if (!percent_valid) {
        /* BAT-10: an untrusted gauge result degrades protection to "cannot judge". */
        l->stats.untrusted++;
        l->pending_valid = false;
        l->pending_count = 0u;
        lowbat_transition(l, BAT_LOWBAT_UNKNOWN, BAT_PERCENT_UNKNOWN, FAULT_HAL);
        return BAT_ERR_GAUGE;
    }

    if ((uint32_t)percent > BAT_PERCENT_MAX)
        return BAT_ERR_INVALID_ARG;

    bat_lowbat_level_t target = evaluate(l->thresholds, percent);
    if (l->thresholds->debounce_samples == 0u) {
        if (l->level != target)
            l->stats.transitions_without_debounce++;
        lowbat_transition(l, target, (uint32_t)percent, FAULT_NONE);
        return BAT_OK;
    }

    if (l->level == target) {
        l->pending_valid = false;
        l->pending_count = 0u;
        return BAT_OK;
    }
    if (l->pending_valid && l->pending_level == target)
        l->pending_count++;
    else {
        l->pending_valid = true;
        l->pending_level = target;
        l->pending_count = 1u;
    }
    if (l->pending_count >= l->thresholds->debounce_samples)
        lowbat_transition(l, target, (uint32_t)percent, FAULT_NONE);
    else
        l->stats.debounce_holds++;
    return BAT_OK;
}

bat_lowbat_level_t bat_lowbat_current_level(const bat_lowbat_t *l)
{
    return (l != NULL) ? l->level : BAT_LOWBAT_UNKNOWN;
}
