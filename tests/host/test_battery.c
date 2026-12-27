#include "test_harness.h"

#include <string.h>

#include "battery/bat_types.h"
#include "common/evt_log.h"
#include "common/mono_clock.h"

/* BAT unit tests (UT-BAT-01..06, trace.md §7).
 * Curves, thresholds, debounce counts, timeouts and raw samples are injected
 * test vectors (UNK-BAT-04/05/06/07 stay open); none is a product value. */

typedef struct {
    uint64_t value;
} bat_test_clock_t;

static uint64_t bat_clock_fn(void *ctx)
{
    bat_test_clock_t *c = ctx;
    return c->value;
}

typedef struct {
    bat_evt_t items[16];
    size_t count;
} bat_sub_rec_t;

static void bat_sub_fn(void *ctx, const bat_evt_t *evt)
{
    bat_sub_rec_t *r = ctx;
    if (r->count < sizeof(r->items) / sizeof(r->items[0]))
        r->items[r->count++] = *evt;
}

/* ---------- UT-BAT-01: charger state tracking / fault states / power decision ---------- */

static void test_ut_bat_01(void)
{
    /* Event bus: single publisher, ordered delivery, bounded subscriber list. */
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(NULL, bat_sub_fn, &rec) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, NULL, &rec) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_ERR_FULL);
    TF_REQUIRE(bat_evt_pub_publish(NULL, BAT_EVT_POWER_STATE, 0, 0) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_evt_pub_publish(&pub, BAT_EVT_NONE, 0, 0) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_evt_pub_publish(&pub, BAT_EVT_COUNT, 0, 0) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_evt_pub_publish(&pub, BAT_EVT_THERMAL_LEVEL, 2, 0) == BAT_OK);
    TF_REQUIRE(rec.count == 1u && rec.items[0].kind == BAT_EVT_THERMAL_LEVEL &&
               rec.items[0].seq == 1u && rec.items[0].code == 2u);
    TF_REQUIRE(rec.items[0].ts_ns == MONO_CLOCK_NS_UNSET);
    TF_REQUIRE(bat_evt_pub_publish(&pub, BAT_EVT_THERMAL_LEVEL, 3, 0) == BAT_OK);
    TF_REQUIRE(rec.items[1].seq == 2u && pub.published == 2u && pub.delivered == 2u);
    bat_evt_pub_init(NULL, subs, 1);
    bat_evt_sub_t dummy_subs[1];
    bat_evt_pub_init(&pub, dummy_subs, 0); /* no storage capacity -> subscribe that fails */
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_ERR_FULL);

    /* Charger tracking state machine. */
    bat_charger_mock_t chg;
    bat_charger_mock_init(&chg);
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);
    bat_evt_sub_t bsubs[2];
    bat_evt_pub_t bpub;
    bat_evt_pub_init(&bpub, bsubs, 2);
    bat_sub_rec_t brec;
    memset(&brec, 0, sizeof(brec));
    TF_REQUIRE(bat_evt_pub_subscribe(&bpub, bat_sub_fn, &brec) == BAT_OK);
    TF_REQUIRE(bat_charger_mock_ops() != NULL);
    bat_charger_ops_t bad_ops = { NULL };
    bat_chg_cfg_t cfg = { .debounce_samples = 0u };
    bat_chg_sm_t sm;
    TF_REQUIRE(bat_chg_sm_init(NULL, bat_charger_mock_ops(), &chg, &bpub, &log, &cfg) ==
               BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_chg_sm_init(&sm, NULL, &chg, &bpub, &log, &cfg) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_chg_sm_init(&sm, &bad_ops, &chg, &bpub, &log, &cfg) ==
               BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_chg_sm_init(&sm, bat_charger_mock_ops(), &chg, &bpub, &log, &cfg) ==
               BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_UNKNOWN);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_UNKNOWN);
    TF_REQUIRE(bat_chg_sm_poll(NULL) == BAT_ERR_INVALID_ARG);

    /* First observation commits immediately (debounce 0 test vector). */
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_NO_CHARGER);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_ON_BATTERY);
    TF_REQUIRE(sm.stats.polls == 1u && sm.stats.state_changes == 1u &&
               sm.stats.power_changes == 1u);
    TF_REQUIRE(brec.count == 1u && brec.items[0].kind == BAT_EVT_POWER_STATE &&
               brec.items[0].code == (uint32_t)BAT_POWER_ON_BATTERY);
    TF_REQUIRE(brec.items[0].arg ==
               (((uint32_t)BAT_CHG_NO_CHARGER << 8) | 0u));

    bat_charger_mock_set_status(&chg, true, false, false);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_CHARGING);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_EXTERNAL);
    TF_REQUIRE(sm.stats.state_changes == 2u && sm.stats.power_changes == 2u);

    bat_charger_mock_set_status(&chg, true, true, false);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_CHARGE_DONE);
    TF_REQUIRE(sm.stats.state_changes == 3u && sm.stats.power_changes == 2u);
    TF_REQUIRE(brec.items[brec.count - 1u].arg ==
               (((uint32_t)BAT_CHG_CHARGE_DONE << 8) | 0u));

    bat_charger_mock_set_status(&chg, true, false, true);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_FAULT);
    TF_REQUIRE(sm.stats.illegal_status == 0u && sm.stats.state_changes == 4u);

    /* Illegal combinations: reported, counted, forced to FAULT + UNKNOWN power. */
    bat_charger_mock_set_status(&chg, false, true, false);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_ERR_ILLEGAL_STATUS);
    TF_REQUIRE(sm.stats.illegal_status == 1u);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == BAT_CHG_FAULT);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_UNKNOWN);
    TF_REQUIRE(brec.items[brec.count - 1u].code == (uint32_t)BAT_POWER_UNKNOWN);
    TF_REQUIRE(brec.items[brec.count - 1u].arg ==
               (((uint32_t)BAT_CHG_FAULT << 8) | 1u));
    int found_illegal_log = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        if (evt_log_at(&log, i)->event_id == (uint32_t)BAT_LOG_CHG_ILLEGAL)
            found_illegal_log++;
    }
    TF_REQUIRE(found_illegal_log == 1);

    bat_charger_mock_set_status(&chg, true, true, true);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_ERR_ILLEGAL_STATUS);
    TF_REQUIRE(sm.stats.illegal_status == 2u);
    TF_REQUIRE(sm.committed_illegal == true);

    /* HAL read failure holds committed state and reports CHARGER error. */
    bat_charger_status_t held = { sm.committed_present, false, false };
    TF_REQUIRE(sm.committed_present == true);
    (void)held;
    bat_charger_mock_set_nack(&chg, true);
    bat_chg_state_t before_state = bat_chg_sm_current_state(&sm);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_ERR_CHARGER);
    TF_REQUIRE(bat_chg_sm_current_state(&sm) == before_state);
    TF_REQUIRE(sm.stats.read_faults == 1u);
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(ln->event_id == BAT_LOG_HAL_FAULT && ln->fault == FAULT_HAL);
    bat_charger_mock_set_nack(&chg, false);

    /* Clean charger status, then SR-08 power decision with USB reports. */
    bat_charger_mock_set_status(&chg, true, false, false);
    TF_REQUIRE(bat_chg_sm_poll(&sm) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_EXTERNAL);
    bat_power_evt_t pe = { .source = POWER_EVT_SRC_USB, .present = true, .type_hint = 0u };
    TF_REQUIRE(bat_post_power_evt(NULL, &pe) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_post_power_evt(&sm, NULL) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_post_power_evt(&sm, &pe) == BAT_OK);
    TF_REQUIRE(sm.input_reported && sm.input_present && sm.stats.power_events == 1u);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_EXTERNAL);

    pe.present = false; /* disagree with charger-present -> conflict -> UNKNOWN */
    TF_REQUIRE(bat_post_power_evt(&sm, &pe) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_UNKNOWN);
    TF_REQUIRE(sm.stats.conflicting_inputs == 1u);
    TF_REQUIRE(brec.items[brec.count - 1u].code == (uint32_t)BAT_POWER_UNKNOWN);

    pe.present = true;
    TF_REQUIRE(bat_post_power_evt(&sm, &pe) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_power(&sm) == BAT_POWER_EXTERNAL);

    bat_power_evt_t unknown = { .source = POWER_EVT_SRC_UNKNOWN, .present = true,
                                .type_hint = 0u };
    TF_REQUIRE(bat_post_power_evt(&sm, &unknown) == BAT_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(sm.stats.unknown_power_events == 1u);
    pe.source = POWER_EVT_SRC_COUNT;
    TF_REQUIRE(bat_post_power_evt(&sm, &pe) == BAT_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(sm.stats.unknown_power_events == 2u);
    ln = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(ln->event_id == BAT_LOG_UNKNOWN_INPUT && ln->fault == FAULT_UNKNOWN_EVENT);
    TF_REQUIRE(bat_chg_sm_current_state(NULL) == BAT_CHG_UNKNOWN);
    TF_REQUIRE(bat_chg_sm_current_power(NULL) == BAT_POWER_UNKNOWN);

    /* Debounced commit (debounce_samples = 2 test vector). */
    bat_charger_mock_init(&chg);
    bat_charger_mock_set_status(&chg, true, false, false);
    bat_chg_cfg_t dcfg = { .debounce_samples = 2u };
    bat_chg_sm_t dsm;
    TF_REQUIRE(bat_chg_sm_init(&dsm, bat_charger_mock_ops(), &chg, &bpub, &log, &dcfg) ==
               BAT_OK);
    TF_REQUIRE(bat_chg_sm_poll(&dsm) == BAT_OK);
    TF_REQUIRE(dsm.state_valid == false && dsm.pending_count == 1u);
    TF_REQUIRE(dsm.stats.debounce_holds == 1u && dsm.stats.polls == 1u);
    TF_REQUIRE(bat_chg_sm_poll(&dsm) == BAT_OK);
    TF_REQUIRE(dsm.state_valid == true && bat_chg_sm_current_state(&dsm) == BAT_CHG_CHARGING);
    TF_REQUIRE(dsm.stats.debounce_holds == 1u && dsm.stats.state_changes == 1u);
    /* Back to the committed observation clears any pending transition. */
    bat_charger_mock_set_status(&chg, false, false, false);
    TF_REQUIRE(bat_chg_sm_poll(&dsm) == BAT_OK);
    TF_REQUIRE(dsm.pending_count == 1u && dsm.stats.debounce_holds == 2u);
    bat_charger_mock_set_status(&chg, true, false, false);
    TF_REQUIRE(bat_chg_sm_poll(&dsm) == BAT_OK);
    TF_REQUIRE(dsm.pending_valid == false && dsm.pending_count == 0u);
    TF_REQUIRE(dsm.stats.state_changes == 1u);
}

/* ---------- UT-BAT-02: gauge conversion boundaries / empty table ---------- */

static const bat_gauge_point_t k_test_curve_pts[] = {
    { 0u, 0u }, { 100u, 50u }, { 200u, 100u }, /* test vector curve */
};
static const bat_gauge_curve_t k_test_curve = {
    k_test_curve_pts,
    sizeof(k_test_curve_pts) / sizeof(k_test_curve_pts[0]),
};

static void test_ut_bat_02(void)
{
    bat_gauge_curve_t c;
    TF_REQUIRE(bat_gauge_curve_valid(NULL) == BAT_ERR_NOT_CONFIGURED);
    c = (bat_gauge_curve_t){ NULL, 0 };
    TF_REQUIRE(bat_gauge_curve_valid(&c) == BAT_ERR_NOT_CONFIGURED);
    c = (bat_gauge_curve_t){ NULL, 1 };
    TF_REQUIRE(bat_gauge_curve_valid(&c) == BAT_ERR_NOT_CONFIGURED);
    const bat_gauge_point_t bad_pct[] = { { 0u, 50u }, { 100u, 101u } };
    c = (bat_gauge_curve_t){ bad_pct, 2 };
    TF_REQUIRE(bat_gauge_curve_valid(&c) == BAT_ERR_INVALID_ARG);
    const bat_gauge_point_t flat[] = { { 10u, 10u }, { 10u, 20u } };
    c = (bat_gauge_curve_t){ flat, 2 };
    TF_REQUIRE(bat_gauge_curve_valid(&c) == BAT_ERR_INVALID_ARG);
    const bat_gauge_point_t desc[] = { { 10u, 10u }, { 9u, 20u } };
    c = (bat_gauge_curve_t){ desc, 2 };
    TF_REQUIRE(bat_gauge_curve_valid(&c) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_gauge_curve_valid(&k_test_curve) == BAT_OK);

    uint8_t pct = 0xAA;
    /* Endpoints and interpolation (test vector: raw 0..200 -> 0..100%). */
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 0u, &pct) == BAT_OK && pct == 0u);
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 50u, &pct) == BAT_OK && pct == 25u);
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 100u, &pct) == BAT_OK && pct == 50u);
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 150u, &pct) == BAT_OK && pct == 75u);
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 200u, &pct) == BAT_OK && pct == 100u);
    /* Outside the calibrated domain is rejected, never clamped into a guess. */
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 201u, &pct) == BAT_ERR_GAUGE && pct == 100u);
    TF_REQUIRE(bat_gauge_convert(NULL, 10u, &pct) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(bat_gauge_convert(&k_test_curve, 10u, NULL) == BAT_ERR_INVALID_ARG);
    /* Integer division truncation on a non-divisible segment. */
    const bat_gauge_point_t coarse[] = { { 0u, 0u }, { 3u, 10u } };
    bat_gauge_curve_t cc = { coarse, 2 };
    TF_REQUIRE(bat_gauge_convert(&cc, 1u, &pct) == BAT_OK && pct == 3u);
    TF_REQUIRE(bat_gauge_convert(&cc, 2u, &pct) == BAT_OK && pct == 6u);
    /* Single-point curve matches exactly. */
    const bat_gauge_point_t single[] = { { 7u, 42u } };
    bat_gauge_curve_t sc = { single, 1 };
    TF_REQUIRE(bat_gauge_convert(&sc, 7u, &pct) == BAT_OK && pct == 42u);
    TF_REQUIRE(bat_gauge_convert(&sc, 8u, &pct) == BAT_ERR_GAUGE);

    /* Gauge init: empty/unset curve -> UNCONFIGURED, bus never read. */
    bat_gauge_mock_t mock;
    bat_gauge_mock_init(&mock);
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    bat_gauge_t g;
    TF_REQUIRE(bat_gauge_init(NULL, bat_gauge_mock_ops(), &mock, &k_test_curve, &pub, &log) ==
               BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_gauge_init(&g, NULL, &mock, &k_test_curve, &pub, &log) ==
               BAT_ERR_INVALID_ARG);
    bat_gauge_ops_t bad_ops = { NULL };
    TF_REQUIRE(bat_gauge_init(&g, &bad_ops, &mock, &k_test_curve, &pub, &log) ==
               BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_gauge_init(&g, bat_gauge_mock_ops(), &mock, &c, &pub, &log) ==
               BAT_ERR_INVALID_ARG); /* c still holds descending/invalid curve */
    bat_gauge_curve_t empty = { NULL, 0 };
    TF_REQUIRE(bat_gauge_init(&g, bat_gauge_mock_ops(), &mock, &empty, &pub, &log) ==
               BAT_OK);
    TF_REQUIRE(g.state == BAT_GAUGE_UNCONFIGURED);
    TF_REQUIRE(bat_gauge_current_state(&g) == BAT_GAUGE_UNCONFIGURED);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(g.stats.unconfigured_samples == 1u && mock.read_calls == 0u);
    bool trusted = true;
    uint8_t last = 0;
    TF_REQUIRE(!bat_gauge_last_value(&g, &last, &trusted));
    TF_REQUIRE(trusted == false);
    TF_REQUIRE(bat_gauge_sample(NULL) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_gauge_current_state(NULL) == BAT_GAUGE_UNCONFIGURED);
    TF_REQUIRE(!bat_gauge_last_value(NULL, &last, &trusted));

    /* Configured curve: NO_DATA -> OK -> DEGRADED -> OK, with publications. */
    TF_REQUIRE(bat_gauge_init(&g, bat_gauge_mock_ops(), &mock, &k_test_curve, &pub, &log) ==
               BAT_OK);
    TF_REQUIRE(g.state == BAT_GAUGE_NO_DATA);
    size_t pub_base = rec.count;
    bat_gauge_mock_set_raw(&mock, 50u);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_OK);
    TF_REQUIRE(g.state == BAT_GAUGE_OK && g.last_percent == 25u);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted) && last == 25u && trusted == true);
    TF_REQUIRE(rec.count == pub_base + 1u);
    TF_REQUIRE(rec.items[rec.count - 1u].kind == BAT_EVT_GAUGE_STATE &&
               rec.items[rec.count - 1u].code == (uint32_t)BAT_GAUGE_OK &&
               rec.items[rec.count - 1u].arg == 25u);
    bat_gauge_mock_set_raw(&mock, 999u); /* out of calibrated domain */
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_ERR_GAUGE);
    TF_REQUIRE(g.state == BAT_GAUGE_DEGRADED && g.stats.bad_raw == 1u);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted) && last == 25u && trusted == false);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_GAUGE_DEGRADED &&
               rec.items[rec.count - 1u].arg == 25u);
    bat_gauge_mock_set_raw(&mock, 150u);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_OK);
    TF_REQUIRE(g.state == BAT_GAUGE_OK);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted) && last == 75u && trusted == true);
    TF_REQUIRE(bat_gauge_mock_read_calls(&mock) == 3u);
    TF_REQUIRE(bat_gauge_mock_read_calls(NULL) == 0u);
}

