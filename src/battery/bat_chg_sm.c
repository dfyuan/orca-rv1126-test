#include "bat_types.h"

#include <string.h>

/* Event bus, charger tracking state machine and the SR-08 power decision.
 *
 * The charger IC is autonomous (A-BAT-01, ADR-11): this file only mirrors its
 * status lines and combines them with the reporter event from USB into one BAT
 * decision. Nothing here controls current or switches a supply.
 *
 * Power decision table (committed charger presence x last report):
 *   no report yet : present -> EXTERNAL, absent -> ON_BATTERY
 *   report agrees : present -> EXTERNAL, absent -> ON_BATTERY
 *   report differs: conflict -> UNKNOWN (+ conflicting_inputs counter)
 *   illegal status or no committed observation: UNKNOWN
 */

void bat_evt_pub_init(bat_evt_pub_t *pub, bat_evt_sub_t *storage, size_t capacity)
{
    if (pub == NULL)
        return;
    memset(pub, 0, sizeof(*pub));
    if (storage != NULL && capacity > 0) {
        pub->subs = storage;
        pub->capacity = capacity;
    }
}

bat_status_t bat_evt_pub_subscribe(bat_evt_pub_t *pub, bat_evt_sub_fn_t fn, void *ctx)
{
    if (pub == NULL || fn == NULL)
        return BAT_ERR_INVALID_ARG;
    if (pub->subs == NULL || pub->count >= pub->capacity)
        return BAT_ERR_FULL;
    pub->subs[pub->count].fn = fn;
    pub->subs[pub->count].ctx = ctx;
    pub->count++;
    return BAT_OK;
}

bat_status_t bat_evt_pub_publish(bat_evt_pub_t *pub, bat_evt_kind_t kind,
                                 uint32_t code, uint32_t arg)
{
    if (pub == NULL || (unsigned)kind == 0u || (unsigned)kind >= (unsigned)BAT_EVT_COUNT)
        return BAT_ERR_INVALID_ARG;

    pub->next_seq++;
    bat_evt_t evt = {
        .kind = kind,
        .ts_ns = mono_clock_ns(),
        .seq = pub->next_seq,
        .code = code,
        .arg = arg,
    };
    pub->published++;
    for (size_t i = 0; i < pub->count; ++i) {
        pub->subs[i].fn(pub->subs[i].ctx, &evt);
        pub->delivered++;
    }
    return BAT_OK;
}

/* ---------- Charger tracking state machine ---------- */

typedef struct {
    bat_chg_state_t state;
    bool present;
    bool illegal;
} chg_obs_t;

static void log_emit(bat_chg_sm_t *sm, uint32_t event_id, fault_code_t fault,
                     uint32_t a0, uint32_t a1)
{
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_BAT, event_id, fault, a0, a1);
}

static bool obs_equal(const chg_obs_t *a, const chg_obs_t *b)
{
    return a->state == b->state && a->present == b->present && a->illegal == b->illegal;
}

/* Status bit classification (design §9 failure table: an illegal combination
 * becomes CHARGE_FAULT and is counted). */
static void classify_status(const bat_charger_status_t *raw, bat_chg_state_t *state_out,
                            bool *illegal_out)
{
    bool illegal = false;
    bat_chg_state_t state;

    if (!raw->charger_present) {
        /* Status lines asserted without a charger present are contradictory. */
        if (raw->charge_done || raw->charge_fault) {
            illegal = true;
            state = BAT_CHG_FAULT;
        } else {
            state = BAT_CHG_NO_CHARGER;
        }
    } else if (raw->charge_fault) {
        /* fault + done together is contradictory; fault alone is a clean fault. */
        if (raw->charge_done)
            illegal = true;
        state = BAT_CHG_FAULT;
    } else if (raw->charge_done) {
        state = BAT_CHG_CHARGE_DONE;
    } else {
        state = BAT_CHG_CHARGING;
    }

    *state_out = state;
    *illegal_out = illegal;
}

