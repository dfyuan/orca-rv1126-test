#include "bat_types.h"

#include <string.h>

/* Thermal level evaluation (BAT-03, SR-10, UNK-BAT-06).
 *
 * Thresholds are injected; with none supplied the level stays UNKNOWN and no
 * judgement is published. A missing reading yields UNKNOWN rather than NORMAL
 * (design §9.5). UNKNOWN is a safe-state transition and is never debounced. */

static void log_emit(bat_thermal_t *t, uint32_t event_id, fault_code_t fault,
                     uint32_t a0, uint32_t a1)
{
    if (t->log != NULL)
        (void)evt_log_emit(t->log, EVT_MOD_BAT, event_id, fault, a0, a1);
}

static void thermal_transition(bat_thermal_t *t, bat_thermal_level_t level, fault_code_t fault)
{
    if (t->level == level)
        return;
    t->level = level;
    t->stats.level_changes++;
    t->pending_valid = false;
    t->pending_count = 0u;
    log_emit(t, BAT_LOG_THERMAL_LEVEL, fault, (uint32_t)level, 0u);
    if (t->pub != NULL)
        (void)bat_evt_pub_publish(t->pub, BAT_EVT_THERMAL_LEVEL, (uint32_t)level, 0u);
}

static void clear_pending(bat_thermal_t *t)
{
    t->pending_valid = false;
    t->pending_count = 0u;
}

bat_status_t bat_thermal_init(bat_thermal_t *t, const bat_thermal_thresholds_t *thresholds,
                              bat_evt_pub_t *pub, evt_log_t *log)
{
    if (t == NULL)
        return BAT_ERR_INVALID_ARG;
    memset(t, 0, sizeof(*t));
    if (thresholds != NULL && thresholds->warn >= thresholds->critical)
        return BAT_ERR_INVALID_ARG;

    t->thresholds = thresholds;
    t->pub = pub;
    t->log = log;
    t->level = BAT_THERMAL_UNKNOWN;
    if (thresholds == NULL)
        log_emit(t, BAT_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED,
                 (uint32_t)BAT_CFG_THERMAL_THRESHOLDS, 0u);
    return BAT_OK;
}

bat_status_t bat_thermal_update(bat_thermal_t *t, bool reading_valid, int32_t reading)
{
    if (t == NULL)
        return BAT_ERR_INVALID_ARG;
    t->stats.updates++;

    if (t->thresholds == NULL) {
        t->stats.unconfigured++;
        clear_pending(t);
        thermal_transition(t, BAT_THERMAL_UNKNOWN, FAULT_NOT_CONFIGURED);
        return BAT_ERR_NOT_CONFIGURED;
    }

    if (!reading_valid) {
        t->stats.missing_readings++;
        clear_pending(t);
        thermal_transition(t, BAT_THERMAL_UNKNOWN, FAULT_HAL);
        return BAT_ERR_SENSOR;
    }

    bat_thermal_level_t target;
    if (reading >= t->thresholds->critical)
        target = BAT_THERMAL_CRITICAL;
    else if (reading >= t->thresholds->warn)
        target = BAT_THERMAL_WARN;
    else
        target = BAT_THERMAL_NORMAL;

    if (t->thresholds->debounce_samples == 0u) {
        if (t->level != target)
            t->stats.transitions_without_debounce++;
        thermal_transition(t, target, FAULT_NONE);
        return BAT_OK;
    }

    if (t->level == target) {
        clear_pending(t);
        return BAT_OK;
    }
    if (t->pending_valid && t->pending_level == target)
        t->pending_count++;
    else {
        t->pending_valid = true;
        t->pending_level = target;
        t->pending_count = 1u;
    }
    if (t->pending_count >= t->thresholds->debounce_samples)
        thermal_transition(t, target, FAULT_NONE);
    else
        t->stats.debounce_holds++;
    return BAT_OK;
}

bat_thermal_level_t bat_thermal_current_level(const bat_thermal_t *t)
{
    return (t != NULL) ? t->level : BAT_THERMAL_UNKNOWN;
}
