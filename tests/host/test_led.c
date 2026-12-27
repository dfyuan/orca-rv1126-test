#include "test_harness.h"

#include <string.h>

#include "common/evt_log.h"
#include "common/mono_clock.h"
#include "led/led_types.h"

/* LED unit tests (UT-LED-01..05, trace.md §4).
 * Pattern ids are symbolic (UNK-LED-04); the injected table below is a test
 * vector and is not a product pattern definition. */

typedef struct {
    uint64_t value;
} led_test_clock_t;

static uint64_t led_clock_fn(void *ctx)
{
    led_test_clock_t *c = ctx;
    return c->value;
}

/* Test-vector policy table: same priorities as the built-in placeholder table,
 * explicit symbolic patterns so state -> pattern output can be asserted. */
static const led_policy_entry_t k_test_policy_entries[] = {
    { LED_STATE_POWER_ON, "power_on", LED_PRIO_POWER_ON, LED_PATTERN_ON },
    { LED_STATE_READY, "ready", LED_PRIO_READY, LED_PATTERN_ON },
    { LED_STATE_CONNECTED, "connected", LED_PRIO_CONNECTED, LED_PATTERN_BLINK },
    { LED_STATE_PROVISIONING, "provisioning", LED_PRIO_PROVISIONING, LED_PATTERN_BLINK },
    { LED_STATE_RECORDING, "recording", LED_PRIO_RECORDING, LED_PATTERN_BREATHE },
    { LED_STATE_CHARGING, "charging", LED_PRIO_CHARGING, LED_PATTERN_BLINK },
    { LED_STATE_ERROR, "error", LED_PRIO_ERROR, LED_PATTERN_ON },
    { LED_STATE_LOW_BATTERY, "low_battery", LED_PRIO_LOW_BATTERY, LED_PATTERN_BLINK },
};
static const led_policy_tbl_t k_test_policy = {
    k_test_policy_entries,
    sizeof(k_test_policy_entries) / sizeof(k_test_policy_entries[0]),
};

typedef struct {
    led_sm_t sm;
    led_sm_frame_t stack[4];
    led_sink_mock_t mock;
    led_sink_mock_rec_t hist[16];
    evt_log_line_t log_storage[32];
    evt_log_t log;
} led_fixture_t;

static void led_fixture_init(led_fixture_t *f, size_t stack_cap, led_id_t id)
{
    memset(f, 0, sizeof(*f));
    led_sink_mock_init(&f->mock, f->hist, sizeof(f->hist) / sizeof(f->hist[0]));
    evt_log_init(&f->log, f->log_storage, sizeof(f->log_storage) / sizeof(f->log_storage[0]));
    TF_CHECK(led_sm_init(&f->sm, led_sink_mock_ops(), &f->mock, id, f->stack, stack_cap, NULL,
                         &f->log) == COMMON_OK);
}

static const evt_log_line_t *last_log(const evt_log_t *log)
{
    size_t n = evt_log_count(log);
    return (n > 0) ? evt_log_at(log, n - 1) : NULL;
}

static void post_evt(led_sm_t *sm, led_src_t src, led_state_t state, led_evt_level_t level,
                     common_status_t expected)
{
    led_evt_t evt = { src, state, level };
    TF_CHECK(led_sm_post(sm, &evt) == expected);
}

/* ---------- UT-LED-01: placeholder semantic table + P-LED-08 injection seam ---------- */