static bat_power_state_t derive_power(const bat_chg_sm_t *sm, bool *conflict)
{
    *conflict = false;
    if (!sm->state_valid || sm->committed_illegal)
        return BAT_POWER_UNKNOWN;
    if (sm->input_reported && sm->input_present != sm->committed_present) {
        *conflict = true;
        return BAT_POWER_UNKNOWN;
    }
    return sm->committed_present ? BAT_POWER_EXTERNAL : BAT_POWER_ON_BATTERY;
}

static void publish_power_state(const bat_chg_sm_t *sm)
{
    if (sm->pub == NULL)
        return;
    uint32_t arg = ((uint32_t)sm->state << 8) | (sm->committed_illegal ? 1u : 0u);
    (void)bat_evt_pub_publish(sm->pub, BAT_EVT_POWER_STATE, (uint32_t)sm->power, arg);
}

static void apply_observation(bat_chg_sm_t *sm, const chg_obs_t *obs)
{
    const bool first = !sm->state_valid;
    const bat_chg_state_t old_state = sm->state;
    const bat_power_state_t old_power = sm->power;
    bool bundle_changed = first;
    if (!first) {
        chg_obs_t prev = { sm->state, sm->committed_present, sm->committed_illegal };
        bundle_changed = !obs_equal(&prev, obs);
    }

    sm->state = obs->state;
    sm->state_valid = true;
    sm->committed_present = obs->present;
    sm->committed_illegal = obs->illegal;
    sm->pending_valid = false;
    sm->pending_count = 0u;

    bool conflict = false;
    sm->power = derive_power(sm, &conflict);
    if (conflict)
        sm->stats.conflicting_inputs++;

    if (!bundle_changed && old_power == sm->power)
        return;

    if (first || old_state != obs->state)
        sm->stats.state_changes++;
    if (old_power != sm->power)
        sm->stats.power_changes++;

    uint32_t arg = ((uint32_t)sm->state << 8) | (obs->illegal ? 1u : 0u);
    log_emit(sm, BAT_LOG_CHG_STATE, FAULT_NONE, ((uint32_t)sm->power << 8) | (uint32_t)sm->state,
             arg);
    if (obs->illegal)
        log_emit(sm, BAT_LOG_CHG_ILLEGAL, FAULT_INVALID_ARG,
                 ((uint32_t)(obs->present ? 1u : 0u) << 1) | 1u, 0u);
    publish_power_state(sm);
}

bat_status_t bat_chg_sm_init(bat_chg_sm_t *sm, const bat_charger_ops_t *ops, void *ops_ctx,
                             bat_evt_pub_t *pub, evt_log_t *log, const bat_chg_cfg_t *cfg)
{
    if (sm == NULL)
        return BAT_ERR_INVALID_ARG;
    memset(sm, 0, sizeof(*sm));
    if (ops == NULL || ops->read == NULL)
        return BAT_ERR_INVALID_ARG;

    sm->ops = ops;
    sm->ops_ctx = ops_ctx;
    sm->pub = pub;
    sm->log = log;
    sm->state = BAT_CHG_UNKNOWN;
    sm->power = BAT_POWER_UNKNOWN;
    sm->debounce_samples = (cfg != NULL) ? cfg->debounce_samples : 0u;
    if (sm->debounce_samples == 0u)
        log_emit(sm, BAT_LOG_CFG_MISSING, FAULT_NOT_CONFIGURED, (uint32_t)BAT_CFG_CHG_DEBOUNCE, 0u);
    return BAT_OK;
}

