#include "usb_types.h"

#include "../common/mono_clock.h"

#include <string.h>

/* VBUS attach/detach state machine (WP-S3-USB-01, REQ-USB-04/06, SR-08).
 *
 * Single-threaded, allocation-free, time fully injected: the caller passes the
 * sample timestamp and the debounce window (P-USB-02). No window, threshold or
 * timeout value exists in this file. The machine only reports presence to BAT
 * through usb_power_if_report(); it makes no charging or switching decision. */

static void log_emit(usb_vbus_sm_t *sm, uint32_t event_id, fault_code_t fault, uint32_t a0,
                     uint32_t a1)
{
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_USB, event_id, fault, a0, a1);
}

static uint32_t pack_sample(bool present, usb_type_hint_t hint)
{
    return ((uint32_t)(present ? 1u : 0u) << 8) | (uint32_t)hint;
}

static fault_code_t report_fault(common_status_t st)
{
    if (st == COMMON_ERR_NOT_CONFIGURED)
        return FAULT_NOT_CONFIGURED;
    if (st == COMMON_ERR_FULL)
        return FAULT_OVERFLOW;
    return FAULT_HAL;
}

/* One delivery attempt through the one-way port. On any non-OK answer the
 * payload stays in the single pending slot (latest confirmed presence wins, so
 * BAT's idempotent view of presence is never reordered by a stale backlog). */
static common_status_t attempt_report(usb_vbus_sm_t *sm, bool present, usb_type_hint_t hint)
{
    usb_power_report_t report = {
        .source = POWER_EVT_SRC_USB,
        .present = present,
        .type_hint = (uint32_t)hint,
    };
    sm->report_attempts++;
    sm->stats.report_attempts++;

    common_status_t st = usb_power_if_report(sm->power, &report);
    if (st == COMMON_OK) {
        sm->report_pending = false;
        sm->stats.reports_accepted++;
        log_emit(sm, USB_EVT_ID_REPORT_ACCEPTED, FAULT_NONE, (uint32_t)present,
                 sm->report_attempts);
        return COMMON_OK;
    }

    sm->report_pending = true;
    sm->pending_present = present;
    sm->pending_hint = hint;
    sm->stats.reports_failed++;
    log_emit(sm, USB_EVT_ID_REPORT_FAILED, report_fault(st), (uint32_t)present,
             sm->report_attempts);
    return st;
}

/* Candidate confirmed: the stable state moves first, then the report is tried.
 * A detach never carries a type hint (the hint described the attach side). */
static common_status_t confirm_debounce(usb_vbus_sm_t *sm)
{
    bool attach = sm->candidate_present;
    usb_type_hint_t hint = attach ? sm->candidate_hint : USB_TYPE_HINT_UNKNOWN;

    sm->state = attach ? USB_VBUS_STATE_ATTACHED_REPORTED : USB_VBUS_STATE_DETACHED;
    if (attach)
        sm->stats.attaches++;
    else
        sm->stats.detaches++;
    sm->report_attempts = 0;
    log_emit(sm, attach ? USB_EVT_ID_ATTACH_CONFIRMED : USB_EVT_ID_DETACH_CONFIRMED, FAULT_NONE,
             (uint32_t)hint, sm->window_bounces);
    sm->window_bounces = 0;
    return attempt_report(sm, attach, hint);
}

/* True when the debounce state's window has elapsed at ts_ns. Only called once
 * the caller has established ts_ns >= candidate_since_ns. */
static bool debounce_elapsed(const usb_vbus_sm_t *sm, uint64_t ts_ns)
{
    return sm->state == USB_VBUS_STATE_DEBOUNCE && sm->cfg.debounce_known &&
           ts_ns - sm->candidate_since_ns >= sm->cfg.debounce_ns;
}

const char *usb_vbus_state_name(usb_vbus_state_t state)
{
    switch (state) {
    case USB_VBUS_STATE_DETACHED:
        return "DETACHED";
    case USB_VBUS_STATE_DEBOUNCE:
        return "DEBOUNCE";
    case USB_VBUS_STATE_ATTACHED_REPORTED:
        return "ATTACHED_REPORTED";
    default:
        return COMMON_UNKNOWN_TAG;
    }
}

common_status_t usb_vbus_config_validate(const usb_vbus_config_t *cfg)
{
    if (cfg == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (!cfg->debounce_known)
        return (cfg->debounce_ns == USB_VBUS_DEBOUNCE_NS_UNSET) ? COMMON_OK
                                                               : COMMON_ERR_INVALID_ARG;
    if (cfg->debounce_ns == 0 || cfg->debounce_ns == USB_VBUS_DEBOUNCE_NS_UNSET)
        return COMMON_ERR_INVALID_ARG;
    return COMMON_OK;
}

common_status_t usb_vbus_sm_init(usb_vbus_sm_t *sm, usb_power_if_t *power,
                                 const usb_vbus_config_t *cfg, evt_log_t *log)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(sm, 0, sizeof(*sm));
    if (power == NULL || cfg == NULL)
        return COMMON_ERR_INVALID_ARG;

    common_status_t valid = usb_vbus_config_validate(cfg);
    if (valid != COMMON_OK)
        return valid;

    sm->power = power;
    sm->log = log;
    sm->cfg = *cfg;
    sm->state = USB_VBUS_STATE_DETACHED;
    return COMMON_OK;
}

