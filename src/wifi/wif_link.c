#include "wif_link.h"

#include <string.h>

/* Temperature derate hook + version traceability + budget placeholder
 * (REQ-WIF-08/09, SR-10/SR-12). */

common_status_t wif_link_init(wif_link_t *link, wif_sm_t *sm, evt_log_t *log)
{
    if (link == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(link, 0, sizeof(*link));
    if (sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    link->sm = sm;
    link->log = log;
    link->temp_level = WIF_TEMP_LEVEL_UNKNOWN;
    return COMMON_OK;
}

void wif_link_bind_derate_hook(wif_link_t *link, wif_derate_hook_fn_t fn, void *ctx)
{
    if (link == NULL)
        return;
    link->derate_hook = fn;
    link->derate_ctx = ctx;
}

void wif_link_bind_budget_hook(wif_link_t *link, wif_budget_hook_fn_t fn, void *ctx)
{
    if (link == NULL)
        return;
    link->budget_hook = fn;
    link->budget_ctx = ctx;
}

common_status_t wif_link_on_temp_level(wif_link_t *link, wif_temp_level_t level)
{
    if (link == NULL)
        return COMMON_ERR_INVALID_ARG;
    if ((unsigned)level <= (unsigned)WIF_TEMP_LEVEL_UNKNOWN ||
        (unsigned)level >= (unsigned)WIF_TEMP_LEVEL_COUNT) {
        if (link->log != NULL)
            (void)evt_log_emit(link->log, EVT_MOD_WIF, WIF_EVT_ID_TEMP_LEVEL,
                               FAULT_UNKNOWN_EVENT, (uint32_t)level, 0);
        return COMMON_ERR_UNKNOWN_EVENT;
    }

    link->temp_level = level;
    link->temp_events++;
    if (link->log != NULL)
        (void)evt_log_emit(link->log, EVT_MOD_WIF, WIF_EVT_ID_TEMP_LEVEL, FAULT_NONE,
                           (uint32_t)level, 0);
    if (link->derate_hook != NULL) {
        link->derate_calls++;
        link->derate_hook(link->derate_ctx, level);
    }
    return COMMON_OK;
}

common_status_t wif_link_budget_sample(const wif_link_t *link, wif_budget_t *out)
{
    if (link == NULL || out == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    if (link->budget_hook == NULL)
        return COMMON_ERR_NOT_CONFIGURED; /* UNK-WIF-08, SR-12 placeholder */
    return link->budget_hook(link->budget_ctx, out);
}

common_status_t wif_link_export_version(const wif_link_t *link, wif_version_record_t *out)
{
    if (link == NULL || out == NULL || link->sm == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    out->slice_id = "wif-poc-slice";
    /* Baseline directory drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd exists
     * but its contents were not reviewed; defconfig:152 leaves CONFIG_BCMDHD
     * unset (ADR-09). Tagged here for traceability only. */
    out->driver_tag = "bcmdhd";
    out->chip_type = COMMON_UNKNOWN_TAG;    /* UNK-WIF-05 */
    out->firmware_rev = COMMON_UNKNOWN_TAG; /* UNK-WIF-05 */
    out->state = wif_sm_state(link->sm);
    out->temp_level = link->temp_level;
    if (link->sm->cfg != NULL && wif_backoff_cfg_valid(link->sm->cfg) == COMMON_OK) {
        out->backoff_configured = true;
        out->backoff = *link->sm->cfg;
    } else {
        out->backoff_configured = false; /* UNK-WIF-06 */
    }
    return COMMON_OK;
}
