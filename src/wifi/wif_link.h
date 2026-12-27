#ifndef WIF_LINK_H
#define WIF_LINK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"
#include "wif_types.h"

/* Temperature derate hook, version traceability and budget placeholder
 * (REQ-WIF-08/09, SR-10/SR-12; WP-S3-WIF-04).
 *
 * Derate: BAT is the single authority for temperature thresholds (SR-10); WIF
 * only consumes the published level and calls a hook. No threshold, reduction
 * value or throughput number exists in this slice (UNK-BAT-06, UNK-WIF-08).
 * The level enum mirrors the thermal levels named in design.md §9.1.
 */

typedef enum {
    WIF_TEMP_LEVEL_UNKNOWN = 0,
    WIF_TEMP_LEVEL_NORMAL,
    WIF_TEMP_LEVEL_WARN,
    WIF_TEMP_LEVEL_CRITICAL,
    WIF_TEMP_LEVEL_COUNT
} wif_temp_level_t;

typedef void (*wif_derate_hook_fn_t)(void *ctx, wif_temp_level_t level);

/* Budget carrier (UNK-WIF-08): placeholder only. `known` stays false and the
 * value fields stay zero until a hook supplies sourced numbers; no unit is
 * implied here. */
typedef struct {
    bool known;
    uint64_t throughput;
    uint64_t power;
    uint64_t coexistence;
} wif_budget_t;

typedef common_status_t (*wif_budget_hook_fn_t)(void *ctx, wif_budget_t *out);

typedef struct {
    wif_sm_t *sm;   /* borrowed */
    evt_log_t *log; /* optional */
    wif_temp_level_t temp_level;
    wif_derate_hook_fn_t derate_hook;
    void *derate_ctx;
    wif_budget_hook_fn_t budget_hook;
    void *budget_ctx;
    uint64_t temp_events;
    uint64_t derate_calls;
} wif_link_t;

typedef struct {
    const char *slice_id;    /* PoC slice identifier, not a firmware release */
    const char *driver_tag;  /* baseline driver directory name; internals unreviewed */
    const char *chip_type;   /* UNK-WIF-05 -> COMMON_UNKNOWN_TAG */
    const char *firmware_rev; /* UNK-WIF-05 -> COMMON_UNKNOWN_TAG */
    bool backoff_configured; /* UNK-WIF-06 */
    wif_backoff_cfg_t backoff; /* zeroed when unconfigured */
    wif_state_t state;
    wif_temp_level_t temp_level;
} wif_version_record_t;

common_status_t wif_link_init(wif_link_t *link, wif_sm_t *sm, evt_log_t *log);
void wif_link_bind_derate_hook(wif_link_t *link, wif_derate_hook_fn_t fn, void *ctx);
void wif_link_bind_budget_hook(wif_link_t *link, wif_budget_hook_fn_t fn, void *ctx);

/* Consumes one BAT temperature-level event. WIF applies no threshold: the
 * level is taken as published and forwarded to the derate hook (also on
 * NORMAL, so a subscriber can release a derate). UNKNOWN/out-of-range levels
 * are ignored and return COMMON_ERR_UNKNOWN_EVENT. */
common_status_t wif_link_on_temp_level(wif_link_t *link, wif_temp_level_t level);

/* Samples the budget hook; with no hook bound this reports unconfigured
 * (UNK-WIF-08) rather than zeros that could be misread as a sourced budget. */
common_status_t wif_link_budget_sample(const wif_link_t *link, wif_budget_t *out);

/* Exports the traceability record (REQ-WIF-08). Unsourced fields carry
 * COMMON_UNKNOWN_TAG; nothing here claims a product version or chip model. */
common_status_t wif_link_export_version(const wif_link_t *link, wif_version_record_t *out);

#endif