common_status_t usb_vbus_sm_post(usb_vbus_sm_t *sm, const usb_vbus_evt_t *evt)
{
    if (sm == NULL || evt == NULL || sm->power == NULL ||
        (unsigned)sm->state >= (unsigned)USB_VBUS_STATE_COUNT)
        return COMMON_ERR_INVALID_ARG;
    if (evt->ts_ns == MONO_CLOCK_NS_UNSET ||
        (unsigned)evt->type_hint >= (unsigned)USB_TYPE_HINT_COUNT) {
        sm->stats.invalid_samples++;
        log_emit(sm, USB_EVT_ID_INVALID_EVENT, FAULT_INVALID_ARG, (uint32_t)sm->state,
                 pack_sample(evt->present, evt->type_hint));
        return COMMON_ERR_INVALID_ARG;
    }
    if (sm->last_ts_valid && evt->ts_ns < sm->last_ts_ns) {
        sm->stats.stale_samples++;
        log_emit(sm, USB_EVT_ID_STALE_SAMPLE, FAULT_STALE, (uint32_t)sm->state, 0u);
        return COMMON_ERR_INVALID_ARG;
    }
    sm->last_ts_ns = evt->ts_ns;
    sm->last_ts_valid = true;
    sm->stats.samples++;

    common_status_t report_st = COMMON_OK;
    if (sm->report_pending)
        report_st = attempt_report(sm, sm->pending_present, sm->pending_hint);

    /* A candidate whose window already elapsed confirms at this timestamp
     * before the new sample is read; the sample is then judged against the
     * newly confirmed stable state. */
    if (debounce_elapsed(sm, evt->ts_ns))
        report_st = confirm_debounce(sm);

    if (sm->state == USB_VBUS_STATE_DEBOUNCE) {
        if (evt->present != sm->candidate_present) {
            /* Edge returned to the stable level inside the window: cancel. */
            sm->stats.debounce_cancels++;
            log_emit(sm, USB_EVT_ID_DEBOUNCE_CANCEL, FAULT_NONE,
                     (uint32_t)sm->candidate_present, 0u);
            sm->state = sm->candidate_present ? USB_VBUS_STATE_DETACHED
                                              : USB_VBUS_STATE_ATTACHED_REPORTED;
            sm->window_bounces = 0;
            return report_st;
        }
        /* Candidate still present but the window has not elapsed: bounce. */
        sm->window_bounces++;
        sm->stats.bounces++;
        sm->candidate_hint = evt->type_hint;
        log_emit(sm, USB_EVT_ID_BOUNCE_DROPPED, FAULT_NONE, (uint32_t)sm->candidate_present,
                 sm->window_bounces);
        return report_st;
    }

    bool stable_present = (sm->state == USB_VBUS_STATE_ATTACHED_REPORTED);
    if (evt->present == stable_present)
        return report_st;

    sm->stats.edges++;
    if (!sm->cfg.debounce_known) {
        sm->stats.not_configured++;
        log_emit(sm, USB_EVT_ID_NOT_CONFIGURED, FAULT_NOT_CONFIGURED, (uint32_t)evt->present, 0u);
        return COMMON_ERR_NOT_CONFIGURED;
    }

    sm->state = USB_VBUS_STATE_DEBOUNCE;
    sm->candidate_present = evt->present;
    sm->candidate_hint = evt->type_hint;
    sm->candidate_since_ns = evt->ts_ns;
    sm->window_bounces = 0;
    log_emit(sm, USB_EVT_ID_DEBOUNCE_START, FAULT_NONE, (uint32_t)evt->present,
             (uint32_t)evt->type_hint);
    return report_st;
}

common_status_t usb_vbus_sm_tick(usb_vbus_sm_t *sm, uint64_t ts_ns)
{
    if (sm == NULL || sm->power == NULL ||
        (unsigned)sm->state >= (unsigned)USB_VBUS_STATE_COUNT)
        return COMMON_ERR_INVALID_ARG;
    if (ts_ns == MONO_CLOCK_NS_UNSET)
        return COMMON_ERR_INVALID_ARG;
    if (sm->last_ts_valid && ts_ns < sm->last_ts_ns) {
        sm->stats.stale_samples++;
        log_emit(sm, USB_EVT_ID_STALE_SAMPLE, FAULT_STALE, (uint32_t)sm->state, 1u);
        return COMMON_ERR_INVALID_ARG;
    }
    sm->last_ts_ns = ts_ns;
    sm->last_ts_valid = true;

    common_status_t report_st = COMMON_OK;
    if (sm->report_pending)
        report_st = attempt_report(sm, sm->pending_present, sm->pending_hint);
    if (debounce_elapsed(sm, ts_ns))
        report_st = confirm_debounce(sm);
    return report_st;
}

usb_vbus_state_t usb_vbus_sm_state(const usb_vbus_sm_t *sm)
{
    if (sm == NULL)
        return USB_VBUS_STATE_COUNT;
    return sm->state;
}

bool usb_vbus_sm_report_pending(const usb_vbus_sm_t *sm)
{
    return sm != NULL && sm->report_pending;
}