/* ---------- UT-BAT-03: thermal + low-battery thresholds / broadcast / empty table ---------- */

static void test_ut_bat_03(void)
{
    bat_evt_sub_t subs[2];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 2);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);

    /* ---- Thermal: thresholds injected, empty table never judges ---- */
    bat_thermal_thresholds_t bad_th = { .warn = 10, .critical = 10, .debounce_samples = 0 };
    bat_thermal_t th;
    TF_REQUIRE(bat_thermal_init(NULL, &bad_th, &pub, &log) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_thermal_init(&th, &bad_th, &pub, &log) == BAT_ERR_INVALID_ARG);
    bad_th.warn = 11;
    bad_th.critical = 10;
    TF_REQUIRE(bat_thermal_init(&th, &bad_th, &pub, &log) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_thermal_update(NULL, true, 0) == BAT_ERR_INVALID_ARG);

    /* Empty thresholds: UNKNOWN, NOT_CONFIGURED, no broadcast. */
    size_t pub_base = rec.count;
    TF_REQUIRE(bat_thermal_init(&th, NULL, &pub, &log) == BAT_OK);
    TF_REQUIRE(th.level == BAT_THERMAL_UNKNOWN);
    size_t log_base = evt_log_count(&log);
    const evt_log_line_t *ln = evt_log_at(&log, log_base - 1u);
    TF_REQUIRE(ln->event_id == BAT_LOG_CFG_MISSING &&
               ln->arg0 == (uint32_t)BAT_CFG_THERMAL_THRESHOLDS);
    TF_REQUIRE(bat_thermal_update(&th, true, 25) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(th.stats.unconfigured == 1u && bat_thermal_current_level(&th) ==
               BAT_THERMAL_UNKNOWN);
    TF_REQUIRE(rec.count == pub_base);

    /* Inject test-vector thresholds: warn=10, critical=20, debounce=0. */
    bat_thermal_thresholds_t tth = { .warn = 10, .critical = 20, .debounce_samples = 0 };
    TF_REQUIRE(bat_thermal_init(&th, &tth, &pub, &log) == BAT_OK);
    TF_REQUIRE(bat_thermal_update(&th, true, 9) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_NORMAL);
    TF_REQUIRE(rec.count == pub_base + 1u &&
               rec.items[rec.count - 1u].kind == BAT_EVT_THERMAL_LEVEL &&
               rec.items[rec.count - 1u].code == (uint32_t)BAT_THERMAL_NORMAL);
    TF_REQUIRE(bat_thermal_update(&th, true, 10) == BAT_OK); /* boundary inclusive */
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_WARN);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_THERMAL_WARN);
    TF_REQUIRE(bat_thermal_update(&th, true, 19) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_WARN);
    TF_REQUIRE(rec.count == pub_base + 2u); /* unchanged level: no broadcast */
    TF_REQUIRE(bat_thermal_update(&th, true, 20) == BAT_OK); /* boundary inclusive */
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_CRITICAL);
    TF_REQUIRE(bat_thermal_update(&th, true, 5) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_NORMAL);
    TF_REQUIRE(th.stats.transitions_without_debounce == 4u);
    /* Missing reading yields UNKNOWN (never NORMAL) + SENSOR error. */
    TF_REQUIRE(bat_thermal_update(&th, false, 0) == BAT_ERR_SENSOR);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_UNKNOWN);
    TF_REQUIRE(th.stats.missing_readings == 1u);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_THERMAL_UNKNOWN);
    TF_REQUIRE(bat_thermal_update(&th, true, 30) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_CRITICAL);
    TF_REQUIRE(bat_thermal_current_level(NULL) == BAT_THERMAL_UNKNOWN);

    /* Debounced thermal levels (debounce_samples = 2 test vector). */
    bat_thermal_thresholds_t td = { .warn = 10, .critical = 20, .debounce_samples = 2 };
    TF_REQUIRE(bat_thermal_init(&th, &td, &pub, &log) == BAT_OK);
    TF_REQUIRE(bat_thermal_update(&th, true, 15) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_UNKNOWN &&
               th.stats.debounce_holds == 1u);
    TF_REQUIRE(bat_thermal_update(&th, true, 15) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_WARN);
    TF_REQUIRE(bat_thermal_update(&th, true, 25) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_WARN); /*, hold 1 */
    TF_REQUIRE(bat_thermal_update(&th, true, 15) == BAT_OK); /* matches committed */
    TF_REQUIRE(th.pending_valid == false);
    TF_REQUIRE(bat_thermal_update(&th, true, 25) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_WARN);
    TF_REQUIRE(bat_thermal_update(&th, true, 25) == BAT_OK);
    TF_REQUIRE(bat_thermal_current_level(&th) == BAT_THERMAL_CRITICAL);

    /* ---- Low battery: thresholds injected; empty table no judgement ---- */
    bat_lowbat_thresholds_t lbad = { .warn_percent = 20, .shutdown_percent = 20,
                                     .debounce_samples = 0 };
    bat_lowbat_t lb;
    TF_REQUIRE(bat_lowbat_init(NULL, &lbad, NULL, &pub, &log) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_lowbat_init(&lb, &lbad, NULL, &pub, &log) == BAT_ERR_INVALID_ARG);
    lbad.shutdown_percent = 21;
    TF_REQUIRE(bat_lowbat_init(&lb, &lbad, NULL, &pub, &log) == BAT_ERR_INVALID_ARG);
    lbad.shutdown_percent = 5;
    lbad.warn_percent = 101;
    TF_REQUIRE(bat_lowbat_init(&lb, &lbad, NULL, &pub, &log) == BAT_ERR_INVALID_ARG);
    lbad.warn_percent = 20;
    lbad.shutdown_percent = 101;
    TF_REQUIRE(bat_lowbat_init(&lb, &lbad, NULL, &pub, &log) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_lowbat_update(NULL, true, 50) == BAT_ERR_INVALID_ARG);

    pub_base = rec.count;
    TF_REQUIRE(bat_lowbat_init(&lb, NULL, NULL, &pub, &log) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_UNKNOWN);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 50) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(lb.stats.unconfigured == 1u && bat_lowbat_current_level(&lb) ==
               BAT_LOWBAT_UNKNOWN);
    TF_REQUIRE(rec.count == pub_base);

    /* Inject test-vector thresholds: warn=20, shutdown=10. */
    bat_lowbat_thresholds_t lth = { .warn_percent = 20, .shutdown_percent = 10,
                                    .debounce_samples = 0 };
    TF_REQUIRE(bat_lowbat_init(&lb, &lth, NULL, &pub, &log) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 200) == BAT_ERR_INVALID_ARG); /* > scale */
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_UNKNOWN);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 21) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_OK);
    TF_REQUIRE(rec.items[rec.count - 1u].kind == BAT_EVT_LOWBAT_LEVEL &&
               rec.items[rec.count - 1u].code == (uint32_t)BAT_LOWBAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 20) == BAT_OK); /* boundary */
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_WARN);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_LOWBAT_WARN &&
               rec.items[rec.count - 1u].arg == 20u);
    TF_REQUIRE(lb.stats.warns == 1u);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 11) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 10) == BAT_OK); /* boundary */
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_SHUTDOWN);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_LOWBAT_SHUTDOWN &&
               rec.items[rec.count - 1u].arg == 10u);
    TF_REQUIRE(lb.stats.shutdowns == 1u && lb.shutdown_latched == true);
    /* SHUTDOWN is terminal: recovery does not resume and latch holds. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 90) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_SHUTDOWN);
    TF_REQUIRE(lb.stats.latch_holds == 1u && lb.stats.level_changes > 0u);
    TF_REQUIRE(bat_lowbat_update(&lb, false, 0) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_SHUTDOWN);
    TF_REQUIRE(bat_lowbat_current_level(NULL) == BAT_LOWBAT_UNKNOWN);

    /* Untrusted percent before latch degrades to UNKNOWN + GAUGE error. */
    TF_REQUIRE(bat_lowbat_init(&lb, &lth, NULL, &pub, &log) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, false, 0) == BAT_ERR_GAUGE);
    TF_REQUIRE(lb.stats.untrusted == 1u && bat_lowbat_current_level(&lb) ==
               BAT_LOWBAT_UNKNOWN);

    /* Debounced low-battery transitions (debounce_samples = 2 test vector). */
    bat_lowbat_thresholds_t ldeb = { .warn_percent = 20, .shutdown_percent = 10,
                                     .debounce_samples = 2 };
    TF_REQUIRE(bat_lowbat_init(&lb, &ldeb, NULL, &pub, &log) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 15) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_UNKNOWN &&
               lb.stats.debounce_holds == 1u);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 15) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 5) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 5) == BAT_OK);
    TF_REQUIRE(bat_lowbat_current_level(&lb) == BAT_LOWBAT_SHUTDOWN);
}