static void test_ut_led_01(void)
{
    /* Built-in placeholder table covers all 8 display states in priority order. */
    TF_REQUIRE(led_policy_table_count == 8);
    TF_REQUIRE(led_policy_tbl_valid(NULL) == COMMON_OK);
    const led_policy_entry_t *prev = NULL;
    for (led_state_t s = LED_STATE_POWER_ON; s < LED_STATE_COUNT; ++s) {
        const led_policy_entry_t *e = led_policy_for_state(s);
        TF_REQUIRE(e != NULL);
        TF_REQUIRE(e->state == s);
        TF_REQUIRE(e->name != NULL && e->name[0] != '\0');
        TF_REQUIRE(e->pattern == LED_PATTERN_UNKNOWN); /* UNK-LED-04 */
        if (prev != NULL)
            TF_REQUIRE(e->priority > prev->priority);
        prev = e;
    }
    TF_REQUIRE(led_policy_for_state(LED_STATE_NONE) == NULL);
    TF_REQUIRE(led_policy_for_state(LED_STATE_COUNT) == NULL);

    /* Every default output is the safe OFF action. */
    led_out_t off = led_policy_default_out();
    TF_REQUIRE(off.action == LED_ACTION_OFF && off.pattern == LED_PATTERN_UNKNOWN);
    for (led_state_t s = LED_STATE_POWER_ON; s < LED_STATE_COUNT; ++s) {
        led_out_t o = led_policy_out_for_state(s);
        TF_REQUIRE(o.action == LED_ACTION_OFF);
        TF_REQUIRE(o.pattern == LED_PATTERN_UNKNOWN);
    }

    /* Malformed tables are rejected by validation. */
    const led_policy_tbl_t empty_tbl = { NULL, 0 };
    TF_REQUIRE(led_policy_tbl_valid(&empty_tbl) == COMMON_ERR_INVALID_ARG);
    const led_policy_tbl_t null_entries_tbl = { NULL, 1 };
    TF_REQUIRE(led_policy_tbl_valid(&null_entries_tbl) == COMMON_ERR_INVALID_ARG);
    const led_policy_entry_t dup[] = {
        { LED_STATE_READY, "a", LED_PRIO_READY, LED_PATTERN_ON },
        { LED_STATE_READY, "b", LED_PRIO_READY, LED_PATTERN_ON },
    };
    const led_policy_tbl_t dup_tbl = { dup, 2 };
    TF_REQUIRE(led_policy_tbl_valid(&dup_tbl) == COMMON_ERR_INVALID_ARG);
    const led_policy_entry_t bad_state[] = { { LED_STATE_NONE, "x", LED_PRIO_READY,
                                               LED_PATTERN_ON } };
    const led_policy_tbl_t bad_state_tbl = { bad_state, 1 };
    TF_REQUIRE(led_policy_tbl_valid(&bad_state_tbl) == COMMON_ERR_INVALID_ARG);
    const led_policy_entry_t bad_prio[] = { { LED_STATE_READY, "x", LED_PRIO_COUNT,
                                              LED_PATTERN_ON } };
    const led_policy_tbl_t bad_prio_tbl = { bad_prio, 1 };
    TF_REQUIRE(led_policy_tbl_valid(&bad_prio_tbl) == COMMON_ERR_INVALID_ARG);
    const led_policy_entry_t bad_pat[] = { { LED_STATE_READY, "x", LED_PRIO_READY,
                                             LED_PATTERN_COUNT } };
    const led_policy_tbl_t bad_pat_tbl = { bad_pat, 1 };
    TF_REQUIRE(led_policy_tbl_valid(&bad_pat_tbl) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_policy_tbl_valid(&k_test_policy) == COMMON_OK);

    /* Direct state -> output mapping for the injected symbolic table. */
    const led_policy_entry_t *e;
    e = led_policy_tbl_entry(&k_test_policy, LED_STATE_RECORDING);
    TF_REQUIRE(e != NULL && e->pattern == LED_PATTERN_BREATHE);
    TF_REQUIRE(led_policy_tbl_entry(&k_test_policy, LED_STATE_NONE) == NULL);
    led_out_t o = led_policy_tbl_out_for_state(&k_test_policy, LED_STATE_RECORDING);
    TF_REQUIRE(o.action == LED_ACTION_BLINK_PATTERN && o.pattern == LED_PATTERN_BREATHE);
    o = led_policy_tbl_out_for_state(&k_test_policy, LED_STATE_READY);
    TF_REQUIRE(o.action == LED_ACTION_ON && o.pattern == LED_PATTERN_UNKNOWN);
    o = led_policy_tbl_out_for_state(&k_test_policy, LED_STATE_LOW_BATTERY);
    TF_REQUIRE(o.action == LED_ACTION_BLINK_PATTERN && o.pattern == LED_PATTERN_BLINK);
    o = led_policy_tbl_out_for_state(&k_test_policy, LED_STATE_NONE); /* not in table */
    TF_REQUIRE(o.action == LED_ACTION_OFF && o.pattern == LED_PATTERN_UNKNOWN);

    /* Injection seam on a state machine: assert state -> pattern via output. */
    led_fixture_t f;
    led_fixture_init(&f, 4, 0x21u); /* test vector LED id */
    TF_REQUIRE(led_policy_bind(&f.sm, &k_test_policy) == COMMON_OK);
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    const led_out_t *cur = led_sm_current_out(&f.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_ON &&
               cur->pattern == LED_PATTERN_UNKNOWN);

    /* Same source re-asserts another state: winner changes and pattern follows. */
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_RECORDING, LED_LEVEL_ASSERT, COMMON_OK);
    cur = led_sm_current_out(&f.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_BLINK_PATTERN &&
               cur->pattern == LED_PATTERN_BREATHE);
    TF_REQUIRE(led_sink_mock_count(&f.mock) == 2);
    const led_sink_mock_rec_t *r = led_sink_mock_at(&f.mock, 1);
    TF_REQUIRE(r != NULL && r->id == 0x21u && r->out.action == LED_ACTION_BLINK_PATTERN &&
               r->out.pattern == LED_PATTERN_BREATHE);

    /* Rebinding after a winner was resolved is rejected (applied output frozen). */
    TF_REQUIRE(led_policy_bind(&f.sm, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_policy_bind(&f.sm, &bad_pat_tbl) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_policy_bind(NULL, &k_test_policy) == COMMON_ERR_INVALID_ARG);

    /* Fresh instance: NULL restores the default table; missing state -> NOT_CONFIGURED. */
    led_fixture_t g;
    led_fixture_init(&g, 4, 0x22u);
    TF_REQUIRE(led_policy_bind(&g.sm, &k_test_policy) == COMMON_OK);
    TF_REQUIRE(led_policy_bind(&g.sm, NULL) == COMMON_OK);
    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_LOW_BATTERY, LED_LEVEL_ASSERT, COMMON_OK);
    cur = led_sm_current_out(&g.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_OFF);

    static const led_policy_entry_t partial[] = {
        { LED_STATE_POWER_ON, "power_on", LED_PRIO_POWER_ON, LED_PATTERN_ON },
    };
    static const led_policy_tbl_t partial_tbl = { partial, 1 };
    led_fixture_t h;
    led_fixture_init(&h, 4, 0x23u);
    TF_REQUIRE(led_policy_bind(&h.sm, &partial_tbl) == COMMON_OK);
    post_evt(&h.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(h.sm.stats.unknown_events == 1);
    TF_REQUIRE(led_sm_stack_depth(&h.sm) == 0);
}

