#ifndef WIF_PROV_H
#define WIF_PROV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "wif_types.h"

/* Provisioning session gate (REQ-WIF-07, design.md §7.1/§7.5, WP-S3-WIF-03).
 *
 * The session has a caller-configured time limit and rejects malformed input.
 * All rule numbers (time limit, length bounds, charset) are UNK-WIF-07 and come
 * only from the policy struct; a policy without them is rejected as
 * unconfigured, never defaulted. This slice embeds no default credential or
 * provisioning key: the optional denylist can only reject candidate inputs,
 * never supply one.
 */

typedef enum {
    WIF_PROV_REJECT_NONE = 0,
    WIF_PROV_REJECT_SESSION_INACTIVE,
    WIF_PROV_REJECT_SESSION_EXPIRED,
    WIF_PROV_REJECT_LEN_BOUNDS,
    WIF_PROV_REJECT_CHARSET,
    WIF_PROV_REJECT_DEFAULT_CRED,
    WIF_PROV_REJECT_SAVE_FAILED,
    WIF_PROV_REJECT_COUNT
} wif_prov_reject_t;

typedef struct {
    const uint8_t *bytes;
    size_t len;
} wif_prov_deny_entry_t;

typedef struct {
    uint64_t session_timeout_ns; /* UNK-WIF-07; required (> 0) */
    size_t min_blob_len;         /* UNK-WIF-07; required (>= 1) */
    size_t max_blob_len;         /* UNK-WIF-07; required (>= min) */
    /* Charset rule for candidate input; UNK-WIF-07, required (NULL =
     * COMMON_ERR_NOT_CONFIGURED). Host tests supply a deterministic predicate. */
    bool (*charset_ok)(const uint8_t *bytes, size_t len, void *ctx);
    void *charset_ctx;
    const wif_prov_deny_entry_t *deny; /* optional caller-supplied denylist */
    size_t deny_count;
} wif_prov_policy_t;

typedef struct {
    wif_sm_t *sm;
    const wif_prov_policy_t *policy; /* borrowed */
    bool active;
    uint64_t deadline_ns;
    uint64_t sessions_opened;
    uint64_t sessions_completed;
    uint64_t sessions_timed_out;
    uint64_t rejects;
} wif_prov_t;

common_status_t wif_prov_policy_valid(const wif_prov_policy_t *policy);
common_status_t wif_prov_init(wif_prov_t *prov, wif_sm_t *sm,
                              const wif_prov_policy_t *policy);

/* Opens a session (UNPROVISIONED -> PROVISIONING), arming deadline = now +
 * session_timeout_ns (saturated). Fails with COMMON_ERR_INVALID_ARG when a
 * session is already open or the SM is not UNPROVISIONED. */
common_status_t wif_prov_session_open(wif_prov_t *prov, uint64_t now_ns);

/* Validates and stores a candidate credential. An expired session is closed
 * first (state returns to UNPROVISIONED, PROV_TIMEOUT logged) and the submit is
 * then rejected with COMMON_ERR_NOT_FOUND. Malformed input is rejected with
 * COMMON_ERR_INVALID_ARG, counted and logged (INPUT_REJECT); nothing is stored.
 * On success the SM moves to CONNECTING and the session closes. */
common_status_t wif_prov_session_submit(wif_prov_t *prov, const wif_cred_blob_t *input,
                                        uint64_t now_ns);

/* Deadline check: closes an expired session (back to UNPROVISIONED, logged
 * PROV_TIMEOUT). Returns COMMON_OK when handled or nothing was due. */
common_status_t wif_prov_session_poll(wif_prov_t *prov, uint64_t now_ns);

/* Closes an open session without storing anything (state back to
 * UNPROVISIONED). Also used before wif_sm_factory_reset(). */
void wif_prov_session_cancel(wif_prov_t *prov);

bool wif_prov_session_active(const wif_prov_t *prov);

#endif