/* ---------- UT-BAT-04: two-level low-battery escalation + latch actions ---------- */

static void test_ut_bat_04(void)
{
    bat_evt_sub_t subs[2];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 2);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    bat_shutdown_mock_rec_t hist[8];
    bat_shutdown_mock_t mock;
    bat_shutdown_mock_init(&mock, hist, 8);
    bat_shutdown_seq_t seq;
    TF_REQUIRE(bat_shutdown_seq_init(&seq, bat_shutdown_mock_ops(), &mock, &pub, &log, NULL) ==
               BAT_OK);

    /* Test-vector thresholds: warn at 30, forced shutdown at 15. */
    bat_lowbat_thresholds_t th = { .warn_percent = 30, .shutdown_percent = 15,
                                   .debounce_samples = 0 };
    bat_lowbat_t lb;
    TF_REQUIRE(bat_lowbat_init(&lb, &th, &seq, &pub, &log) == BAT_OK);
    TF_REQUIRE(!bat_shutdown_seq_active(&seq));

    /* OK: no broadcast, no shutdown. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 60) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_OK && lb.stats.level_changes == 1u);
    TF_REQUIRE(rec.count == 1u && rec.items[0].code == (uint32_t)BAT_LOWBAT_OK);
    TF_REQUIRE(!bat_shutdown_seq_active(&seq));

    /* Level 1: warning broadcast only. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 30) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_WARN && lb.stats.warns == 1u);
    TF_REQUIRE(rec.count == 2u && rec.items[1].kind == BAT_EVT_LOWBAT_LEVEL &&
               rec.items[1].code == (uint32_t)BAT_LOWBAT_WARN && rec.items[1].arg == 30u);
    TF_REQUIRE(lb.stats.shutdowns == 0u && !bat_shutdown_seq_active(&seq));

    /* Return to OK, then warn again: warns counts entries only. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 80) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 25) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_WARN && lb.stats.warns == 2u);

    /* Level 2: forced shutdown, terminal latch, starts the shutdown sequence. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 15) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_SHUTDOWN && lb.stats.shutdowns == 1u);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_LOWBAT_SHUTDOWN &&
               rec.items[rec.count - 1u].arg == 15u);
    TF_REQUIRE(bat_shutdown_seq_active(&seq));
    TF_REQUIRE(bat_shutdown_seq_current(&seq) == BAT_SHUTDOWN_STEP_FLUSH_BUSINESS);

    /* Recovery percentage cannot leave SHUTDOWN; latch_holds counts it. */
    size_t rec_at_latch = rec.count;
    TF_REQUIRE(bat_lowbat_update(&lb, true, 100) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_SHUTDOWN);
    TF_REQUIRE(lb.stats.latch_holds == 1u && lb.stats.shutdowns == 1u);
    TF_REQUIRE(rec.count == rec_at_latch);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 0) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_SHUTDOWN && lb.stats.latch_holds == 1u);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 50) == BAT_OK);
    TF_REQUIRE(lb.stats.latch_holds == 2u);

    /* Direct OK -> SHUTDOWN is allowed (level 2 skips warning). */
    bat_lowbat_t lb2;
    bat_shutdown_seq_t seq2;
    bat_shutdown_mock_rec_t hist2[4];
    bat_shutdown_mock_t mock2;
    bat_shutdown_mock_init(&mock2, hist2, 4);
    TF_REQUIRE(bat_shutdown_seq_init(&seq2, bat_shutdown_mock_ops(), &mock2, NULL, NULL, NULL) ==
               BAT_OK);
    TF_REQUIRE(bat_lowbat_init(&lb2, &th, &seq2, NULL, NULL) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb2, true, 60) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb2, true, 5) == BAT_OK);
    TF_REQUIRE(lb2.level == BAT_LOWBAT_SHUTDOWN && lb2.stats.warns == 0u &&
               lb2.stats.shutdowns == 1u);
    TF_REQUIRE(bat_lowbat_update(&lb2, true, 100) == BAT_OK);
    TF_REQUIRE(lb2.stats.latch_holds == 1u);

    /* Threshold edges: percent == shutdown and below, percent == warn+1 = OK. */
    bat_lowbat_t lb3;
    TF_REQUIRE(bat_lowbat_init(&lb3, &th, NULL, NULL, NULL) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb3, true, 31) == BAT_OK);
    TF_REQUIRE(lb3.level == BAT_LOWBAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb3, true, 30) == BAT_OK);
    TF_REQUIRE(lb3.level == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb3, true, 16) == BAT_OK);
    TF_REQUIRE(lb3.level == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb3, true, 15) == BAT_OK);
    TF_REQUIRE(lb3.level == BAT_LOWBAT_SHUTDOWN);
}

