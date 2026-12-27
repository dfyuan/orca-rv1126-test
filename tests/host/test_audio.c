#include "test_harness.h"

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <string.h>

#include "audio/aud_ops.h"
#include "audio/aud_sm.h"
#include "audio/aud_types.h"
#include "common/evt_log.h"
#include "common/fault_inject.h"

/* AUD unit tests (UT-AUD-01..05, trace.md §2).
 * Every tier/step/retry/capacity value here is an injected test vector, not a
 * source-derived product value (UNK-AUD-05/06/07 remain open). */

/* ---------- UT-AUD-01: gain map boundary + clamp ---------- */

static const aud_gain_entry_t k_test_gain_rows[] = {
    { 10u, 100u, "test-codec", "test-vector" },
    { 20u, 200u, "test-codec", "test-vector" },
    { 30u, 300u, "test-codec", "test-vector" },
};
static const aud_gain_tbl_t k_test_gain_tbl = {
    k_test_gain_rows,
    sizeof(k_test_gain_rows) / sizeof(k_test_gain_rows[0]),
};

static void test_ut_aud_01(void)
{
    /* Built-in table is intentionally empty (UNK-AUD-05). */
    TF_REQUIRE(aud_gain_default_count == 0);
    TF_REQUIRE(aud_gain_tbl_valid(NULL) == AUD_ERR_NOT_CONFIGURED);

    evt_log_line_t log_store[16];
    evt_log_t log;
    evt_log_init(&log, log_store, 16);

    aud_gain_map_t map;
    TF_REQUIRE(aud_gain_map_init(&map, NULL, &log) == AUD_OK);
    aud_gain_result_t res;
    TF_REQUIRE(aud_gain_map_lookup(&map, 15u, &res) == AUD_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_UNCONFIGURED);
    TF_REQUIRE(res.codec_step == AUD_CODEC_STEP_UNKNOWN);
    TF_REQUIRE(res.applied_tier == AUD_GAIN_TIER_UNKNOWN);
    TF_REQUIRE(map.lookups == 1 && map.not_configured == 1);
    TF_REQUIRE(evt_log_count(&log) == 1);
    TF_REQUIRE(evt_log_at(&log, 0)->event_id == AUD_EVT_ID_GAIN_UNCONFIGURED);
    TF_REQUIRE(evt_log_at(&log, 0)->fault == FAULT_NOT_CONFIGURED);

    /* Malformed tables are rejected with INVALID_ARG. */
    static const aud_gain_entry_t row_unknown_tier[] = {
        { AUD_GAIN_TIER_UNKNOWN, 100u, "c", "s" } };
    static const aud_gain_entry_t row_unknown_step[] = {
        { 10u, AUD_CODEC_STEP_UNKNOWN, "c", "s" } };
    static const aud_gain_entry_t row_no_codec[] = { { 10u, 100u, "", "s" } };
    static const aud_gain_entry_t row_no_source[] = { { 10u, 100u, "c", "" } };
    static const aud_gain_entry_t rows_desc[] = {
        { 20u, 200u, "c", "s" }, { 10u, 100u, "c", "s" } };
    static const aud_gain_entry_t rows_dup[] = {
        { 10u, 100u, "c", "s" }, { 10u, 200u, "c", "s" } };
    const aud_gain_tbl_t bad[] = {
        { row_unknown_tier, 1 }, { row_unknown_step, 1 }, { row_no_codec, 1 },
        { row_no_source, 1 },     { rows_desc, 2 },        { rows_dup, 2 },
        { NULL, 1 },
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
        TF_REQUIRE(aud_gain_tbl_valid(&bad[i]) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_gain_tbl_valid(&k_test_gain_tbl) == AUD_OK);
    TF_REQUIRE(aud_gain_map_init(NULL, &k_test_gain_tbl, NULL) == AUD_ERR_INVALID_ARG);

    /* Malformed bind leaves the previous binding unchanged. */
    TF_REQUIRE(aud_gain_map_init(&map, &k_test_gain_tbl, &log) == AUD_OK);
    TF_REQUIRE(map.tbl == &k_test_gain_tbl);
    TF_REQUIRE(aud_gain_map_bind(&map, &bad[4]) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(map.tbl == &k_test_gain_tbl);
    TF_REQUIRE(aud_gain_map_bind(NULL, &k_test_gain_tbl) == AUD_ERR_INVALID_ARG);

    /* Exact, between-row (floor) and clamped lookups. */
    TF_REQUIRE(aud_gain_map_lookup(&map, 10u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_OK && res.codec_step == 100u &&
               res.applied_tier == 10u);
    TF_REQUIRE(aud_gain_map_lookup(&map, 15u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_OK && res.codec_step == 100u &&
               res.applied_tier == 10u);
    TF_REQUIRE(aud_gain_map_lookup(&map, 20u, &res) == AUD_OK);
    TF_REQUIRE(res.codec_step == 200u && res.applied_tier == 20u);
    TF_REQUIRE(aud_gain_map_lookup(&map, 25u, &res) == AUD_OK);
    TF_REQUIRE(res.codec_step == 200u && res.applied_tier == 20u);
    TF_REQUIRE(aud_gain_map_lookup(&map, 30u, &res) == AUD_OK);
    TF_REQUIRE(res.codec_step == 300u && res.applied_tier == 30u);

    TF_REQUIRE(aud_gain_map_lookup(&map, 5u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_CLAMPED && res.codec_step == 100u &&
               res.applied_tier == 10u);
    TF_REQUIRE(aud_gain_map_lookup(&map, 40u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_CLAMPED && res.codec_step == 300u &&
               res.applied_tier == 30u);
    TF_REQUIRE(map.clamped == 2);
    TF_REQUIRE(aud_gain_map_lookup(&map, AUD_GAIN_TIER_UNKNOWN, &res) ==
               AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_gain_map_lookup(NULL, 10u, &res) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_gain_map_lookup(&map, 10u, NULL) == AUD_ERR_INVALID_ARG);

    /* GAIN_CLAMP log carries requested/applied tiers. */
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 2);
    TF_REQUIRE(ln != NULL && ln->event_id == AUD_EVT_ID_GAIN_CLAMP &&
               ln->fault == FAULT_INVALID_ARG);
    TF_REQUIRE(ln->arg0 == 5u && ln->arg1 == 10u);

    /* NULL binding restores the default (empty) table. */
    TF_REQUIRE(aud_gain_map_bind(&map, NULL) == AUD_OK);
    TF_REQUIRE(aud_gain_map_lookup(&map, 15u, &res) == AUD_ERR_NOT_CONFIGURED);

    /* Integration with the state machine apply_gain path. */
    aud_hal_mock_t mock;
    aud_hal_mock_init(&mock);
    static const uint8_t params[1] = { 0x01 }; /* opaque test-vector params */
    aud_sm_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.ops = aud_hal_mock_ops();
    cfg.ops_ctx = &mock;
    cfg.codec_cfg.params = params;
    cfg.codec_cfg.params_size = sizeof(params);
    cfg.retry_limit = 1u; /* test vector */
    aud_sm_t sm;
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_apply_gain(&sm, 15u, &res) == AUD_ERR_NOT_CONFIGURED);
    TF_REQUIRE(sm.gain_map == NULL);
    TF_REQUIRE(aud_gain_map_bind(&map, &k_test_gain_tbl) == AUD_OK);
    sm.gain_map = &map;
    res.outcome = AUD_GAIN_APPLY_COUNT;
    TF_REQUIRE(aud_sm_apply_gain(&sm, 15u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_OK && res.applied_tier == 10u &&
               res.codec_step == 100u);
    TF_REQUIRE(mock.last_gain_step == 100u);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_SET_GAIN] == 1);
    TF_REQUIRE(aud_sm_apply_gain(&sm, 40u, &res) == AUD_OK);
    TF_REQUIRE(res.outcome == AUD_GAIN_APPLY_CLAMPED && res.codec_step == 300u);
    TF_REQUIRE(mock.last_gain_step == 300u);
    TF_REQUIRE(aud_sm_apply_gain(&sm, AUD_GAIN_TIER_UNKNOWN, &res) ==
               AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_sm_apply_gain(&sm, 15u, NULL) == AUD_OK);
    TF_REQUIRE(aud_sm_close(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_apply_gain(&sm, 15u, &res) == AUD_ERR_STATE);
}

/* ---------- UT-AUD-02: ring buffer full/empty/wrap ---------- */

static void test_ut_aud_02(void)
{
    aud_ring_t ring;
    uint32_t storage[3]; /* test vector capacity 3 */
    TF_REQUIRE(aud_ring_init(&ring, storage, sizeof(uint32_t), 3u, AUD_OVERFLOW_REJECT) ==
               AUD_OK);
    uint32_t v = 0;

    /* Invalid arguments. */
    TF_REQUIRE(aud_ring_init(NULL, storage, 4, 3, AUD_OVERFLOW_REJECT) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_init(&ring, NULL, 4, 3, AUD_OVERFLOW_REJECT) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_init(&ring, storage, 0, 3, AUD_OVERFLOW_REJECT) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_init(&ring, storage, 4, 0, AUD_OVERFLOW_REJECT) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_init(&ring, storage, 4, 3, AUD_OVERFLOW_COUNT) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_init(&ring, storage, sizeof(uint32_t), 3u, AUD_OVERFLOW_REJECT) ==
               AUD_OK);
    TF_REQUIRE(aud_ring_push(&ring, NULL) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_push(NULL, &v) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_pop(&ring, NULL) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ring_pop(NULL, &v) == AUD_ERR_INVALID_ARG);

    /* REJECT policy: full ring rejects and counts overflow. */
    for (uint32_t i = 1; i <= 3; ++i) {
        TF_REQUIRE(aud_ring_push(&ring, &i) == AUD_OK);
    }
    TF_REQUIRE(aud_ring_count(&ring) == 3);
    uint32_t four = 4;
    TF_REQUIRE(aud_ring_push(&ring, &four) == AUD_ERR_FULL);
    aud_ring_stats_t st = aud_ring_stats(&ring);
    TF_REQUIRE(st.pushes == 3 && st.overflow == 1 && st.evicted == 0 && st.depth == 3);
    TF_REQUIRE(st.capacity == 3 && st.policy == AUD_OVERFLOW_REJECT);
    for (uint32_t i = 1; i <= 3; ++i) {
        v = 0;
        TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_OK);
        TF_REQUIRE(v == i);
    }
    TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_ERR_EMPTY);
    TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_ERR_EMPTY);
    st = aud_ring_stats(&ring);
    TF_REQUIRE(st.pops == 3 && st.underflow == 2 && st.depth == 0);

    /* Producer index wrap is counted. */
    uint32_t nine = 9;
    TF_REQUIRE(aud_ring_push(&ring, &nine) == AUD_OK);
    st = aud_ring_stats(&ring);
    TF_REQUIRE(st.wraps == 1);
    TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_OK && v == 9);

    /* DROP_OLDEST policy: evicts the oldest element while full. */
    TF_REQUIRE(aud_ring_init(&ring, storage, sizeof(uint32_t), 3u,
                             AUD_OVERFLOW_DROP_OLDEST) == AUD_OK);
    for (uint32_t i = 1; i <= 3; ++i)
        TF_REQUIRE(aud_ring_push(&ring, &i) == AUD_OK);
    for (uint32_t i = 4; i <= 5; ++i)
        TF_REQUIRE(aud_ring_push(&ring, &i) == AUD_OK);
    st = aud_ring_stats(&ring);
    TF_REQUIRE(st.pushes == 5 && st.overflow == 2 && st.evicted == 2 && st.depth == 3);
    TF_REQUIRE(st.wraps == 1);
    for (uint32_t want = 3; want <= 5; ++want) {
        v = 0;
        TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_OK);
        TF_REQUIRE(v == want);
    }
    TF_REQUIRE(aud_ring_pop(&ring, &v) == AUD_ERR_EMPTY);

    TF_REQUIRE(strcmp(aud_overflow_policy_name(AUD_OVERFLOW_DROP_OLDEST), "DROP_OLDEST") == 0);
    TF_REQUIRE(strcmp(aud_overflow_policy_name(AUD_OVERFLOW_REJECT), "REJECT") == 0);
    TF_REQUIRE(strcmp(aud_overflow_policy_name(AUD_OVERFLOW_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(aud_ring_count(NULL) == 0);
    aud_ring_stats_t z = aud_ring_stats(NULL);
    TF_REQUIRE(z.capacity == 0 && z.pushes == 0);
}

/* ---------- UT-AUD-03: mute / closed observability ---------- */

typedef struct {
    aud_evt_t items[32];
    size_t count;
} evt_recorder_t;

static void record_evt(void *ctx, const aud_evt_t *evt)
{
    evt_recorder_t *r = ctx;
    if (r->count < sizeof(r->items) / sizeof(r->items[0]))
        r->items[r->count++] = *evt;
}

static void test_ut_aud_03(void)
{
    aud_hal_mock_t mock;
    aud_hal_mock_init(&mock);
    static const uint8_t params[1] = { 0x5A }; /* opaque test-vector params */
    evt_recorder_t rec;
    memset(&rec, 0, sizeof(rec));
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    aud_sm_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.ops = aud_hal_mock_ops();
    cfg.ops_ctx = &mock;
    cfg.codec_cfg.params = params;
    cfg.codec_cfg.params_size = sizeof(params);
    cfg.retry_limit = 1u; /* test vector */
    cfg.log = &log;
    cfg.on_evt = record_evt;
    cfg.on_evt_ctx = &rec;

    aud_sm_t sm;
    TF_REQUIRE(aud_sm_init(NULL, &cfg) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_sm_init(&sm, NULL) == AUD_ERR_INVALID_ARG);

    /* Init validation failures leave a safe, unusable machine. */
    aud_sm_cfg_t bad = cfg;
    bad.retry_limit = AUD_RETRY_UNSET;
    TF_REQUIRE(aud_sm_init(&sm, &bad) == AUD_ERR_NOT_CONFIGURED);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_IDLE);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(aud_sm_is_closed(&sm) == true);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_ERR_NOT_CONFIGURED);
    bad = cfg;
    bad.codec_cfg.params = NULL;
    TF_REQUIRE(aud_sm_init(&sm, &bad) == AUD_ERR_NOT_CONFIGURED);
    bad = cfg;
    bad.codec_cfg.params_size = 0;
    TF_REQUIRE(aud_sm_init(&sm, &bad) == AUD_ERR_NOT_CONFIGURED);
    bad = cfg;
    bad.ops = NULL;
    TF_REQUIRE(aud_sm_init(&sm, &bad) == AUD_ERR_INVALID_ARG);
    aud_ops_t partial = *aud_hal_mock_ops();
    partial.set_gain_step = NULL;
    bad = cfg;
    bad.ops = &partial;
    TF_REQUIRE(aud_sm_init(&sm, &bad) == AUD_ERR_NOT_CONFIGURED);
    TF_REQUIRE(aud_ops_valid(NULL) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_ops_valid(&partial) == AUD_ERR_NOT_CONFIGURED);
    TF_REQUIRE(aud_ops_valid(aud_hal_mock_ops()) == AUD_OK);

    /* Normal lifecycle with observable events. */
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_IDLE);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(aud_sm_is_closed(&sm) == true);
    TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_ERR_STATE); /* closed */
    TF_REQUIRE(aud_sm_stats(&sm).rejected == 1);
    uint32_t elem = 0;
    TF_REQUIRE(aud_sm_pull(&sm, &elem) == AUD_ERR_STATE);
    TF_REQUIRE(aud_sm_pull(NULL, &elem) == AUD_ERR_INVALID_ARG);
    TF_REQUIRE(aud_sm_pull(&sm, NULL) == AUD_ERR_INVALID_ARG);

    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_READY);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(aud_sm_is_closed(&sm) == false);
    TF_REQUIRE(mock.opened == true && mock.muted == true);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_ERR_STATE);
    TF_REQUIRE(rec.count >= 2);
    const aud_evt_t *last = &rec.items[rec.count - 1];
    TF_REQUIRE(last->kind == AUD_EVT_KIND_CLOSED && last->state == AUD_STATE_READY &&
               last->muted == true && last->closed == false);

    /* Mute change is observable and idempotent repeats do not call HAL. */
    uint32_t mute_calls_before = mock.calls[AUD_HAL_OP_SET_MUTE];
    TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_OK);
    TF_REQUIRE(mock.muted == false);
    TF_REQUIRE(aud_sm_is_muted(&sm) == false);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_SET_MUTE] == mute_calls_before + 1);
    last = &rec.items[rec.count - 1];
    TF_REQUIRE(last->kind == AUD_EVT_KIND_MUTE && last->muted == false &&
               last->arg == 0u && last->state == AUD_STATE_READY);
    TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_OK);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_SET_MUTE] == mute_calls_before + 1);

    TF_REQUIRE(aud_sm_start(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_RECORDING);
    TF_REQUIRE(mock.started == true);
    TF_REQUIRE(aud_sm_close(&sm) == AUD_ERR_STATE);
    TF_REQUIRE(aud_sm_stop(&sm) == AUD_OK); /* no ring -> straight to READY */
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_READY);
    TF_REQUIRE(mock.started == false);

    TF_REQUIRE(aud_sm_set_mute(&sm, true) == AUD_OK);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(aud_sm_close(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_IDLE);
    TF_REQUIRE(aud_sm_is_closed(&sm) == true);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(mock.opened == false);
    last = &rec.items[rec.count - 1];
    TF_REQUIRE(last->kind == AUD_EVT_KIND_CLOSED && last->closed == true);

    aud_sm_stats_t st = aud_sm_stats(&sm);
    TF_REQUIRE(st.state_changes == 5 && st.mute_changes == 2 && st.events == 9);
    TF_REQUIRE(evt_log_count(&log) > 0);
    TF_REQUIRE(evt_log_at(&log, evt_log_count(&log) - 1)->module == EVT_MOD_AUD);
    TF_REQUIRE(evt_log_at(&log, evt_log_count(&log) - 1)->event_id ==
               (uint32_t)AUD_EVT_ID_CLOSED);

    /* State names and NULL-handle safety. */
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_IDLE), "IDLE") == 0);
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_READY), "READY") == 0);
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_RECORDING), "RECORDING") == 0);
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_STOPPING), "STOPPING") == 0);
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_ERROR), "ERROR") == 0);
    TF_REQUIRE(strcmp(aud_state_name(AUD_STATE_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(aud_sm_state(NULL) == AUD_STATE_ERROR);
    TF_REQUIRE(aud_sm_is_muted(NULL) == true);
    TF_REQUIRE(aud_sm_is_closed(NULL) == true);
    TF_REQUIRE(aud_sm_last_fault(NULL) == FAULT_INVALID_ARG);
    TF_REQUIRE(aud_sm_stats(NULL).events == 0);
    TF_REQUIRE(aud_ops_valid(aud_hal_mock_ops()) == AUD_OK);
}

/* ---------- UT-AUD-04: bounded retry / ERROR recovery ---------- */

static void test_ut_aud_04(void)
{
    aud_hal_mock_t mock;
    aud_hal_mock_init(&mock);
    static const uint8_t params[1] = { 0x33 }; /* opaque test-vector params */
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);

    fault_inject_point_t slots[8];
    fault_inject_registry_t reg;
    fault_inject_registry_init(&reg, slots, 8);

    aud_sm_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.ops = aud_hal_mock_ops();
    cfg.ops_ctx = &mock;
    cfg.codec_cfg.params = params;
    cfg.codec_cfg.params_size = sizeof(params);
    cfg.retry_limit = 2u; /* test vector: 1 + 2 = 3 attempts */
    cfg.log = &log;
    cfg.inject_reg = &reg;

    aud_sm_t sm;
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);

    /* Two NACKs then ACK: bounded retry recovers within budget. */
    aud_hal_mock_nack(&mock, AUD_HAL_OP_OPEN, 2);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_READY);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_OPEN] == 3);
    TF_REQUIRE(mock.nacks[AUD_HAL_OP_OPEN] == 2);
    aud_sm_stats_t st = aud_sm_stats(&sm);
    TF_REQUIRE(st.hal_calls == 4); /* 3 open attempts + 1 set_mute */
    TF_REQUIRE(st.hal_failures == 2 && st.hal_retries == 2);
    TF_REQUIRE(st.error_entries == 0);
    TF_REQUIRE(aud_sm_state(&sm) != AUD_STATE_ERROR);

    /* Log carries one HAL_RETRY per failed attempt with op + 1-based index. */
    size_t retry_lines = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        const evt_log_line_t *ln = evt_log_at(&log, i);
        if (ln->event_id == (uint32_t)AUD_EVT_ID_HAL_RETRY) {
            retry_lines++;
            TF_REQUIRE(ln->fault == FAULT_HAL);
            TF_REQUIRE(ln->arg0 == (uint32_t)AUD_HAL_OP_OPEN);
            TF_REQUIRE(ln->arg1 == (uint32_t)retry_lines);
        }
    }
    TF_REQUIRE(retry_lines == 2);
    TF_REQUIRE(aud_sm_close(&sm) == AUD_OK);

    /* Budget spent: ERROR, fault recorded, muted, bounded number of attempts. */
    aud_hal_mock_init(&mock);
    evt_log_init(&log, log_store, 64);
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    aud_hal_mock_nack(&mock, AUD_HAL_OP_OPEN, AUD_HAL_NACK_ALWAYS);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_ERR_HAL);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_ERROR);
    TF_REQUIRE(aud_sm_is_closed(&sm) == true);
    TF_REQUIRE(aud_sm_is_muted(&sm) == true);
    TF_REQUIRE(aud_sm_last_fault(&sm) == FAULT_HAL);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_OPEN] == 3);
    st = aud_sm_stats(&sm);
    TF_REQUIRE(st.hal_calls == 3 && st.hal_failures == 3 && st.hal_retries == 2);
    TF_REQUIRE(st.error_entries == 1);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_ERR_HAL); /* stays bounded, no retry growth */
    TF_REQUIRE(mock.calls[AUD_HAL_OP_OPEN] == 6);

    /* Recovery is an explicit new open command after the fault clears. */
    aud_hal_mock_nack(&mock, AUD_HAL_OP_OPEN, 0);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_READY);
    TF_REQUIRE(aud_sm_last_fault(&sm) == FAULT_NONE);
    TF_REQUIRE(aud_sm_stats(&sm).error_entries == 1);

    /* Retry via shared injection registry (injection point aud.open). */
    aud_hal_mock_init(&mock);
    fault_inject_registry_init(&reg, slots, 8);
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    fault_inject_point_t *open_point = fault_inject_find(&reg, AUD_INJECT_OPEN);
    TF_REQUIRE(open_point != NULL);
    fault_inject_arm(open_point, FAULT_HAL, 1);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_OPEN] == 1); /* injected failure is not a HAL call */
    TF_REQUIRE(aud_sm_stats(&sm).hal_failures == 1);
    TF_REQUIRE(aud_sm_stats(&sm).hal_retries == 1);
    TF_REQUIRE(aud_sm_close(&sm) == AUD_OK);

    /* retry_limit 0 means exactly one attempt. */
    aud_hal_mock_init(&mock);
    cfg.retry_limit = 0u;
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    aud_hal_mock_nack(&mock, AUD_HAL_OP_OPEN, 1);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_ERR_HAL);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_OPEN] == 1);
    TF_REQUIRE(aud_sm_stats(&sm).hal_retries == 0);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_ERROR);

    /* Failure on set_mute while READY also enters ERROR after the budget. */
    aud_hal_mock_init(&mock);
    cfg.retry_limit = 1u;
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    aud_hal_mock_nack(&mock, AUD_HAL_OP_SET_MUTE, AUD_HAL_NACK_ALWAYS);
    TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_ERR_HAL);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_ERROR);
    TF_REQUIRE(mock.calls[AUD_HAL_OP_SET_MUTE] == 3); /* 1 at open + 2 attempts */
    TF_REQUIRE(aud_sm_last_fault(&sm) == FAULT_HAL);
}