/* ---------- UT-LED-02: preemption / restore / stack-full semantics ---------- */

static void test_ut_led_02(void)
{
    led_fixture_t f;
    led_fixture_init(&f, 3, 1u); /* test vector stack capacity 3 */

    /* First claim: POWER_ON (lowest). */
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_POWER_ON, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 1);
    const evt_log_line_t *ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->module == EVT_MOD_LED && ln->event_id == LED_EVT_ID_ARBITRATE);
    uint32_t want_winner = ((uint32_t)LED_STATE_POWER_ON << 16) |
                           ((uint32_t)LED_PRIO_POWER_ON << 8) | (uint32_t)LED_SRC_SYS;
    TF_REQUIRE(ln->arg0 == want_winner);
    TF_REQUIRE(((ln->arg1 >> 16) & 0xFFu) == 0u);

    /* Higher claim preempts: RECORDING from CAM. */
    post_evt(&f.sm, LED_SRC_CAM, LED_STATE_RECORDING, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(f.sm.stats.preempts == 1);
    TF_REQUIRE(f.sm.stats.winner_changes == 2);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 2);
    ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_ARBITRATE);
    want_winner = ((uint32_t)LED_STATE_RECORDING << 16) |
                  ((uint32_t)LED_PRIO_RECORDING << 8) | (uint32_t)LED_SRC_CAM;
    TF_REQUIRE(ln->arg0 == want_winner);
    TF_REQUIRE(((ln->arg1 >> 16) & 0xFFu) == LED_SM_FLAG_PREEMPT);

    /* LOW_BATTERY (highest) preempts again. */
    post_evt(&f.sm, LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(f.sm.stats.preempts == 2);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 3);

    /* Stack full: a higher-than-lowest claim evicts the lowest frame. */
    post_evt(&f.sm, LED_SRC_WIF, LED_STATE_ERROR, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(f.sm.stats.stack_overflow == 1);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 3);
    ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_STACK_OVERFLOW);
    TF_REQUIRE(ln->arg1 == 0u); /* 0 = lowest frame evicted to admit the new claim */
    TF_REQUIRE(f.sm.stats.no_change >= 1); /* winner (LOW_BATTERY) unchanged */

    /* Restore chain: clearing the winner exposes the previous claims in order. */
    post_evt(&f.sm, LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(f.sm.stats.restores == 1);
    ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_ARBITRATE);
    TF_REQUIRE(ln->arg0 == (((uint32_t)LED_STATE_ERROR << 16) |
                            ((uint32_t)LED_PRIO_ERROR << 8) | (uint32_t)LED_SRC_WIF));
    TF_REQUIRE(((ln->arg1 >> 16) & 0xFFu) == LED_SM_FLAG_RESTORE);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 2);

    /* CLEAR with LED_STATE_NONE withdraws the shadowed CAM claim without a
     * winner change; the stack shrinks to the remaining WIF claim. */
    post_evt(&f.sm, LED_SRC_CAM, LED_STATE_NONE, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 1);
    TF_REQUIRE(f.sm.stats.restores == 1);
    post_evt(&f.sm, LED_SRC_WIF, LED_STATE_ERROR, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 0);
    TF_REQUIRE(f.sm.stats.restores == 2);
    ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_ARBITRATE);
    TF_REQUIRE(ln->arg0 == 0u); /* no active claim */
    TF_REQUIRE(((ln->arg1 >> 16) & 0xFFu) == (LED_SM_FLAG_RESTORE | LED_SM_FLAG_DEFAULT));

    /* Stack-full drop: lowest-priority new claim is rejected with FULL. */
    led_fixture_t g;
    led_fixture_init(&g, 3, 2u);
    post_evt(&g.sm, LED_SRC_AUD, LED_STATE_CHARGING, LED_LEVEL_ASSERT, COMMON_OK);
    post_evt(&g.sm, LED_SRC_WIF, LED_STATE_ERROR, LED_LEVEL_ASSERT, COMMON_OK);
    post_evt(&g.sm, LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(led_sm_stack_depth(&g.sm) == 3);
    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_ERR_FULL);
    TF_REQUIRE(led_sm_stack_depth(&g.sm) == 3);
    TF_REQUIRE(g.sm.stats.stack_overflow == 1);
    ln = last_log(&g.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_STACK_OVERFLOW &&
               ln->fault == FAULT_OVERFLOW && ln->arg1 == 1u);

    /* Stale clear: free one slot, let CAM hold RECORDING (shadowed by ERROR),
     * then clearing ERROR is rejected as stale. */
    post_evt(&g.sm, LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_CLEAR, COMMON_OK);
    post_evt(&g.sm, LED_SRC_CAM, LED_STATE_RECORDING, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(g.sm.stats.winner_changes > 0);
    uint64_t stale_before = g.sm.stats.stale_clears;
    post_evt(&g.sm, LED_SRC_CAM, LED_STATE_ERROR, LED_LEVEL_CLEAR, COMMON_ERR_NOT_FOUND);
    TF_REQUIRE(g.sm.stats.stale_clears == stale_before + 1);
    ln = last_log(&g.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_STALE_CLEAR && ln->fault == FAULT_STALE);
}