/* ---------- UT-BAT-05: shutdown sequence order, timeout and degradation ---------- */

static void test_ut_bat_05(void)
{
    bat_shutdown_mock_rec_t hist[16];
    bat_shutdown_mock_t mock;
    bat_shutdown_mock_init(&mock, hist, 16);

    bat_shutdown_seq_t seq;
    TF_REQUIRE(bat_shutdown_seq_init(NULL, bat_shutdown_mock_ops(), &mock, NULL, NULL, NULL) ==
               BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_shutdown_seq_init(&seq, NULL, &mock, NULL, NULL, NULL) ==
               BAT_ERR_INVALID_ARG);
    bat_shutdown_ops_t bad_ops = { NULL };
    TF_REQUIRE(bat_shutdown_seq_init(&seq, &bad_ops, &mock, NULL, NULL, NULL) ==
               BAT_ERR_INVALID_ARG);
    bat_shutdown_cfg_t bad_cfg = { .timeout_known = true, .timeout_ns = BAT_SHUTDOWN_TIMEOUT_UNSET };
    TF_REQUIRE(bat_shutdown_seq_init(&seq, bat_shutdown_mock_ops(), &mock, NULL, NULL,
                                     &bad_cfg) == BAT_ERR_INVALID_ARG);
    bad_cfg = (bat_shutdown_cfg_t){ .timeout_known = false, .timeout_ns = 5u };
    TF_REQUIRE(bat_shutdown_seq_init(&seq, bat_shutdown_mock_ops(), &mock, NULL, NULL,
                                     &bad_cfg) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_shutdown_seq_start(NULL) == BAT_ERR_INVALID_ARG);
    TF_REQUIRE(bat_shutdown_seq_poll(NULL) == BAT_ERR_INVALID_ARG);

    /* All steps complete: strict order flush -> wifi -> periph -> power. */
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    bat_shutdown_cfg_t cfg = { .timeout_known = true, .timeout_ns = 1000u }; /* test vector */
    TF_REQUIRE(bat_shutdown_seq_init(&seq, bat_shutdown_mock_ops(), &mock, &pub, &log,
                                     &cfg) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq) == BAT_OK); /* inactive no-op */
    TF_REQUIRE(bat_shutdown_seq_current(&seq) == BAT_SHUTDOWN_STEP_FLUSH_BUSINESS);
    TF_REQUIRE(bat_shutdown_seq_start(&seq) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_start(&seq) == BAT_OK); /* idempotent */
    TF_REQUIRE(bat_shutdown_seq_active(&seq) && !bat_shutdown_seq_done(&seq));
    TF_REQUIRE(seq.stats.started == 1u);
    for (int i = 0; i < 4; ++i) {
        TF_REQUIRE(bat_shutdown_seq_poll(&seq) == BAT_OK);
        if (i < 3)
            TF_REQUIRE(bat_shutdown_seq_current(&seq) == (bat_shutdown_step_t)(i + 1));
        else
            TF_REQUIRE(bat_shutdown_seq_current(&seq) == BAT_SHUTDOWN_STEP_POWER_OFF);
    }
    TF_REQUIRE(!bat_shutdown_seq_active(&seq) && bat_shutdown_seq_done(&seq));
    TF_REQUIRE(seq.stats.steps_done == 4u && seq.stats.finished == 1u);
    TF_REQUIRE(bat_shutdown_mock_count(&mock) == 4u);
    for (size_t i = 0; i < 4u; ++i) {
        const bat_shutdown_mock_rec_t *r = bat_shutdown_mock_at(&mock, i);
        TF_REQUIRE(r != NULL && r->step == (bat_shutdown_step_t)i && r->completed);
        TF_REQUIRE(rec.count == 4u);
        TF_REQUIRE(rec.items[i].kind == BAT_EVT_SHUTDOWN_STEP &&
                   rec.items[i].code == (uint32_t)i &&
                   rec.items[i].arg == (uint32_t)BAT_STEP_DONE);
    }
    TF_REQUIRE(bat_shutdown_seq_poll(&seq) == BAT_OK); /* done no-op */
    TF_REQUIRE(bat_shutdown_seq_start(&seq) == BAT_OK); /* finished not restarted */
    TF_REQUIRE(bat_shutdown_mock_count(&mock) == 4u);
    TF_REQUIRE(bat_shutdown_seq_current(NULL) == BAT_SHUTDOWN_STEP_COUNT);
    TF_REQUIRE(!bat_shutdown_seq_active(NULL) && !bat_shutdown_seq_done(NULL));
    TF_REQUIRE(bat_shutdown_mock_at(&mock, 99) == NULL);

    /* Blocked step: one attempt per poll, wait for timeout, record, continue. */
    bat_shutdown_mock_rec_t hist2[16];
    bat_shutdown_mock_t mock2;
    bat_shutdown_mock_init(&mock2, hist2, 16);
    bat_shutdown_mock_block_step(&mock2, BAT_SHUTDOWN_STEP_PERIPH_OFF);
    bat_test_clock_t clk = { .value = 5000u }; /* test vector */
    mono_clock_set_source(bat_clock_fn, &clk);
    bat_shutdown_seq_t seq2;
    TF_REQUIRE(bat_shutdown_seq_init(&seq2, bat_shutdown_mock_ops(), &mock2, NULL, NULL,
                                     &cfg) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_start(&seq2) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_OK); /* step 0 done */
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_OK); /* step 1 done */
    TF_REQUIRE(bat_shutdown_seq_current(&seq2) == BAT_SHUTDOWN_STEP_PERIPH_OFF);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_ERR_BLOCKED); /* first blocked attempt */
    TF_REQUIRE(seq2.attempt_made && seq2.step_started_ns == 5000u);
    clk.value = 5500u;
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_ERR_BLOCKED); /* < timeout */
    TF_REQUIRE(seq2.stats.steps_timeout == 0u);
    clk.value = 6000u;
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_ERR_TIMEOUT); /* >= timeout */
    TF_REQUIRE(seq2.stats.steps_timeout == 1u);
    TF_REQUIRE(bat_shutdown_seq_current(&seq2) == BAT_SHUTDOWN_STEP_POWER_OFF);
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 1u);
    (void)ln;
    TF_REQUIRE(bat_shutdown_seq_poll(&seq2) == BAT_OK); /* power off done */
    TF_REQUIRE(bat_shutdown_seq_done(&seq2));
    TF_REQUIRE(seq2.stats.steps_done == 3u && seq2.stats.finished == 1u);
    /* History: steps 0,1, then blocked attempts on 2, then step 3. */
    TF_REQUIRE(bat_shutdown_mock_count(&mock2) == 6u);
    TF_REQUIRE(bat_shutdown_mock_at(&mock2, 2)->step == BAT_SHUTDOWN_STEP_PERIPH_OFF &&
               !bat_shutdown_mock_at(&mock2, 2)->completed);
    TF_REQUIRE(bat_shutdown_mock_at(&mock2, 5)->step == BAT_SHUTDOWN_STEP_POWER_OFF &&
               bat_shutdown_mock_at(&mock2, 5)->completed);
    mono_clock_clear_source();

    /* Unconfigured timeout: blocked step is abandoned after one attempt. */
    bat_shutdown_mock_rec_t hist3[8];
    bat_shutdown_mock_t mock3;
    bat_shutdown_mock_init(&mock3, hist3, 8);
    bat_shutdown_mock_block_step(&mock3, BAT_SHUTDOWN_STEP_WIFI_OFF);
    bat_shutdown_seq_t seq3;
    TF_REQUIRE(bat_shutdown_seq_init(&seq3, bat_shutdown_mock_ops(), &mock3, NULL, NULL,
                                     NULL) == BAT_OK);
    TF_REQUIRE(seq3.timeout_known == false && seq3.timeout_ns == BAT_SHUTDOWN_TIMEOUT_UNSET);
    TF_REQUIRE(bat_shutdown_seq_start(&seq3) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq3) == BAT_OK); /* step 0 done */
    /* clock absent but timeout unknown takes the unconfigured branch first */
    TF_REQUIRE(bat_shutdown_seq_poll(&seq3) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(seq3.stats.steps_abandoned_unconfigured == 1u);
    TF_REQUIRE(bat_shutdown_seq_current(&seq3) == BAT_SHUTDOWN_STEP_PERIPH_OFF);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq3) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq3) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_done(&seq3) && seq3.stats.finished == 1u);

    /* Known timeout but no monotonic clock: step abandoned, sequence continues. */
    bat_shutdown_mock_rec_t hist4[8];
    bat_shutdown_mock_t mock4;
    bat_shutdown_mock_init(&mock4, hist4, 8);
    bat_shutdown_mock_block_step(&mock4, BAT_SHUTDOWN_STEP_FLUSH_BUSINESS);
    mono_clock_clear_source();
    bat_shutdown_seq_t seq4;
    TF_REQUIRE(bat_shutdown_seq_init(&seq4, bat_shutdown_mock_ops(), &mock4, NULL, NULL,
                                     &cfg) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_start(&seq4) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq4) == BAT_ERR_NOT_CONFIGURED);
    TF_REQUIRE(seq4.stats.steps_abandoned_no_clock == 1u);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq4) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq4) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_poll(&seq4) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_done(&seq4));

    /* Low-battery SHUTDOWN entry starts an attached shutdown sequence. */
    bat_shutdown_mock_rec_t hist5[4];
    bat_shutdown_mock_t mock5;
    bat_shutdown_mock_init(&mock5, hist5, 4);
    bat_shutdown_seq_t seq5;
    TF_REQUIRE(bat_shutdown_seq_init(&seq5, bat_shutdown_mock_ops(), &mock5, NULL, NULL,
                                     &cfg) == BAT_OK);
    bat_lowbat_t lb;
    bat_lowbat_thresholds_t lth = { .warn_percent = 20, .shutdown_percent = 10,
                                    .debounce_samples = 0 };
    TF_REQUIRE(bat_lowbat_init(&lb, &lth, &seq5, NULL, NULL) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 10) == BAT_OK);
    TF_REQUIRE(bat_shutdown_seq_active(&seq5) && seq5.stats.started == 1u);
}