/* ---------- UT-AUD-05: ring + pull concurrency (pthread bounded stress) ---------- */

#define AUD_STRESS_N 40000u
#define AUD_STRESS_CAP 16u /* test vector capacity */

typedef struct {
    aud_ring_t *ring;
    _Atomic int producer_done;
    uint32_t next_push;
    uint32_t pushed_ok;
    uint32_t push_full;
    uint32_t popped;
    uint32_t bad_value;
    int monotonic_violation;
} aud_ring_stress_t;

static void *aud_producer_thread(void *arg)
{
    aud_ring_stress_t *s = arg;
    for (uint32_t i = 0; i < AUD_STRESS_N; ++i) {
        uint32_t v = i;
        aud_status_t st = aud_ring_push(s->ring, &v);
        if (st == AUD_OK)
            s->pushed_ok++;
        else if (st == AUD_ERR_FULL)
            s->push_full++;
        else
            s->bad_value++;
        s->next_push++;
    }
    atomic_store(&s->producer_done, 1);
    return NULL;
}

static void *aud_consumer_thread(void *arg)
{
    aud_ring_stress_t *s = arg;
    int have_prev = 0;
    uint32_t prev = 0;
    for (;;) {
        uint32_t out = 0;
        aud_status_t st = aud_ring_pop(s->ring, &out);
        if (st == AUD_OK) {
            if (out >= AUD_STRESS_N)
                s->bad_value++;
            if (have_prev && out <= prev)
                s->monotonic_violation = 1;
            prev = out;
            have_prev = 1;
            s->popped++;
        } else if (st == AUD_ERR_EMPTY) {
            if (atomic_load(&s->producer_done) && aud_ring_count(s->ring) == 0)
                break;
            sched_yield();
        } else {
            s->bad_value++;
            break;
        }
    }
    return NULL;
}

