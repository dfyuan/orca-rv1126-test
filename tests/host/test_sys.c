#include "test_harness.h"

#include <string.h>

#include "common/common_types.h"
#include "common/evt_log.h"
#include "common/fault_inject.h"
#include "common/mono_clock.h"
#include "common/sys_init_order.h"
#include "common/watchdog_policy.h"

/* SYS unit tests (UT-SYS-01..04, trace.md §8).
 * All numeric values used here are test vectors injected by the test, not
 * product defaults or hardware parameters (R-3). */

/* ---------- helpers ---------- */

typedef struct {
    uint64_t value;
} test_clock_t;

static uint64_t test_clock_fn(void *ctx)
{
    test_clock_t *c = ctx;
    return c->value;
}

/* ---------- UT-SYS-01: monotonic clock injection + init order table ---------- */

static void test_ut_sys_01(void)
{
    mono_clock_clear_source();
    TF_REQUIRE(!mono_clock_source_installed());
    TF_REQUIRE(mono_clock_ns() == MONO_CLOCK_NS_UNSET);
    TF_REQUIRE(mono_clock_regress_count() == 0);

    test_clock_t clk = { .value = 1000u }; /* test vector */
    mono_clock_set_source(test_clock_fn, &clk);
    TF_REQUIRE(mono_clock_source_installed());
    TF_REQUIRE(mono_clock_ns() == 1000u);
    TF_REQUIRE(mono_clock_ns() == 1000u);
    TF_REQUIRE(mono_clock_regress_count() == 0);

    clk.value = 2500u; /* test vector */
    TF_REQUIRE(mono_clock_ns() == 2500u);

    /* Regression is clamped to the last published value and counted. */
    clk.value = 100u;
    TF_REQUIRE(mono_clock_ns() == 2500u);
    TF_REQUIRE(mono_clock_regress_count() == 1);
    clk.value = 3000u;
    TF_REQUIRE(mono_clock_ns() == 3000u);
    TF_REQUIRE(mono_clock_regress_count() == 1);

    mono_clock_reset_stats();
    TF_REQUIRE(mono_clock_regress_count() == 0);

    mono_clock_clear_source();
    TF_REQUIRE(!mono_clock_source_installed());
    TF_REQUIRE(mono_clock_ns() == MONO_CLOCK_NS_UNSET);

    /* Shared init order placeholder table: ordering only, every delay UNSET. */
    TF_REQUIRE(sys_init_order_count == (size_t)SYS_INIT_STAGE_COUNT);
    for (size_t i = 0; i < sys_init_order_count; ++i) {
        const sys_init_order_entry_t *e = sys_init_order_at(sys_init_order[i].stage);
        TF_REQUIRE(e == &sys_init_order[i]);
        TF_REQUIRE(e->delay_known == false);
        TF_REQUIRE(e->delay_ns == SYS_INIT_DELAY_UNSET);
        TF_REQUIRE(e->unknown_ref != NULL && e->unknown_ref[0] != '\0');
        TF_REQUIRE(e->proposed_ref != NULL && strcmp(e->proposed_ref, "P-SHR-01") == 0);
        TF_REQUIRE(e->step_name != NULL && e->step_name[0] != '\0');
    }
    TF_REQUIRE(sys_init_order[0].stage == SYS_INIT_POWER_RAIL);
    TF_REQUIRE(sys_init_order[1].stage == SYS_INIT_CLOCK);
    TF_REQUIRE(sys_init_order[2].stage == SYS_INIT_RESET_RELEASE);
    TF_REQUIRE(sys_init_order[3].stage == SYS_INIT_BUS);
    TF_REQUIRE(sys_init_order[4].stage == SYS_INIT_FUNCTION_LINK);
    TF_REQUIRE(sys_init_order_at((sys_init_stage_t)99) == NULL);
}

/* ---------- UT-SYS-02: watchdog policy placeholder ---------- */

