#include "aud_types.h"

#include <string.h>

/* Gain map lookup (WP-S3-AUD-02, REQ-AUD-02/05, design.md §4.3/§4.5/§4.6).
 *
 * Control gear -> opaque codec step, looked up in a sourced table. The built-in
 * table is empty (UNK-AUD-05); a sourced table enters through init/bind (the
 * injection seam mirrors the LED policy-table bind introduced by FU-LED-01) and
 * every row must name its codec assumption (ADR-06) and source column.
 * Out-of-range gears clamp to the nearest boundary row and are counted. */

static aud_gain_tbl_t resolve_tbl(const aud_gain_tbl_t *tbl)
{
    aud_gain_tbl_t t;
    if (tbl != NULL) {
        t.entries = tbl->entries;
        t.count = tbl->count;
    } else {
        t.entries = aud_gain_default_entries;
        t.count = aud_gain_default_count;
    }
    return t;
}

static bool non_empty_str(const char *s)
{
    return s != NULL && s[0] != '\0';
}

aud_status_t aud_gain_tbl_valid(const aud_gain_tbl_t *tbl)
{
    aud_gain_tbl_t t = resolve_tbl(tbl);
    if (t.count == 0)
        return AUD_ERR_NOT_CONFIGURED; /* UNK-AUD-05: no row sourced yet */
    if (t.entries == NULL)
        return AUD_ERR_INVALID_ARG;

    for (size_t i = 0; i < t.count; ++i) {
        const aud_gain_entry_t *e = &t.entries[i];
        if (e->tier == AUD_GAIN_TIER_UNKNOWN || e->codec_step == AUD_CODEC_STEP_UNKNOWN)
            return AUD_ERR_INVALID_ARG;
        if (!non_empty_str(e->codec) || !non_empty_str(e->source))
            return AUD_ERR_INVALID_ARG; /* codec tag + source column are mandatory */
        if (i > 0 && e->tier <= t.entries[i - 1].tier)
            return AUD_ERR_INVALID_ARG; /* strictly ascending, unique tiers */
    }
    return AUD_OK;
}

aud_status_t aud_gain_map_init(aud_gain_map_t *map, const aud_gain_tbl_t *tbl, evt_log_t *log)
{
    if (map == NULL)
        return AUD_ERR_INVALID_ARG;
    aud_status_t valid = aud_gain_tbl_valid(tbl);
    if (valid == AUD_ERR_INVALID_ARG)
        return valid;

    memset(map, 0, sizeof(*map));
    map->tbl = tbl;
    map->log = log;
    return AUD_OK;
}

aud_status_t aud_gain_map_bind(aud_gain_map_t *map, const aud_gain_tbl_t *tbl)
{
    if (map == NULL)
        return AUD_ERR_INVALID_ARG;
    aud_status_t valid = aud_gain_tbl_valid(tbl);
    if (valid == AUD_ERR_INVALID_ARG)
        return valid; /* malformed table: binding unchanged */
    map->tbl = tbl;
    return AUD_OK;
}

static void log_emit(aud_gain_map_t *map, aud_log_event_t id, fault_code_t fault,
                     uint32_t arg0, uint32_t arg1)
{
    if (map->log != NULL)
        (void)evt_log_emit(map->log, EVT_MOD_AUD, (uint32_t)id, fault, arg0, arg1);
}

aud_status_t aud_gain_map_lookup(aud_gain_map_t *map, aud_gain_tier_t tier,
                                 aud_gain_result_t *out)
{
    if (map == NULL || out == NULL || tier == AUD_GAIN_TIER_UNKNOWN)
        return AUD_ERR_INVALID_ARG;

    out->outcome = AUD_GAIN_APPLY_UNCONFIGURED;
    out->codec_step = AUD_CODEC_STEP_UNKNOWN;
    out->applied_tier = AUD_GAIN_TIER_UNKNOWN;

    aud_gain_tbl_t t = resolve_tbl(map->tbl);
    map->lookups++;
    if (t.entries == NULL || t.count == 0) {
        map->not_configured++;
        log_emit(map, AUD_EVT_ID_GAIN_UNCONFIGURED, FAULT_NOT_CONFIGURED,
                 (uint32_t)tier, (uint32_t)AUD_GAIN_TIER_UNKNOWN);
        return AUD_ERR_NOT_CONFIGURED;
    }

    size_t idx = 0;
    bool clamped = false;
    if (tier < t.entries[0].tier) {
        idx = 0;
        clamped = true;
    } else if (tier > t.entries[t.count - 1].tier) {
        idx = t.count - 1;
        clamped = true;
    } else {
        /* floor lookup: greatest row with row.tier <= tier (rows are ascending) */
        for (size_t i = 0; i < t.count; ++i) {
            if (t.entries[i].tier <= tier)
                idx = i;
            else
                break;
        }
    }

    const aud_gain_entry_t *row = &t.entries[idx];
    out->codec_step = row->codec_step;
    out->applied_tier = row->tier;
    if (clamped) {
        out->outcome = AUD_GAIN_APPLY_CLAMPED;
        map->clamped++;
        log_emit(map, AUD_EVT_ID_GAIN_CLAMP, FAULT_INVALID_ARG,
                 (uint32_t)tier, (uint32_t)row->tier);
    } else {
        out->outcome = AUD_GAIN_APPLY_OK;
    }
    return AUD_OK;
}