static void ring_stress_run(aud_overflow_policy_t policy, int expect_evictions)
{
    uint32_t storage[AUD_STRESS_CAP];
    aud_ring_t ring;
    TF_REQUIRE(aud_ring_init(&ring, storage, sizeof(uint32_t), AUD_STRESS_CAP, policy) ==
               AUD_OK);
    aud_ring_stress_t s;
    memset(&s, 0, sizeof(s));
    s.ring = &ring;
    atomic_init(&s.producer_done, 0);

    pthread_t prod;
    pthread_t cons;
    TF_REQUIRE(pthread_create(&prod, NULL, aud_producer_thread, &s) == 0);
    TF_REQUIRE(pthread_create(&cons, NULL, aud_consumer_thread, &s) == 0);
    TF_REQUIRE(pthread_join(prod, NULL) == 0);
    TF_REQUIRE(pthread_join(cons, NULL) == 0);

    aud_ring_stats_t st = aud_ring_stats(&ring);
    TF_REQUIRE(s.bad_value == 0);
    TF_REQUIRE(s.monotonic_violation == 0);
    TF_REQUIRE(s.pushed_ok + s.push_full == AUD_STRESS_N);
    TF_REQUIRE(st.pushes == s.pushed_ok);
    TF_REQUIRE(st.overflow == s.push_full + (expect_evictions ? (uint32_t)st.evicted : 0u));
    TF_REQUIRE(st.pops == s.popped);
    TF_REQUIRE(st.depth == 0);
    TF_REQUIRE(st.wraps > 0);
    if (expect_evictions) {
        TF_REQUIRE(st.evicted <= st.overflow);
        TF_REQUIRE(s.popped + st.evicted == s.pushed_ok);
    } else {
        TF_REQUIRE(st.evicted == 0);
        TF_REQUIRE(s.popped == s.pushed_ok);
    }
}

