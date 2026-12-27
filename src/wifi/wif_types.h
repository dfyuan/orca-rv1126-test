#ifndef WIF_TYPES_H
#define WIF_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"
#include "wif_cred.h"
#include "wif_ops.h"

/* WIF slice (WP-S3-WIF-01, REQ-WIF-02/11, design.md §7).
 *
 * Placeholder provenance:
 *   P-WIF-02   backoff shape = exponential growth with a cap; the values
 *              (initial / multiplier / cap / jitter) are UNK-WIF-06 and are
 *              supplied only through wif_backoff_cfg_t. No literal default
 *              exists in this slice: an unconfigured SM refuses to schedule a
 *              backoff wait (COMMON_ERR_NOT_CONFIGURED) instead of guessing.
 *   P-WIF-03   credential blob size cap is caller storage; no number here.
 *   UNK-WIF-05 module/chip selection never appears in code.
 *
 * Status mapping note: common_status_t (src/common, CR-owned, outside this
 * WP's write scope) has no backend/IO failure code, so a radio or storage
 * backend that NACKs is surfaced as COMMON_ERR_BLOCKED while the structured
 * log carries FAULT_HAL. Reported as a design gap.
 */

typedef enum {
    WIF_STATE_UNPROVISIONED = 0,
    WIF_STATE_PROVISIONING,
    WIF_STATE_CONNECTING,
    WIF_STATE_CONNECTED,
    WIF_STATE_RECONNECTING,
    WIF_STATE_FAILED,
    WIF_STATE_COUNT
} wif_state_t;

/* ---------- Backoff table (UNK-WIF-06, P-WIF-02) ---------- */

/* Jitter source: returns a delay contribution in nanoseconds within
 * [0, span_ns]; the caller supplies a deterministic function in host tests.
 * Injected separately from the config so the config carries no RNG state. */
typedef uint64_t (*wif_jitter_fn_t)(void *ctx, uint64_t span_ns);

typedef struct {
    uint64_t initial_ns;    /* first retry wait; UNK-WIF-06 */
    uint64_t multiplier_num; /* rational growth factor num/den (>= 1) */
    uint64_t multiplier_den;
    uint64_t cap_ns;        /* ceiling for the computed wait */
    uint64_t jitter_span_ns; /* 0 = caller configured no jitter */
    uint32_t max_attempts;  /* connect attempts before FAILED */
} wif_backoff_cfg_t;

/* Validates shape only: initial > 0, cap >= initial, num >= den >= 1,
 * max_attempts >= 1. jitter_span_ns may be 0 (jitter not configured). */
common_status_t wif_backoff_cfg_valid(const wif_backoff_cfg_t *cfg);

/* Computes the wait before retry number `failure_index` (1 = first retry after
 * the first failure): base = min(cap, initial * (num/den)^(failure_index-1)),
 * total = min(cap, base + jitter(ctx, jitter_span_ns)). Returns
 * COMMON_ERR_NOT_CONFIGURED when cfg is NULL or when jitter_span_ns > 0 and no
 * jitter function was injected. */
common_status_t wif_backoff_delay_ns(const wif_backoff_cfg_t *cfg, uint32_t failure_index,
                                     wif_jitter_fn_t jitter, void *jitter_ctx,
                                     uint64_t *out_delay_ns);

/* ---------- Observability ---------- */

/* Module-local log event ids. Encodings (no credential bytes ever appear):
 *   STATE:          arg0 = from state, arg1 = to state
 *   CONNECT_ATTEMPT: arg0 = attempt ordinal (1-based) in this cycle
 *   CONNECT_RESULT: arg0 = attempt ordinal, arg1 = 1 success / 0 failure
 *   BACKOFF_WAIT:   arg0 = attempt ordinal, arg1 = failure index
 *   FAILED:         arg0 = attempt ordinal, arg1 = failure count
 *   FACTORY_RESET:  arg0 = previous state, arg1 = 1 erase failed / 0 ok
 *   PROV_TIMEOUT:   arg0 = 1 (session closed by deadline)
 *   INPUT_REJECT:   arg0 = wif_prov reject reason code (wif_prov.h)
 *   TEMP_LEVEL:     arg0 = wif_temp_level_t value
 *   CRED_OP:        arg0 = 1 load / 2 save / 3 erase, arg1 = status
 *   LINK_LOST:      arg0 = previous state, arg1 = disconnect status */
typedef enum {
    WIF_EVT_ID_STATE = 1,
    WIF_EVT_ID_CONNECT_ATTEMPT = 2,
    WIF_EVT_ID_CONNECT_RESULT = 3,
    WIF_EVT_ID_BACKOFF_WAIT = 4,
    WIF_EVT_ID_FAILED = 5,
    WIF_EVT_ID_FACTORY_RESET = 6,
    WIF_EVT_ID_PROV_TIMEOUT = 7,
    WIF_EVT_ID_INPUT_REJECT = 8,
    WIF_EVT_ID_TEMP_LEVEL = 9,
    WIF_EVT_ID_CRED_OP = 10,
    WIF_EVT_ID_LINK_LOST = 11
} wif_log_event_t;