/* ---------- UT-LED-03: boot default (P-LED-04) + state->pattern via injection ---------- */

static void test_ut_led_03(void)
{
    led_fixture_t f;
    led_fixture_init(&f, 4, 0x33u);

    /* Boot default writes OFF once. */
    TF_REQUIRE(led_sm_current_out(&f.sm) == NULL);
    TF_REQUIRE(led_sm_apply_default(&f.sm) == COMMON_OK);
    const led_out_t *cur = led_sm_current_out(&f.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_OFF &&
               cur->pattern == LED_PATTERN_UNKNOWN);
    TF_REQUIRE(f.sm.stats.sink_writes == 1);
    TF_REQUIRE(led_sink_mock_count(&f.mock) == 1);
    const evt_log_line_t *ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_DEFAULT_APPLIED);
    TF_REQUIRE(ln->fault == FAULT_NONE);

    /* Under the default table every winner resolves to OFF, so no further write. */
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    post_evt(&f.sm, LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_ASSERT, COMMON_OK);
    post_evt(&f.sm, LED_SRC_BAT, LED_STATE_NONE, LED_LEVEL_CLEAR, COMMON_OK);
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_NONE, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(f.sm.stats.winner_changes >= 3);
    TF_REQUIRE(f.sm.stats.sink_writes == 1);
    TF_REQUIRE(f.mock.set_calls == 1);
    cur = led_sm_current_out(&f.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_OFF);

    /* Injected table: state -> pattern writes only on output change. */
    led_fixture_t g;
    led_fixture_init(&g, 4, 0x34u);
    TF_REQUIRE(led_policy_bind(&g.sm, &k_test_policy) == COMMON_OK);
    TF_REQUIRE(led_sm_apply_default(&g.sm) == COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 1); /* default OFF */

    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_POWER_ON, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 2);
    cur = led_sm_current_out(&g.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_ON &&
               cur->pattern == LED_PATTERN_UNKNOWN);

    /* Same pattern output for READY (also ON): no extra write. */
    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 2);

    post_evt(&g.sm, LED_SRC_CAM, LED_STATE_RECORDING, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 3);
    cur = led_sm_current_out(&g.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_BLINK_PATTERN &&
               cur->pattern == LED_PATTERN_BREATHE);

    post_evt(&g.sm, LED_SRC_CAM, LED_STATE_RECORDING, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 4); /* restore to READY = ON */
    cur = led_sm_current_out(&g.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_ON);
    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(g.sm.stats.sink_writes == 5); /* no winner -> default OFF */
    cur = led_sm_current_out(&g.sm);
    TF_REQUIRE(cur != NULL && cur->action == LED_ACTION_OFF &&
               cur->pattern == LED_PATTERN_UNKNOWN);

    TF_REQUIRE(led_sink_mock_count(&g.mock) == 5);
    TF_REQUIRE(led_sink_mock_at(&g.mock, 0)->out.action == LED_ACTION_OFF);
    TF_REQUIRE(led_sink_mock_at(&g.mock, 1)->out.action == LED_ACTION_ON);
    TF_REQUIRE(led_sink_mock_at(&g.mock, 2)->out.pattern == LED_PATTERN_BREATHE);
    TF_REQUIRE(led_sink_mock_at(&g.mock, 3)->out.action == LED_ACTION_ON);
    TF_REQUIRE(led_sink_mock_at(&g.mock, 4)->out.action == LED_ACTION_OFF);
}

