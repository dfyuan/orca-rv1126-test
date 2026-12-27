#include "wif_types.h"

#include <string.h>

/* Connection / reconnect-backoff state machine (REQ-WIF-02/11, design.md §7).
 *
 * Single-threaded event loop: every transition is driven by an explicit call
 * (start, connect_result, tick, link_lost, factory_reset) with the caller's
 * monotonic time injected as now_ns. No timers, no sleeping, no allocation.
 *
 * State walk:
 *   UNPROVISIONED -> PROVISIONING -> CONNECTING -> CONNECTED
 *   CONNECTING -fail-> RECONNECTING -(tick, backoff delay)-> CONNECTING
 *   any -factory_reset-> erase -> UNPROVISIONED (or FAILED if erase failed)
 *   attempts exhausted -> FAILED (manual_retry or factory_reset leaves it)
 */

static uint64_t sat_add(uint64_t a, uint64_t b)
{
    if (b > UINT64_MAX - a)
        return UINT64_MAX;
    return a + b;
}

/* base * num / den, saturated at cap. A product that would overflow cannot be
 * below cap (cap <= UINT64_MAX), so overflowing straight to cap is exact for
 * min(cap, ...). */
static uint64_t backoff_step(uint64_t base, uint64_t num, uint64_t den, uint64_t cap)
{
    if (base >= cap)
        return cap;
    if (base > UINT64_MAX / num)
        return cap;
    uint64_t next = (base * num) / den;
    return (next >= cap) ? cap : next;
}