/* ---------- UT-BAT-06: gauge anomaly degradation (BAT-10) ---------- */

static void test_ut_bat_06(void)
{
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, bat_sub_fn, &rec) == BAT_OK);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    bat_gauge_mock_t mock;
    bat_gauge_mock_init(&mock);
    bat_gauge_mock_set_raw(&mock, 120u); /* test vector raw inside 0..200 */
    bat_gauge_t g;
    TF_REQUIRE(bat_gauge_init(&g, bat_gauge_mock_ops(), &mock, &k_test_curve, &pub, &log) ==
               BAT_OK);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_OK);
    uint8_t last = 0;
    bool trusted = false;
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted));
    TF_REQUIRE(last == 60u && trusted == true);
    size_t events_after_ok = rec.count;
    TF_REQUIRE(events_after_ok == 1u); /* NO_DATA -> OK published */

    /* NACK: state DEGRADED, last value kept but untrusted, never guessed. */
    bat_gauge_mock_set_nack(&mock, true);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_ERR_GAUGE);
    TF_REQUIRE(g.state == BAT_GAUGE_DEGRADED);
    TF_REQUIRE(g.stats.read_faults == 1u && g.stats.ok_samples == 1u);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted));
    TF_REQUIRE(last == 60u && trusted == false);
    TF_REQUIRE(rec.count == events_after_ok + 1u);
    TF_REQUIRE(rec.items[rec.count - 1u].kind == BAT_EVT_GAUGE_STATE &&
               rec.items[rec.count - 1u].code == (uint32_t)BAT_GAUGE_DEGRADED &&
               rec.items[rec.count - 1u].arg == 60u);

    /* Repeated failure stays DEGRADED without a new state-change broadcast. */
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_ERR_GAUGE);
    TF_REQUIRE(g.stats.read_faults == 2u && g.stats.state_changes == 2u);
    TF_REQUIRE(rec.count == events_after_ok + 1u);
    bat_gauge_mock_set_nack(&mock, false);

    /* Recovery to OK re-trusts the fresh sample. */
    bat_gauge_mock_set_raw(&mock, 160u);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_OK);
    TF_REQUIRE(g.state == BAT_GAUGE_OK && g.stats.ok_samples == 2u);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted));
    TF_REQUIRE(last == 80u && trusted == true);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_GAUGE_OK &&
               rec.items[rec.count - 1u].arg == 80u);

    /* Implausible raw sample: bad_raw counted, degrades without bus fault. */
    bat_gauge_mock_set_raw(&mock, 5000u);
    TF_REQUIRE(bat_gauge_sample(&g) == BAT_ERR_GAUGE);
    TF_REQUIRE(g.stats.bad_raw == 1u && g.stats.read_faults == 2u);
    TF_REQUIRE(g.state == BAT_GAUGE_DEGRADED);
    TF_REQUIRE(bat_gauge_last_value(&g, &last, &trusted));
    TF_REQUIRE(last == 80u && trusted == false);

    /* No value ever obtained: last_value is false, percent untouched. */
    bat_gauge_t g2;
    TF_REQUIRE(bat_gauge_init(&g2, bat_gauge_mock_ops(), &mock, &k_test_curve, NULL, NULL) ==
               BAT_OK);
    uint8_t sentinel = 0x77;
    trusted = true;
    TF_REQUIRE(!bat_gauge_last_value(&g2, &sentinel, &trusted));
    TF_REQUIRE(sentinel == 0x77 && trusted == false);

    /* Downstream low-battery protection degrades to "cannot judge" on untrusted. */
    bat_lowbat_thresholds_t lth = { .warn_percent = 20, .shutdown_percent = 10,
                                    .debounce_samples = 0 };
    bat_lowbat_t lb;
    TF_REQUIRE(bat_lowbat_init(&lb, &lth, NULL, NULL, NULL) == BAT_OK);
    TF_REQUIRE(bat_lowbat_update(&lb, true, 15) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_WARN);
    TF_REQUIRE(bat_lowbat_update(&lb, false, 0) == BAT_ERR_GAUGE);
    TF_REQUIRE(lb.level == BAT_LOWBAT_UNKNOWN && lb.stats.untrusted == 1u);
    TF_REQUIRE(!lb.shutdown_latched && lb.stats.shutdowns == 0u);
    /* Untrusted gauge must not trigger a forced shutdown. */
    TF_REQUIRE(bat_lowbat_update(&lb, true, 5) == BAT_OK);
    TF_REQUIRE(lb.level == BAT_LOWBAT_SHUTDOWN); /* fresh valid sample can still */
}

const ut_case_t battery_cases[] = {
    UT_CASE("UT-BAT-01", test_ut_bat_01),
    UT_CASE("UT-BAT-02", test_ut_bat_02),
    UT_CASE("UT-BAT-03", test_ut_bat_03),
    UT_CASE("UT-BAT-04", test_ut_bat_04),
    UT_CASE("UT-BAT-05", test_ut_bat_05),
    UT_CASE("UT-BAT-06", test_ut_bat_06),
};

const size_t battery_cases_count = sizeof(battery_cases) / sizeof(battery_cases[0]);