static void test_ut_sys_02(void)
{
    watchdog_policy_t p = watchdog_policy_default();
    TF_REQUIRE(p.enabled == true);
    TF_REQUIRE(p.timeout_known == false);
    TF_REQUIRE(p.timeout_ns == WATCHDOG_TIMEOUT_UNSET);
    TF_REQUIRE(p.unknown_ref != NULL && strcmp(p.unknown_ref, WATCHDOG_UNKNOWN_REF) == 0);
    TF_REQUIRE(watchdog_policy_validate(&p) == COMMON_OK);

    watchdog_action_t action = WATCHDOG_ACTION_COUNT;
    TF_REQUIRE(watchdog_policy_decide(&p, &action) == COMMON_OK);
    TF_REQUIRE(action == WATCHDOG_ACTION_NOT_CONFIGURED);
    TF_REQUIRE(strcmp(watchdog_action_name(action), "NOT_CONFIGURED") == 0);
    TF_REQUIRE(strcmp(watchdog_action_name(WATCHDOG_ACTION_ARM), "ARM") == 0);
    TF_REQUIRE(strcmp(watchdog_action_name(WATCHDOG_ACTION_DISABLED), "DISABLED") == 0);
    TF_REQUIRE(strcmp(watchdog_action_name(WATCHDOG_ACTION_COUNT), COMMON_UNKNOWN_TAG) == 0);

    /* Inconsistent configs are rejected and leave the policy unchanged. */
    watchdog_policy_t before = p;
    watchdog_config_t bad = { .enabled = true, .timeout_known = true, .timeout_ns = 0 };
    TF_REQUIRE(watchdog_policy_configure(&p, &bad) == COMMON_ERR_INVALID_ARG);
    bad.timeout_ns = WATCHDOG_TIMEOUT_UNSET;
    TF_REQUIRE(watchdog_policy_configure(&p, &bad) == COMMON_ERR_INVALID_ARG);
    bad.timeout_known = false;
    bad.timeout_ns = 5000u; /* test vector: unknown timeout must stay UNSET */
    TF_REQUIRE(watchdog_policy_configure(&p, &bad) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(memcmp(&p, &before, sizeof(p)) == 0);
    TF_REQUIRE(watchdog_policy_configure(NULL, &bad) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(watchdog_policy_configure(&p, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(watchdog_policy_validate(NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(watchdog_policy_decide(NULL, &action) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(watchdog_policy_decide(&p, NULL) == COMMON_ERR_INVALID_ARG);

    /* Disabled policy: reject any arm request. */
    watchdog_config_t disabled = { .enabled = false, .timeout_known = false,
                                   .timeout_ns = WATCHDOG_TIMEOUT_UNSET };
    TF_REQUIRE(watchdog_policy_configure(&p, &disabled) == COMMON_OK);
    TF_REQUIRE(p.unknown_ref != NULL);
    TF_REQUIRE(watchdog_policy_decide(&p, &action) == COMMON_OK);
    TF_REQUIRE(action == WATCHDOG_ACTION_DISABLED);

    /* Configured timeout (test vector) resolves to ARM. */
    watchdog_config_t armed = { .enabled = true, .timeout_known = true,
                                .timeout_ns = 7000u };
    TF_REQUIRE(watchdog_policy_configure(&p, &armed) == COMMON_OK);
    TF_REQUIRE(p.timeout_known == true && p.timeout_ns == 7000u && p.unknown_ref == NULL);
    TF_REQUIRE(watchdog_policy_validate(&p) == COMMON_OK);
    TF_REQUIRE(watchdog_policy_decide(&p, &action) == COMMON_OK);
    TF_REQUIRE(action == WATCHDOG_ACTION_ARM);

    /* Expiry hook: only fires for ARM policy with an armed injection point. */
    fault_inject_point_t slots[2];
    fault_inject_registry_t reg;
    fault_inject_registry_init(&reg, slots, 2);
    fault_inject_point_t *hook = watchdog_policy_hook(&reg);
    TF_REQUIRE(hook != NULL);
    TF_REQUIRE(strcmp(hook->name, WATCHDOG_INJECT_TIMEOUT) == 0);

    fault_code_t fault = FAULT_NONE;
    TF_REQUIRE(watchdog_policy_expired(&p, hook, &fault) == false);
    fault_inject_arm(hook, FAULT_TIMEOUT, 1);
    TF_REQUIRE(watchdog_policy_expired(&p, hook, &fault) == true);
    TF_REQUIRE(fault == FAULT_TIMEOUT);
    TF_REQUIRE(watchdog_policy_expired(&p, hook, &fault) == false);

    watchdog_policy_t dflt = watchdog_policy_default();
    fault_inject_arm(hook, FAULT_TIMEOUT, FAULT_INJECT_ALWAYS);
    TF_REQUIRE(watchdog_policy_expired(&dflt, hook, &fault) == false);
    TF_REQUIRE(watchdog_policy_expired(&p, NULL, &fault) == false);
}

/* ---------- UT-SYS-03: fault injection registry + recovery ---------- */

static void test_ut_sys_03(void)
{
    fault_inject_point_t slots[2];
    fault_inject_registry_t reg;
    fault_inject_registry_init(&reg, slots, 2);
    TF_REQUIRE(reg.used == 0);

    fault_inject_point_t *p1 = fault_inject_register(&reg, "ut.point.one");
    fault_inject_point_t *p2 = fault_inject_register(&reg, "ut.point.two");
    TF_REQUIRE(p1 != NULL && p2 != NULL);
    TF_REQUIRE(p1 != p2);
    TF_REQUIRE(fault_inject_register(&reg, "ut.point.one") == p1); /* lookup-or-create */
    TF_REQUIRE(fault_inject_find(&reg, "ut.point.one") == p1);
    TF_REQUIRE(fault_inject_find(&reg, "ut.missing") == NULL);
    TF_REQUIRE(fault_inject_register(&reg, "ut.point.three") == NULL); /* full */
    TF_REQUIRE(fault_inject_register(&reg, NULL) == NULL);
    TF_REQUIRE(fault_inject_find(NULL, "ut.point.one") == NULL);

    fault_code_t code = FAULT_NONE;
    TF_REQUIRE(fault_inject_check(p1, &code) == false); /* unarmed */

    fault_inject_arm(p1, FAULT_HAL, 2); /* test vector: 2 finite fires */
    TF_REQUIRE(fault_inject_check(p1, &code) == true && code == FAULT_HAL);
    TF_REQUIRE(p1->fired == 1 && p1->remaining == 1 && p1->armed == true);
    TF_REQUIRE(fault_inject_check(NULL, &code) == false);
    TF_REQUIRE(fault_inject_check(p1, &code) == true && code == FAULT_HAL);
    TF_REQUIRE(p1->fired == 2 && p1->remaining == 0 && p1->armed == false);
    TF_REQUIRE(fault_inject_check(p1, &code) == false); /* budget spent */

    /* Re-arming resets the fired counter; ALWAYS keeps firing; 0 disarms. */
    fault_inject_arm(p1, FAULT_TIMEOUT, FAULT_INJECT_ALWAYS);
    TF_REQUIRE(p1->fired == 0 && p1->armed == true);
    for (int i = 0; i < 5; ++i) {
        code = FAULT_NONE;
        TF_REQUIRE(fault_inject_check(p1, &code) == true && code == FAULT_TIMEOUT);
    }
    TF_REQUIRE(p1->fired == 5);
    fault_inject_arm(p1, FAULT_TIMEOUT, 0);
    TF_REQUIRE(p1->armed == false);
    TF_REQUIRE(fault_inject_check(p1, &code) == false);

    fault_inject_arm(p2, FAULT_INJECTED, FAULT_INJECT_ALWAYS);
    fault_inject_disarm(p2);
    TF_REQUIRE(p2->armed == false && fault_inject_check(p2, &code) == false);
    fault_inject_disarm(NULL);
    fault_inject_arm(NULL, FAULT_HAL, 1);

    /* Recovery: disarm/settle restores normal behaviour at the next check. */
    fault_inject_arm(p1, FAULT_HAL, 1);
    TF_REQUIRE(fault_inject_check(p1, &code) == true);
    TF_REQUIRE(fault_inject_check(p1, &code) == false);

    fault_inject_registry_init(NULL, slots, 2);
    fault_inject_registry_init(&reg, NULL, 0);
    TF_REQUIRE(fault_inject_register(&reg, "x") == NULL);
}

/* ---------- UT-SYS-04: evt_log ring, counters and text export ---------- */

static void test_ut_sys_04(void)
{
    evt_log_line_t storage[3]; /* test vector: ring capacity 3 */
    evt_log_t log;
    evt_log_init(&log, storage, 3);
    TF_REQUIRE(evt_log_count(&log) == 0);
    TF_REQUIRE(evt_log_at(&log, 0) == NULL);
    TF_REQUIRE(evt_log_dropped(&log) == 0);

    /* Invalid registry/module/fault leaves the ring unchanged. */
    TF_REQUIRE(evt_log_emit(NULL, EVT_MOD_COMMON, 1, FAULT_NONE, 0, 0) == false);
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_COUNT, 1, FAULT_NONE, 0, 0) == false);
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_COMMON, 1, FAULT_COUNT, 0, 0) == false);
    TF_REQUIRE(evt_log_count(&log) == 0);
    TF_REQUIRE(log.emitted == 0);

    mono_clock_clear_source();
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_CAM, 7, FAULT_NONE, 3, 4) == true);
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_LED, 8, FAULT_STALE, 5, 6) == true);
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_AUD, 9, FAULT_HAL, 7, 8) == true);
    TF_REQUIRE(evt_log_count(&log) == 3);
    TF_REQUIRE(evt_log_dropped(&log) == 0);

    const evt_log_line_t *l0 = evt_log_at(&log, 0);
    TF_REQUIRE(l0 != NULL && l0->seq == 0 && l0->module == EVT_MOD_CAM && l0->event_id == 7);
    TF_REQUIRE(l0->fault == FAULT_NONE && l0->arg0 == 3 && l0->arg1 == 4);
    TF_REQUIRE(l0->ts_ns == MONO_CLOCK_NS_UNSET);
    evt_log_line_t l0_copy = *l0; /* ring slots are reused on overflow */

    /* Overflow overwrites the oldest line and counts dropped. */
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_IMU, 10, FAULT_OVERFLOW, 9, 10) == true);
    TF_REQUIRE(evt_log_count(&log) == 3);
    TF_REQUIRE(evt_log_dropped(&log) == 1);
    TF_REQUIRE(evt_log_at(&log, 0)->seq == 1);
    TF_REQUIRE(evt_log_at(&log, 2)->seq == 3);
    TF_REQUIRE(evt_log_at(&log, 3) == NULL);
    TF_REQUIRE(evt_log_at(NULL, 0) == NULL);
    TF_REQUIRE(evt_log_count(NULL) == 0);
    TF_REQUIRE(evt_log_dropped(NULL) == 0);

    /* Text export of one line (key=value) with ts UNKNOWN when no clock. */
    char buf[160];
    size_t n = evt_log_format(&l0_copy, buf, sizeof(buf));
    TF_REQUIRE(n == strlen(buf));
    TF_REQUIRE(strcmp(buf,
                      "seq=0 ts_ns=UNKNOWN mod=cam evt=7 fault=NONE a0=3 a1=4") == 0);

    /* Truncation is NUL-terminated and reports the bytes actually written. */
    char small[12];
    size_t nt = evt_log_format(&l0_copy, small, sizeof(small));
    TF_REQUIRE(nt == sizeof(small) - 1);
    TF_REQUIRE(small[sizeof(small) - 1] == '\0');
    TF_REQUIRE(evt_log_format(&l0_copy, small, 0) == 0);
    TF_REQUIRE(evt_log_format(NULL, buf, sizeof(buf)) == 0);
    TF_REQUIRE(evt_log_format(&l0_copy, NULL, sizeof(buf)) == 0);

    /* With an injected clock the timestamp is rendered as a number. */
    test_clock_t clk = { .value = 4242u }; /* test vector */
    mono_clock_set_source(test_clock_fn, &clk);
    TF_REQUIRE(evt_log_emit(&log, EVT_MOD_WIF, 11, FAULT_NONE, 0, 0) == true);
    const evt_log_line_t *lnew = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(lnew != NULL && lnew->ts_ns == 4242u);
    TF_REQUIRE(evt_log_format(lnew, buf, sizeof(buf)) > 0);
    TF_CHECK(strstr(buf, "ts_ns=4242") != NULL);
    mono_clock_clear_source();

    TF_REQUIRE(strcmp(evt_module_name(EVT_MOD_LED), "led") == 0);
    TF_REQUIRE(strcmp(evt_module_name(EVT_MOD_BAT), "bat") == 0);
    TF_REQUIRE(strcmp(evt_module_name(EVT_MOD_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(fault_code_name(FAULT_BLOCKED), "BLOCKED") == 0);
    TF_REQUIRE(strcmp(fault_code_name(FAULT_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(common_status_name(COMMON_ERR_IO), "IO") == 0);
    TF_REQUIRE(strcmp(common_status_name(COMMON_ERR_COUNT), COMMON_UNKNOWN_TAG) == 0);

    /* Invalid init leaves an unusable log that rejects emits safely. */
    evt_log_t bad;
    evt_log_init(&bad, NULL, 0);
    TF_REQUIRE(evt_log_emit(&bad, EVT_MOD_COMMON, 1, FAULT_NONE, 0, 0) == false);
}

const ut_case_t sys_cases[] = {
    UT_CASE("UT-SYS-01", test_ut_sys_01),
    UT_CASE("UT-SYS-02", test_ut_sys_02),
    UT_CASE("UT-SYS-03", test_ut_sys_03),
    UT_CASE("UT-SYS-04", test_ut_sys_04),
};

const size_t sys_cases_count = sizeof(sys_cases) / sizeof(sys_cases[0]);