/* ---------- UT-LED-04: non-blocking sink guard ---------- */

typedef struct {
    led_test_clock_t *clk;
    uint64_t step;
    uint64_t calls;
} blocking_sink_ctx_t;

static void blocking_sink_set(void *ctx, led_id_t id, led_out_t out)
{
    blocking_sink_ctx_t *b = ctx;
    (void)id;
    (void)out;
    b->calls++;
    b->clk->value += b->step; /* test vector: virtual time advances inside the call */
}

typedef struct {
    uint64_t calls;
} quiet_sink_ctx_t;

static void quiet_sink_set(void *ctx, led_id_t id, led_out_t out)
{
    quiet_sink_ctx_t *q = ctx;
    (void)id;
    (void)out;
    q->calls++;
}

static void test_ut_led_04(void)
{
    mono_clock_clear_source();
    led_sink_guard_t guard;
    memset(&guard, 0, sizeof(guard));

    /* No clock installed: guard is not timed, write succeeds. */
    quiet_sink_ctx_t quiet = { 0 };
    const led_sink_ops_t quiet_ops = { .set = quiet_sink_set };
    led_out_t on = { LED_ACTION_ON, LED_PATTERN_UNKNOWN };
    TF_REQUIRE(led_sink_write(&quiet_ops, &quiet, 1u, on, &guard) == COMMON_OK);
    TF_REQUIRE(guard.checks == 0 && guard.violations == 0);
    TF_REQUIRE(quiet.calls == 1);

    /* Deterministic clock that does not advance inside the sink: zero elapsed. */
    led_test_clock_t clk = { .value = 100u }; /* test vector */
    mono_clock_set_source(led_clock_fn, &clk);
    TF_REQUIRE(led_sink_write(&quiet_ops, &quiet, 1u, on, &guard) == COMMON_OK);
    TF_REQUIRE(guard.checks == 1 && guard.violations == 0 && guard.max_elapsed_ns == 0);
    TF_REQUIRE(led_sink_write(&quiet_ops, &quiet, 1u, on, NULL) == COMMON_OK);

    /* Sink that waits (clock advances) is a LED-04 violation. */
    blocking_sink_ctx_t block = { .clk = &clk, .step = 7u, .calls = 0 }; /* test vector */
    const led_sink_ops_t block_ops = { .set = blocking_sink_set };
    TF_REQUIRE(led_sink_write(&block_ops, &block, 1u, on, &guard) == COMMON_ERR_BLOCKED);
    TF_REQUIRE(guard.checks == 2 && guard.violations == 1);
    TF_REQUIRE(guard.max_elapsed_ns == 7u);

    /* Through the state machine: blocked sink surfaces as COMMON_ERR_BLOCKED. */
    led_sm_frame_t stack[2];
    led_sm_t sm;
    evt_log_line_t log_store[8];
    evt_log_t log;
    evt_log_init(&log, log_store, 8);
    mono_clock_set_source(led_clock_fn, &clk);
    TF_REQUIRE(led_sm_init(&sm, &block_ops, &block, 1u, stack, 2, &guard, &log) == COMMON_OK);
    led_evt_t evt = { LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT };
    TF_REQUIRE(led_sm_post(&sm, &evt) == COMMON_ERR_BLOCKED);
    TF_REQUIRE(guard.violations == 2);
    const evt_log_line_t *ln = last_log(&log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_SINK_BLOCKED &&
               ln->fault == FAULT_BLOCKED);

    /* Boot-default write also reports the blocked status and logs it. */
    led_sm_t sm2;
    led_sm_frame_t stack2[2];
    evt_log_line_t log2_store[4];
    evt_log_t log2;
    evt_log_init(&log2, log2_store, 4);
    TF_REQUIRE(led_sm_init(&sm2, &block_ops, &block, 1u, stack2, 2, &guard, &log2) ==
               COMMON_OK);
    TF_REQUIRE(led_sm_apply_default(&sm2) == COMMON_ERR_BLOCKED);
    ln = last_log(&log2);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_DEFAULT_APPLIED &&
               ln->fault == FAULT_BLOCKED);

    /* Invalid sink ops never reach a write. */
    led_sink_ops_t no_set = { NULL };
    TF_REQUIRE(led_sink_write(NULL, &block, 1u, on, &guard) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(led_sink_write(&no_set, &block, 1u, on, &guard) == COMMON_ERR_NOT_CONFIGURED);
    mono_clock_clear_source();
}