common_status_t wif_backoff_cfg_valid(const wif_backoff_cfg_t *cfg)
{
    if (cfg == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (cfg->initial_ns == 0 || cfg->cap_ns < cfg->initial_ns)
        return COMMON_ERR_INVALID_ARG;
    if (cfg->multiplier_den == 0 || cfg->multiplier_num < cfg->multiplier_den)
        return COMMON_ERR_INVALID_ARG;
    if (cfg->max_attempts == 0)
        return COMMON_ERR_INVALID_ARG;
    return COMMON_OK;
}

common_status_t wif_backoff_delay_ns(const wif_backoff_cfg_t *cfg, uint32_t failure_index,
                                     wif_jitter_fn_t jitter, void *jitter_ctx,
                                     uint64_t *out_delay_ns)
{
    if (out_delay_ns == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (wif_backoff_cfg_valid(cfg) != COMMON_OK)
        return COMMON_ERR_NOT_CONFIGURED;
    if (failure_index == 0)
        return COMMON_ERR_INVALID_ARG;
    if (cfg->jitter_span_ns != 0 && jitter == NULL)
        return COMMON_ERR_NOT_CONFIGURED;

    uint64_t base = cfg->initial_ns;
    if (cfg->multiplier_num != cfg->multiplier_den) {
        for (uint32_t i = 1; i < failure_index && base < cfg->cap_ns; ++i)
            base = backoff_step(base, cfg->multiplier_num, cfg->multiplier_den, cfg->cap_ns);
    }

    uint64_t jitter_ns = 0;
    if (jitter != NULL) {
        jitter_ns = jitter(jitter_ctx, cfg->jitter_span_ns);
        if (jitter_ns > cfg->jitter_span_ns)
            jitter_ns = cfg->jitter_span_ns;
    }

    uint64_t total = sat_add(base, jitter_ns);
    if (total > cfg->cap_ns)
        total = cfg->cap_ns;
    *out_delay_ns = total;
    return COMMON_OK;
}

/* ---------- State machine ---------- */

static void log_emit(wif_sm_t *sm, uint32_t event_id, fault_code_t fault, uint32_t a0, uint32_t a1)
{
    if (sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_WIF, event_id, fault, a0, a1);
}

static void set_state(wif_sm_t *sm, wif_state_t next, fault_code_t fault)
{
    wif_state_t from = sm->state;
    sm->state = next;
    log_emit(sm, WIF_EVT_ID_STATE, fault, (uint32_t)from, (uint32_t)next);
}

static common_status_t handle_failure(wif_sm_t *sm, uint64_t now_ns)
{
    sm->failures++;
    sm->stats.connect_fail++;

    if (sm->cfg == NULL) {
        set_state(sm, WIF_STATE_FAILED, FAULT_NOT_CONFIGURED);
        log_emit(sm, WIF_EVT_ID_FAILED, FAULT_NOT_CONFIGURED, sm->attempts, sm->failures);
        return COMMON_ERR_NOT_CONFIGURED;
    }
    if (sm->failures >= sm->cfg->max_attempts) {
        set_state(sm, WIF_STATE_FAILED, FAULT_NONE);
        log_emit(sm, WIF_EVT_ID_FAILED, FAULT_NONE, sm->attempts, sm->failures);
        return COMMON_OK;
    }

    uint64_t delay_ns = 0;
    common_status_t st = wif_backoff_delay_ns(sm->cfg, sm->failures, sm->jitter,
                                              sm->jitter_ctx, &delay_ns);
    if (st != COMMON_OK) {
        set_state(sm, WIF_STATE_FAILED, FAULT_NOT_CONFIGURED);
        log_emit(sm, WIF_EVT_ID_FAILED, FAULT_NOT_CONFIGURED, sm->attempts, sm->failures);
        return st;
    }

    sm->next_attempt_ns = sat_add(now_ns, delay_ns);
    sm->stats.backoff_wait++;
    sm->stats.reconnect++;
    set_state(sm, WIF_STATE_RECONNECTING, FAULT_NONE);
    log_emit(sm, WIF_EVT_ID_BACKOFF_WAIT, FAULT_NONE, sm->attempts, sm->failures);
    return COMMON_OK;
}

/* Loads the stored credential and issues one connect attempt. The loaded blob
 * is handed to the ops vtable only; it never enters a log line. */
static common_status_t begin_attempt(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm->cred_invalid) {
        set_state(sm, WIF_STATE_FAILED, FAULT_HAL);
        return COMMON_ERR_BLOCKED;
    }

    common_status_t st = wif_cred_store_load(sm->cred, sm->load_buf);
    sm->stats.cred_ops++;
    log_emit(sm, WIF_EVT_ID_CRED_OP, (st == COMMON_OK) ? FAULT_NONE : FAULT_HAL, 1,
             (uint32_t)st);
    if (st != COMMON_OK) {
        if (st == COMMON_ERR_NOT_FOUND) {
            if (sm->state != WIF_STATE_UNPROVISIONED)
                set_state(sm, WIF_STATE_UNPROVISIONED, FAULT_NONE);
            return st;
        }
        set_state(sm, WIF_STATE_FAILED, FAULT_HAL);
        return st;
    }

    sm->attempts++;
    sm->stats.conn_attempt++;
    set_state(sm, WIF_STATE_CONNECTING, FAULT_NONE);
    log_emit(sm, WIF_EVT_ID_CONNECT_ATTEMPT, FAULT_NONE, sm->attempts, 0);

    st = sm->ops->connect(sm->ops_ctx, sm->load_buf);
    if (st != COMMON_OK) {
        log_emit(sm, WIF_EVT_ID_CONNECT_RESULT, FAULT_HAL, sm->attempts, 0);
        return handle_failure(sm, now_ns);
    }
    return COMMON_OK;
}

common_status_t wif_sm_init(wif_sm_t *sm, const wif_ops_t *ops, void *ops_ctx,
                            wif_cred_store_t *cred, wif_cred_blob_t *load_buf,
                            const wif_backoff_cfg_t *cfg, wif_jitter_fn_t jitter,
                            void *jitter_ctx, evt_log_t *log)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(sm, 0, sizeof(*sm));

    common_status_t valid = wif_ops_valid(ops);
    if (valid != COMMON_OK)
        return valid;
    if (cred == NULL || wif_cred_ops_valid(cred->ops) != COMMON_OK)
        return COMMON_ERR_INVALID_ARG;
    if (load_buf == NULL || load_buf->bytes == NULL || load_buf->cap == 0)
        return COMMON_ERR_INVALID_ARG;
    if (cfg != NULL && wif_backoff_cfg_valid(cfg) != COMMON_OK)
        return COMMON_ERR_INVALID_ARG;

    sm->ops = ops;
    sm->ops_ctx = ops_ctx;
    sm->cred = cred;
    sm->load_buf = load_buf;
    sm->cfg = cfg;
    sm->jitter = jitter;
    sm->jitter_ctx = jitter_ctx;
    sm->log = log;
    sm->state = WIF_STATE_UNPROVISIONED;
    return COMMON_OK;
}

common_status_t wif_sm_start(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm == NULL || sm->state != WIF_STATE_UNPROVISIONED)
        return COMMON_ERR_INVALID_ARG;
    sm->attempts = 0;
    sm->failures = 0;
    common_status_t st = begin_attempt(sm, now_ns);
    /* No stored credential is the normal unprovisioned boot, not an error. */
    return (st == COMMON_ERR_NOT_FOUND) ? COMMON_OK : st;
}

common_status_t wif_sm_provisioning_begin(wif_sm_t *sm)
{
    if (sm == NULL || sm->state != WIF_STATE_UNPROVISIONED)
        return COMMON_ERR_INVALID_ARG;
    set_state(sm, WIF_STATE_PROVISIONING, FAULT_NONE);
    return COMMON_OK;
}

common_status_t wif_sm_provisioning_abort(wif_sm_t *sm, fault_code_t fault)
{
    if (sm == NULL || sm->state != WIF_STATE_PROVISIONING)
        return COMMON_ERR_INVALID_ARG;
    set_state(sm, WIF_STATE_UNPROVISIONED, fault);
    return COMMON_OK;
}

common_status_t wif_sm_provisioned(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (sm->state != WIF_STATE_PROVISIONING && sm->state != WIF_STATE_UNPROVISIONED)
        return COMMON_ERR_INVALID_ARG;
    sm->attempts = 0;
    sm->failures = 0;
    return begin_attempt(sm, now_ns);
}