typedef struct {
    aud_sm_t *sm;
    uint32_t total;
    uint32_t received;
    uint32_t ok_count;
    uint32_t muted_count;
    uint32_t empty_spins;
    uint32_t bad;
    int seq_violation;
} aud_pull_stress_t;

static void *aud_pull_thread(void *arg)
{
    aud_pull_stress_t *p = arg;
    while (p->received < p->total) {
        uint32_t out = 0xFFFFFFFFu;
        aud_status_t st = aud_sm_pull(p->sm, &out);
        if (st == AUD_OK || st == AUD_ERR_MUTED) {
            if (out != p->received)
                p->seq_violation = 1;
            if (st == AUD_OK)
                p->ok_count++;
            else
                p->muted_count++;
            p->received++;
        } else if (st == AUD_ERR_EMPTY) {
            p->empty_spins++;
            sched_yield();
        } else {
            p->bad++;
            break;
        }
    }
    return NULL;
}

static void test_ut_aud_05(void)
{
    /* Part 1: SPSC ring under both overflow policies. */
    ring_stress_run(AUD_OVERFLOW_REJECT, 0);
    ring_stress_run(AUD_OVERFLOW_DROP_OLDEST, 1);

    /* Part 2: consumer pulls while the control thread pushes and toggles mute. */
    aud_hal_mock_t mock;
    aud_hal_mock_init(&mock);
    static const uint8_t params[1] = { 0x01 }; /* opaque test-vector params */
    uint32_t ring_storage[64]; /* test vector capacity 64 */
    aud_ring_t ring;
    TF_REQUIRE(aud_ring_init(&ring, ring_storage, sizeof(uint32_t), 64u,
                             AUD_OVERFLOW_REJECT) == AUD_OK);

    aud_sm_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.ops = aud_hal_mock_ops();
    cfg.ops_ctx = &mock;
    cfg.codec_cfg.params = params;
    cfg.codec_cfg.params_size = sizeof(params);
    cfg.retry_limit = 1u; /* test vector */
    cfg.ring = &ring;
    aud_sm_t sm;
    TF_REQUIRE(aud_sm_init(&sm, &cfg) == AUD_OK);
    TF_REQUIRE(aud_sm_open(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_OK);
    TF_REQUIRE(aud_sm_start(&sm) == AUD_OK);

    const uint32_t total = 3000u; /* test vector workload */
    aud_pull_stress_t ps;
    memset(&ps, 0, sizeof(ps));
    ps.sm = &sm;
    ps.total = total;

    pthread_t cons;
    TF_REQUIRE(pthread_create(&cons, NULL, aud_pull_thread, &ps) == 0);
    bool muted = false;
    for (uint32_t i = 0; i < total; ++i) {
        uint32_t v = i;
        while (aud_ring_push(&ring, &v) != AUD_OK)
            sched_yield(); /* keep every element: no drops in this part */
        if ((i % 17u) == 0u) { /* test-vector toggle cadence */
            muted = !muted;
            TF_REQUIRE(aud_sm_set_mute(&sm, muted) == AUD_OK);
        }
    }
    if (muted)
        TF_REQUIRE(aud_sm_set_mute(&sm, false) == AUD_OK);
    TF_REQUIRE(pthread_join(cons, NULL) == 0);

    TF_REQUIRE(ps.bad == 0);
    TF_REQUIRE(ps.seq_violation == 0);
    TF_REQUIRE(ps.received == total);
    TF_REQUIRE(ps.ok_count + ps.muted_count == total);
    TF_REQUIRE(mock.aec_calls == (uint64_t)ps.ok_count);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_RECORDING);
    TF_REQUIRE(aud_sm_stop(&sm) == AUD_OK);
    TF_REQUIRE(aud_sm_state(&sm) == AUD_STATE_READY);
}

const ut_case_t audio_cases[] = {
    UT_CASE("UT-AUD-01", test_ut_aud_01),
    UT_CASE("UT-AUD-02", test_ut_aud_02),
    UT_CASE("UT-AUD-03", test_ut_aud_03),
    UT_CASE("UT-AUD-04", test_ut_aud_04),
    UT_CASE("UT-AUD-05", test_ut_aud_05),
};

const size_t audio_cases_count = sizeof(audio_cases) / sizeof(audio_cases[0]);