/* ---------- UT-LED-05: single writer, unknown events, ties, init validation ---------- */

static void test_ut_led_05(void)
{
    led_fixture_t f;
    led_fixture_init(&f, 2, 0x55u);

    /* Invalid arguments. */
    TF_REQUIRE(led_sm_post(NULL, NULL) == COMMON_ERR_INVALID_ARG);
    led_evt_t good = { LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT };
    TF_REQUIRE(led_sm_post(&f.sm, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_sm_post(NULL, &good) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_sm_init(NULL, led_sink_mock_ops(), &f.mock, 1u, f.stack, 2, NULL,
                           NULL) == COMMON_ERR_INVALID_ARG);
    led_sm_t tmp;
    TF_REQUIRE(led_sm_init(&tmp, led_sink_mock_ops(), &f.mock, 1u, NULL, 2, NULL, NULL) ==
               COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_sm_init(&tmp, led_sink_mock_ops(), &f.mock, 1u, f.stack, 0, NULL, NULL) ==
               COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(led_sm_init(&tmp, NULL, &f.mock, 1u, f.stack, 2, NULL, NULL) ==
               COMMON_ERR_NOT_CONFIGURED);

    /* Unknown events: bad state, bad level, bad source are ignored + counted. */
    led_evt_t bad_state = { LED_SRC_SYS, LED_STATE_NONE, LED_LEVEL_ASSERT };
    TF_REQUIRE(led_sm_post(&f.sm, &bad_state) == COMMON_ERR_UNKNOWN_EVENT);
    led_evt_t bad_state2 = { LED_SRC_SYS, LED_STATE_COUNT, LED_LEVEL_ASSERT };
    TF_REQUIRE(led_sm_post(&f.sm, &bad_state2) == COMMON_ERR_UNKNOWN_EVENT);
    led_evt_t bad_level = { LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_COUNT };
    TF_REQUIRE(led_sm_post(&f.sm, &bad_level) == COMMON_ERR_UNKNOWN_EVENT);
    led_evt_t bad_src = { LED_SRC_COUNT, LED_STATE_READY, LED_LEVEL_ASSERT };
    TF_REQUIRE(led_sm_post(&f.sm, &bad_src) == COMMON_ERR_UNKNOWN_EVENT);
    led_evt_t bad_clear = { LED_SRC_SYS, LED_STATE_COUNT, LED_LEVEL_CLEAR };
    TF_REQUIRE(led_sm_post(&f.sm, &bad_clear) == COMMON_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(f.sm.stats.unknown_events == 5);
    TF_REQUIRE(f.sm.stats.events == 5);
    TF_REQUIRE(led_sm_stack_depth(&f.sm) == 0);
    const evt_log_line_t *ln = last_log(&f.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_UNKNOWN &&
               ln->fault == FAULT_UNKNOWN_EVENT);
    TF_REQUIRE(ln->arg0 == (((uint32_t)LED_LEVEL_CLEAR << 8) | (uint32_t)LED_SRC_SYS));
    TF_REQUIRE(ln->arg1 == (uint32_t)LED_STATE_COUNT);

    /* Idempotent repeat: counted as no_change, never writes. */
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    uint64_t writes = f.sm.stats.sink_writes;
    uint64_t changes = f.sm.stats.winner_changes;
    post_evt(&f.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(f.sm.stats.winner_changes == changes);
    TF_REQUIRE(f.sm.stats.no_change == 1);
    TF_REQUIRE(f.sm.stats.sink_writes == writes);
    TF_REQUIRE(f.mock.set_calls == writes);

    /* Clear of a state nothing holds is an idempotent no-op. */
    post_evt(&f.sm, LED_SRC_BAT, LED_STATE_NONE, LED_LEVEL_CLEAR, COMMON_OK);
    TF_REQUIRE(f.sm.stats.no_change == 2);

    /* Shadowed claim (accepted, winner unchanged) performs no write. */
    post_evt(&f.sm, LED_SRC_CAM, LED_STATE_POWER_ON, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(f.sm.stats.no_change == 3);
    TF_REQUIRE(f.sm.stats.sink_writes == writes);
    TF_REQUIRE(f.sm.stats.winner_changes == changes);
    TF_REQUIRE(f.mock.set_calls == writes);

    /* Single writer invariant: mock call count equals sink_writes; id always set. */
    TF_REQUIRE(f.mock.set_calls == f.sm.stats.sink_writes);
    for (size_t i = 0; i < led_sink_mock_count(&f.mock); ++i) {
        const led_sink_mock_rec_t *rec = led_sink_mock_at(&f.mock, i);
        TF_REQUIRE(rec != NULL && rec->id == 0x55u);
    }

    /* Tie: equal priority resolved deterministically by source enum order. */
    static const led_policy_entry_t tie_entries[] = {
        { LED_STATE_READY, "ready", LED_PRIO_READY, LED_PATTERN_ON },
        { LED_STATE_CONNECTED, "connected", LED_PRIO_READY, LED_PATTERN_ON },
    };
    static const led_policy_tbl_t tie_tbl = { tie_entries, 2 };
    led_fixture_t g;
    led_fixture_init(&g, 4, 0x56u);
    TF_REQUIRE(led_policy_bind(&g.sm, &tie_tbl) == COMMON_OK);
    post_evt(&g.sm, LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT, COMMON_OK);
    post_evt(&g.sm, LED_SRC_CAM, LED_STATE_CONNECTED, LED_LEVEL_ASSERT, COMMON_OK);
    TF_REQUIRE(g.sm.stats.ties == 1);
    /* SYS (lower enum value) still wins the tie, so the winner did not change. */
    TF_REQUIRE(g.sm.stats.winner_changes == 1);
    ln = last_log(&g.log);
    TF_REQUIRE(ln != NULL && ln->event_id == LED_EVT_ID_ARBITRATE);
    TF_REQUIRE((ln->arg0 & 0xFFu) == (uint32_t)LED_SRC_SYS);

    /* Mock helpers are NULL-safe. */
    TF_REQUIRE(led_sink_mock_count(NULL) == 0);
    TF_REQUIRE(led_sink_mock_at(NULL, 0) == NULL);
    TF_REQUIRE(led_sm_stack_depth(NULL) == 0);
    TF_REQUIRE(led_sm_current_out(NULL) == NULL);
}

const ut_case_t led_cases[] = {
    UT_CASE("UT-LED-01", test_ut_led_01),
    UT_CASE("UT-LED-02", test_ut_led_02),
    UT_CASE("UT-LED-03", test_ut_led_03),
    UT_CASE("UT-LED-04", test_ut_led_04),
    UT_CASE("UT-LED-05", test_ut_led_05),
};

const size_t led_cases_count = sizeof(led_cases) / sizeof(led_cases[0]);