bat_status_t bat_chg_sm_poll(bat_chg_sm_t *sm)
{
    if (sm == NULL || sm->ops == NULL || sm->ops->read == NULL)
        return BAT_ERR_INVALID_ARG;
    sm->stats.polls++;

    bat_charger_status_t raw = { false, false, false };
    if (!sm->ops->read(sm->ops_ctx, &raw)) {
        sm->stats.read_faults++;
        log_emit(sm, BAT_LOG_HAL_FAULT, FAULT_HAL, (uint32_t)sm->stats.read_faults, 0u);
        return BAT_ERR_CHARGER;
    }

    chg_obs_t obs;
    classify_status(&raw, &obs.state, &obs.illegal);
    obs.present = raw.charger_present;
    if (obs.illegal)
        sm->stats.illegal_status++;

    if (sm->debounce_samples == 0u) {
        if (!sm->state_valid || sm->state != obs.state)
            sm->stats.transitions_without_debounce++;
        apply_observation(sm, &obs);
    } else {
        chg_obs_t committed = { sm->state, sm->committed_present, sm->committed_illegal };
        if (sm->state_valid && obs_equal(&committed, &obs)) {
            sm->pending_valid = false;
            sm->pending_count = 0u;
        } else {
            chg_obs_t pending = { sm->pending_state, sm->pending_present, sm->pending_illegal };
            if (sm->pending_valid && obs_equal(&pending, &obs)) {
                sm->pending_count++;
            } else {
                sm->pending_valid = true;
                sm->pending_state = obs.state;
                sm->pending_present = obs.present;
                sm->pending_illegal = obs.illegal;
                sm->pending_count = 1u;
            }
            if (sm->pending_count >= sm->debounce_samples)
                apply_observation(sm, &obs);
            else
                sm->stats.debounce_holds++;
        }
    }

    return obs.illegal ? BAT_ERR_ILLEGAL_STATUS : BAT_OK;
}

bat_status_t bat_post_power_evt(bat_chg_sm_t *sm, const bat_power_evt_t *evt)
{
    if (sm == NULL || sm->ops == NULL || evt == NULL)
        return BAT_ERR_INVALID_ARG;

    if ((unsigned)evt->source == 0u || (unsigned)evt->source >= (unsigned)BAT_POWER_SRC_COUNT) {
        sm->stats.unknown_power_events++;
        log_emit(sm, BAT_LOG_UNKNOWN_INPUT, FAULT_UNKNOWN_EVENT, (uint32_t)evt->source,
                 evt->type_hint);
        return BAT_ERR_UNKNOWN_EVENT;
    }

    sm->stats.power_events++;
    log_emit(sm, BAT_LOG_POWER_INPUT, FAULT_NONE,
             ((uint32_t)evt->source << 8) | (evt->present ? 1u : 0u), evt->type_hint);
    sm->input_reported = true;
    sm->input_present = evt->present;
    sm->last_type_hint = evt->type_hint;

    if (!sm->state_valid)
        return BAT_OK; /* no charger observation yet: power stays UNKNOWN */

    const bat_power_state_t old_power = sm->power;
    bool conflict = false;
    sm->power = derive_power(sm, &conflict);
    if (conflict)
        sm->stats.conflicting_inputs++;
    if (sm->power != old_power) {
        sm->stats.power_changes++;
        publish_power_state(sm);
    }
    return BAT_OK;
}

/* ---------- Sink adapter for the one-way USB report port (ADR-15) ---------- */

static common_status_t power_sink_report(void *ctx, const power_evt_t *evt)
{
    bat_status_t st = bat_post_power_evt(ctx, evt);
    if (st == BAT_OK)
        return COMMON_OK;
    if (st == BAT_ERR_UNKNOWN_EVENT)
        return COMMON_ERR_UNKNOWN_EVENT;
    return COMMON_ERR_INVALID_ARG;
}

static const power_evt_sink_ops_t bat_power_sink = { power_sink_report };

const power_evt_sink_ops_t *bat_power_sink_ops(void)
{
    return &bat_power_sink;
}

bat_chg_state_t bat_chg_sm_current_state(const bat_chg_sm_t *sm)
{
    return (sm != NULL) ? sm->state : BAT_CHG_UNKNOWN;
}

bat_power_state_t bat_chg_sm_current_power(const bat_chg_sm_t *sm)
{
    return (sm != NULL) ? sm->power : BAT_POWER_UNKNOWN;
}