typedef struct {
    uint64_t conn_attempt;    /* ops->connect calls issued */
    uint64_t reconnect;       /* times a retry was scheduled */
    uint64_t backoff_wait;    /* times a backoff wait was armed */
    uint64_t connect_ok;
    uint64_t connect_fail;
    uint64_t cred_ops;        /* credential store calls made by SM/prov */
    uint64_t input_reject;    /* malformed provisioning inputs rejected */
    uint64_t factory_resets;
    uint64_t erase_failures;
} wif_sm_stats_t;

/* ---------- Connection / backoff state machine (wif_sm.c) ---------- */

typedef struct {
    const wif_ops_t *ops;
    void *ops_ctx;
    wif_cred_store_t *cred;        /* borrowed; store lifetime outlives SM */
    const wif_backoff_cfg_t *cfg;  /* borrowed; NULL = UNK-WIF-06 unconfigured */
    wif_jitter_fn_t jitter;
    void *jitter_ctx;
    evt_log_t *log;                /* optional structured log */
    wif_cred_blob_t *load_buf;     /* borrowed storage for the loaded blob */
    wif_state_t state;
    uint32_t attempts;             /* attempts issued in the current cycle */
    uint32_t failures;             /* consecutive failures in the current cycle */
    uint64_t next_attempt_ns;      /* earliest retry time while RECONNECTING */
    bool cred_invalid;             /* erase failed: CONNECTING stays blocked */
    wif_sm_stats_t stats;
} wif_sm_t;

/* cfg may be NULL (unconfigured backoff). load_buf must have bytes/cap set;
 * its len is managed by the SM (wiped on factory reset). */
common_status_t wif_sm_init(wif_sm_t *sm, const wif_ops_t *ops, void *ops_ctx,
                            wif_cred_store_t *cred, wif_cred_blob_t *load_buf,
                            const wif_backoff_cfg_t *cfg, wif_jitter_fn_t jitter,
                            void *jitter_ctx, evt_log_t *log);

/* Boot entry: from UNPROVISIONED, loads the stored credential and issues the
 * first connect (UNPROVISIONED -> CONNECTING); with no stored credential it
 * stays UNPROVISIONED and returns COMMON_OK. */
common_status_t wif_sm_start(wif_sm_t *sm, uint64_t now_ns);

/* Provisioning gate (used by wif_prov.c): UNPROVISIONED -> PROVISIONING, and
 * back to UNPROVISIONED on timeout/cancel. */
common_status_t wif_sm_provisioning_begin(wif_sm_t *sm);
common_status_t wif_sm_provisioning_abort(wif_sm_t *sm, fault_code_t fault);

/* Credential just saved: PROVISIONING (or UNPROVISIONED) -> CONNECTING. */
common_status_t wif_sm_provisioned(wif_sm_t *sm, uint64_t now_ns);

/* Asynchronous result of the in-flight connect attempt (CONNECTING only).
 * Returns COMMON_OK when the transition was processed (state getter tells
 * whether it reached CONNECTED, RECONNECTING or FAILED);
 * COMMON_ERR_NOT_CONFIGURED if a retry was needed but UNK-WIF-06 is unset
 * (in which case the SM lands in FAILED rather than inventing a wait). */
common_status_t wif_sm_connect_result(wif_sm_t *sm, bool ok, uint64_t now_ns);

/* Retry clock: in RECONNECTING, once now_ns >= next_attempt_ns issues the next
 * attempt; otherwise a no-op returning COMMON_OK. */
common_status_t wif_sm_tick(wif_sm_t *sm, uint64_t now_ns);

/* Link loss while CONNECTED: drops the link and enters the same failure path
 * as a failed attempt. */
common_status_t wif_sm_link_lost(wif_sm_t *sm, uint64_t now_ns);

/* Manual retry from FAILED (REQ-WIF-02/11: recoverable without factory reset). */
common_status_t wif_sm_manual_retry(wif_sm_t *sm, uint64_t now_ns);

/* Factory reset (REQ-WIF-11): from any state. Erase runs before returning to
 * UNPROVISIONED; if erase fails the SM stays in FAILED with cred_invalid set
 * and refuses to enter CONNECTING. The caller cancels any active provisioning
 * session (wif_prov_session_cancel) before calling this. */
common_status_t wif_sm_factory_reset(wif_sm_t *sm);

wif_state_t wif_sm_state(const wif_sm_t *sm);
const wif_sm_stats_t *wif_sm_stats(const wif_sm_t *sm);
bool wif_sm_cred_invalid(const wif_sm_t *sm);
const char *wif_state_name(wif_state_t state);

/* Records a rejected provisioning input (counter + INPUT_REJECT log line). */
void wif_sm_note_input_reject(wif_sm_t *sm, uint32_t reason_code);

#endif
