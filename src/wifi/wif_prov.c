#include "wif_prov.h"

#include <string.h>

/* Provisioning session gate (REQ-WIF-07). Pure logic: deadline checks use the
 * caller's now_ns, submission rejects never touch storage until every rule
 * passed, and rejected bytes are never logged (only reason codes). */

static uint64_t sat_add(uint64_t a, uint64_t b)
{
    if (b > UINT64_MAX - a)
        return UINT64_MAX;
    return a + b;
}

static void sm_log(wif_sm_t *sm, uint32_t event_id, fault_code_t fault, uint32_t a0, uint32_t a1)
{
    if (sm != NULL && sm->log != NULL)
        (void)evt_log_emit(sm->log, EVT_MOD_WIF, event_id, fault, a0, a1);
}

common_status_t wif_prov_policy_valid(const wif_prov_policy_t *policy)
{
    if (policy == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (policy->session_timeout_ns == 0)
        return COMMON_ERR_NOT_CONFIGURED;
    if (policy->min_blob_len == 0 || policy->max_blob_len < policy->min_blob_len)
        return COMMON_ERR_INVALID_ARG;
    if (policy->charset_ok == NULL)
        return COMMON_ERR_NOT_CONFIGURED;
    if (policy->deny_count > 0 && policy->deny == NULL)
        return COMMON_ERR_INVALID_ARG;
    for (size_t i = 0; i < policy->deny_count; ++i) {
        if (policy->deny[i].bytes == NULL || policy->deny[i].len == 0)
            return COMMON_ERR_INVALID_ARG;
    }
    return COMMON_OK;
}

common_status_t wif_prov_init(wif_prov_t *prov, wif_sm_t *sm,
                              const wif_prov_policy_t *policy)
{
    if (prov == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(prov, 0, sizeof(*prov));
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    common_status_t valid = wif_prov_policy_valid(policy);
    if (valid != COMMON_OK)
        return valid;
    prov->sm = sm;
    prov->policy = policy;
    return COMMON_OK;
}

static void close_expired(wif_prov_t *prov)
{
    wif_sm_t *sm = prov->sm;
    prov->active = false;
    prov->sessions_timed_out++;
    (void)wif_sm_provisioning_abort(sm, FAULT_TIMEOUT);
    sm_log(sm, WIF_EVT_ID_PROV_TIMEOUT, FAULT_TIMEOUT, 1, 0);
}

common_status_t wif_prov_session_open(wif_prov_t *prov, uint64_t now_ns)
{
    if (prov == NULL || prov->sm == NULL || prov->policy == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (prov->active)
        return COMMON_ERR_INVALID_ARG;

    common_status_t st = wif_sm_provisioning_begin(prov->sm);
    if (st != COMMON_OK)
        return st;

    prov->active = true;
    prov->deadline_ns = sat_add(now_ns, prov->policy->session_timeout_ns);
    prov->sessions_opened++;
    return COMMON_OK;
}

static common_status_t reject(wif_prov_t *prov, wif_prov_reject_t reason)
{
    prov->rejects++;
    wif_sm_note_input_reject(prov->sm, (uint32_t)reason);
    return COMMON_ERR_INVALID_ARG;
}

common_status_t wif_prov_session_submit(wif_prov_t *prov, const wif_cred_blob_t *input,
                                        uint64_t now_ns)
{
    if (prov == NULL || prov->sm == NULL || prov->policy == NULL || input == NULL)
        return COMMON_ERR_INVALID_ARG;

    if (!prov->active) {
        prov->rejects++;
        wif_sm_note_input_reject(prov->sm, (uint32_t)WIF_PROV_REJECT_SESSION_INACTIVE);
        return COMMON_ERR_NOT_FOUND;
    }
    if (now_ns >= prov->deadline_ns) {
        close_expired(prov);
        prov->rejects++;
        wif_sm_note_input_reject(prov->sm, (uint32_t)WIF_PROV_REJECT_SESSION_EXPIRED);
        return COMMON_ERR_NOT_FOUND;
    }

    const wif_prov_policy_t *policy = prov->policy;
    if (wif_cred_blob_check(input) != COMMON_OK)
        return reject(prov, WIF_PROV_REJECT_LEN_BOUNDS);
    if (input->len < policy->min_blob_len || input->len > policy->max_blob_len)
        return reject(prov, WIF_PROV_REJECT_LEN_BOUNDS);
    if (!policy->charset_ok(input->bytes, input->len, policy->charset_ctx))
        return reject(prov, WIF_PROV_REJECT_CHARSET);
    for (size_t i = 0; i < policy->deny_count; ++i) {
        const wif_prov_deny_entry_t *d = &policy->deny[i];
        if (d->len == input->len && memcmp(d->bytes, input->bytes, d->len) == 0)
            return reject(prov, WIF_PROV_REJECT_DEFAULT_CRED);
    }

    wif_sm_t *sm = prov->sm;
    common_status_t st = wif_cred_store_save(sm->cred, input);
    sm->stats.cred_ops++;
    sm_log(sm, WIF_EVT_ID_CRED_OP, (st == COMMON_OK) ? FAULT_NONE : FAULT_HAL, 2,
           (uint32_t)st);
    if (st != COMMON_OK) {
        prov->rejects++;
        wif_sm_note_input_reject(sm, (uint32_t)WIF_PROV_REJECT_SAVE_FAILED);
        return st;
    }

    prov->active = false;
    prov->sessions_completed++;
    return wif_sm_provisioned(sm, now_ns);
}

common_status_t wif_prov_session_poll(wif_prov_t *prov, uint64_t now_ns)
{
    if (prov == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (!prov->active)
        return COMMON_OK;
    if (now_ns < prov->deadline_ns)
        return COMMON_OK;
    close_expired(prov);
    return COMMON_OK;
}

void wif_prov_session_cancel(wif_prov_t *prov)
{
    if (prov == NULL || !prov->active)
        return;
    prov->active = false;
    (void)wif_sm_provisioning_abort(prov->sm, FAULT_NONE);
}

bool wif_prov_session_active(const wif_prov_t *prov)
{
    return (prov != NULL) && prov->active;
}