common_status_t wif_sm_connect_result(wif_sm_t *sm, bool ok, uint64_t now_ns)
{
    if (sm == NULL || sm->state != WIF_STATE_CONNECTING)
        return COMMON_ERR_INVALID_ARG;

    if (ok) {
        sm->stats.connect_ok++;
        log_emit(sm, WIF_EVT_ID_CONNECT_RESULT, FAULT_NONE, sm->attempts, 1);
        sm->attempts = 0;
        sm->failures = 0;
        set_state(sm, WIF_STATE_CONNECTED, FAULT_NONE);
        return COMMON_OK;
    }

    log_emit(sm, WIF_EVT_ID_CONNECT_RESULT, FAULT_HAL, sm->attempts, 0);
    return handle_failure(sm, now_ns);
}

common_status_t wif_sm_tick(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (sm->state != WIF_STATE_RECONNECTING)
        return COMMON_OK;
    if (now_ns < sm->next_attempt_ns)
        return COMMON_OK;
    return begin_attempt(sm, now_ns);
}

common_status_t wif_sm_link_lost(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm == NULL || sm->state != WIF_STATE_CONNECTED)
        return COMMON_ERR_INVALID_ARG;

    common_status_t st = sm->ops->disconnect(sm->ops_ctx);
    log_emit(sm, WIF_EVT_ID_LINK_LOST, (st == COMMON_OK) ? FAULT_NONE : FAULT_HAL,
             (uint32_t)WIF_STATE_CONNECTED, (uint32_t)st);
    sm->attempts = 0;
    sm->failures = 0;
    return handle_failure(sm, now_ns);
}

common_status_t wif_sm_manual_retry(wif_sm_t *sm, uint64_t now_ns)
{
    if (sm == NULL || sm->state != WIF_STATE_FAILED)
        return COMMON_ERR_INVALID_ARG;
    if (sm->cred_invalid)
        return COMMON_ERR_BLOCKED; /* erase failed: only factory reset clears this */
    sm->attempts = 0;
    sm->failures = 0;
    return begin_attempt(sm, now_ns);
}

common_status_t wif_sm_factory_reset(wif_sm_t *sm)
{
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;

    wif_state_t prev = sm->state;
    if (prev == WIF_STATE_CONNECTED || prev == WIF_STATE_CONNECTING)
        (void)sm->ops->disconnect(sm->ops_ctx);

    /* Erase must precede returning to UNPROVISIONED (design.md §7.4). */
    common_status_t st = wif_cred_store_erase(sm->cred);
    sm->stats.cred_ops++;
    log_emit(sm, WIF_EVT_ID_CRED_OP, (st == COMMON_OK) ? FAULT_NONE : FAULT_HAL, 3,
             (uint32_t)st);
    wif_cred_blob_wipe(sm->load_buf);
    sm->attempts = 0;
    sm->failures = 0;
    sm->next_attempt_ns = 0;
    sm->stats.factory_resets++;

    if (st != COMMON_OK) {
        sm->stats.erase_failures++;
        sm->cred_invalid = true;
        set_state(sm, WIF_STATE_FAILED, FAULT_HAL);
        log_emit(sm, WIF_EVT_ID_FACTORY_RESET, FAULT_HAL, (uint32_t)prev, 1);
        return st;
    }

    sm->cred_invalid = false;
    set_state(sm, WIF_STATE_UNPROVISIONED, FAULT_NONE);
    log_emit(sm, WIF_EVT_ID_FACTORY_RESET, FAULT_NONE, (uint32_t)prev, 0);
    return COMMON_OK;
}

wif_state_t wif_sm_state(const wif_sm_t *sm)
{
    if (sm == NULL)
        return WIF_STATE_COUNT;
    return sm->state;
}

const wif_sm_stats_t *wif_sm_stats(const wif_sm_t *sm)
{
    if (sm == NULL)
        return NULL;
    return &sm->stats;
}

bool wif_sm_cred_invalid(const wif_sm_t *sm)
{
    return (sm != NULL) && sm->cred_invalid;
}

const char *wif_state_name(wif_state_t state)
{
    switch (state) {
    case WIF_STATE_UNPROVISIONED:
        return "UNPROVISIONED";
    case WIF_STATE_PROVISIONING:
        return "PROVISIONING";
    case WIF_STATE_CONNECTING:
        return "CONNECTING";
    case WIF_STATE_CONNECTED:
        return "CONNECTED";
    case WIF_STATE_RECONNECTING:
        return "RECONNECTING";
    case WIF_STATE_FAILED:
        return "FAILED";
    case WIF_STATE_COUNT:
    default:
        return "UNKNOWN";
    }
}

void wif_sm_note_input_reject(wif_sm_t *sm, uint32_t reason_code)
{
    if (sm == NULL)
        return;
    sm->stats.input_reject++;
    log_emit(sm, WIF_EVT_ID_INPUT_REJECT, FAULT_INVALID_ARG, reason_code, 0);
}
