#include "bat_types.h"

#include <string.h>

/* Gauge conversion (BAT-02, BAT-10, UNK-BAT-05).
 *
 * The raw-to-percent relation is a caller-supplied curve; this slice knows no
 * register, address or conversion coefficient of any candidate gauge driver.
 * An empty curve leaves the gauge UNCONFIGURED and excludes it from every
 * downstream judgement. A failed or implausible sample degrades the gauge: the
 * last value is kept but marked untrusted, and no percent is guessed. */

static void log_emit(bat_gauge_t *g, uint32_t event_id, fault_code_t fault,
                     uint32_t a0, uint32_t a1)
{
    if (g->log != NULL)
        (void)evt_log_emit(g->log, EVT_MOD_BAT, event_id, fault, a0, a1);
}

static void publish_state(const bat_gauge_t *g, uint32_t percent_arg)
{
    if (g->pub != NULL)
        (void)bat_evt_pub_publish(g->pub, BAT_EVT_GAUGE_STATE, (uint32_t)g->state, percent_arg);
}

static void gauge_transition(bat_gauge_t *g, bat_gauge_state_t state, uint32_t percent_arg,
                             fault_code_t fault)
{
    if (g->state == state)
        return;
    g->state = state;
    g->stats.state_changes++;
    log_emit(g, BAT_LOG_GAUGE_STATE, fault, (uint32_t)state, percent_arg);
    publish_state(g, percent_arg);
}

bat_status_t bat_gauge_curve_valid(const bat_gauge_curve_t *curve)
{
    if (curve == NULL || curve->points == NULL || curve->count == 0)
        return BAT_ERR_NOT_CONFIGURED;
    for (size_t i = 0; i < curve->count; ++i) {
        const bat_gauge_point_t *p = &curve->points[i];
        if ((uint32_t)p->percent > BAT_PERCENT_MAX)
            return BAT_ERR_INVALID_ARG;
        if (i > 0 && p->raw <= curve->points[i - 1].raw)
            return BAT_ERR_INVALID_ARG;
    }
    return BAT_OK;
}

bat_status_t bat_gauge_convert(const bat_gauge_curve_t *curve, uint32_t raw,
                               uint8_t *percent_out)
{
    if (percent_out == NULL)
        return BAT_ERR_INVALID_ARG;
    bat_status_t valid = bat_gauge_curve_valid(curve);
    if (valid != BAT_OK)
        return valid;

    const bat_gauge_point_t *points = curve->points;
    const size_t n = curve->count;
    if (raw < points[0].raw || raw > points[n - 1].raw)
        return BAT_ERR_GAUGE; /* outside the calibrated domain */

    size_t hi = n - 1;
    for (size_t i = 1; i < n; ++i) {
        if (raw <= points[i].raw) {
            hi = i;
            break;
        }
    }
    if (hi == 0) {
        *percent_out = points[0].percent; /* single-point curve, exact match */
        return BAT_OK;
    }

    const bat_gauge_point_t *lo = &points[hi - 1];
    const bat_gauge_point_t *up = &points[hi];
    const int64_t raw_span = (int64_t)up->raw - (int64_t)lo->raw;
    const int64_t pct_span = (int64_t)up->percent - (int64_t)lo->percent;
    const int64_t offset = (int64_t)raw - (int64_t)lo->raw;
    int64_t value = (int64_t)lo->percent + (offset * pct_span) / raw_span;
    if (value < 0)
        value = 0;
    if (value > (int64_t)BAT_PERCENT_MAX)
        value = (int64_t)BAT_PERCENT_MAX;
    *percent_out = (uint8_t)value;
    return BAT_OK;
}

bat_status_t bat_gauge_init(bat_gauge_t *g, const bat_gauge_ops_t *ops, void *ops_ctx,
                            const bat_gauge_curve_t *curve, bat_evt_pub_t *pub, evt_log_t *log)
{
    if (g == NULL)
        return BAT_ERR_INVALID_ARG;
    memset(g, 0, sizeof(*g));
    if (ops == NULL || ops->read_raw == NULL)
        return BAT_ERR_INVALID_ARG;

    bat_status_t curve_status = bat_gauge_curve_valid(curve);
    if (curve_status == BAT_ERR_INVALID_ARG)
        return BAT_ERR_INVALID_ARG;

    g->ops = ops;
    g->ops_ctx = ops_ctx;
    g->pub = pub;
    g->log = log;
    g->curve = curve;
    g->curve_configured = (curve_status == BAT_OK);
    g->state = g->curve_configured ? BAT_GAUGE_NO_DATA : BAT_GAUGE_UNCONFIGURED;
    if (!g->curve_configured) {
        log_emit(g, BAT_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED, (uint32_t)BAT_CFG_GAUGE_CURVE, 0u);
        log_emit(g, BAT_LOG_GAUGE_STATE, FAULT_NOT_CONFIGURED, (uint32_t)g->state,
                 BAT_PERCENT_UNKNOWN);
        publish_state(g, BAT_PERCENT_UNKNOWN);
    }
    return BAT_OK;
}

bat_status_t bat_gauge_sample(bat_gauge_t *g)
{
    if (g == NULL || g->ops == NULL || g->ops->read_raw == NULL)
        return BAT_ERR_INVALID_ARG;
    g->stats.samples++;

    if (!g->curve_configured) {
        g->stats.unconfigured_samples++;
        gauge_transition(g, BAT_GAUGE_UNCONFIGURED, BAT_PERCENT_UNKNOWN, FAULT_NOT_CONFIGURED);
        return BAT_ERR_NOT_CONFIGURED;
    }

    uint32_t raw = 0;
    uint8_t percent = 0;
    bat_status_t converted;
    if (!g->ops->read_raw(g->ops_ctx, &raw)) {
        g->stats.read_faults++;
        converted = BAT_ERR_GAUGE;
    } else {
        converted = bat_gauge_convert(g->curve, raw, &percent);
        if (converted == BAT_ERR_GAUGE)
            g->stats.bad_raw++;
    }

    if (converted != BAT_OK) {
        /* BAT-10: retain the last value, marked untrusted; never guess a percent. */
        uint32_t arg = g->last_valid ? (uint32_t)g->last_percent : BAT_PERCENT_UNKNOWN;
        gauge_transition(g, BAT_GAUGE_DEGRADED, arg, FAULT_HAL);
        return BAT_ERR_GAUGE;
    }

    g->last_percent = percent;
    g->last_valid = true;
    g->last_ts_ns = mono_clock_ns();
    g->stats.ok_samples++;
    gauge_transition(g, BAT_GAUGE_OK, (uint32_t)percent, FAULT_NONE);
    return BAT_OK;
}

bat_gauge_state_t bat_gauge_current_state(const bat_gauge_t *g)
{
    return (g != NULL) ? g->state : BAT_GAUGE_UNCONFIGURED;
}

bool bat_gauge_last_value(const bat_gauge_t *g, uint8_t *percent_out, bool *trusted_out)
{
    if (g == NULL)
        return false;
    if (trusted_out != NULL)
        *trusted_out = (g->state == BAT_GAUGE_OK) && g->last_valid;
    if (!g->last_valid)
        return false;
    if (percent_out != NULL)
        *percent_out = g->last_percent;
    return true;
}
