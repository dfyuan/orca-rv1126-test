#include "test_harness.h"

#include <string.h>

#include "battery/bat_types.h"
#include "camera/cam_error.h"
#include "camera/cam_log.h"
#include "camera/cam_load.h"
#include "camera/cam_profile.h"
#include "camera/cam_seq.h"
#include "camera/cam_temp_hook.h"
#include "common/evt_log.h"
#include "common/mono_clock.h"

/* CAM unit tests (UT-CAM-01..07, trace.md §1).
 * All CSV rows, step numerics, versions, timeouts and profiles are injected
 * test vectors (UNK-CAM-06/07/08/09 stay open). */

/* ---------- helpers ---------- */

typedef struct {
    uint64_t value;
    uint64_t step;
} cam_test_clock_t;

static uint64_t cam_clock_step_fn(void *ctx)
{
    cam_test_clock_t *c = ctx;
    c->value += c->step;
    return c->value;
}

static cam_step_t make_unknown_step(cam_step_op_t op)
{
    cam_step_t s;
    memset(&s, 0, sizeof(s));
    s.op = op;
    s.target = "UNKNOWN";
    s.payload = "UNKNOWN";
    s.delay = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, "UNK-CAM-07" };
    s.timeout = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, "UNK-CAM-07" };
    s.arg0 = (cam_u32_value_t){ false, CAM_U32_VALUE_UNSET, "UNK-CAM-08" };
    s.arg1 = (cam_u32_value_t){ false, CAM_U32_VALUE_UNSET, "UNK-CAM-08" };
    s.source = "UNK-CAM-06";
    return s;
}

static void make_standard_steps(cam_step_t steps[CAM_STEP_COUNT])
{
    for (unsigned i = 0; i < (unsigned)CAM_STEP_COUNT; ++i)
        steps[i] = make_unknown_step((cam_step_op_t)i);
}

static cam_param_t make_param(const char *name)
{
    cam_param_t p = { name, COMMON_UNKNOWN_TAG, "UNK-CAM-09" };
    return p;
}

static cam_profile_t make_profile(cam_step_t *steps, cam_param_t *params, size_t param_count,
                                  uint32_t version)
{
    cam_profile_t p;
    memset(&p, 0, sizeof(p));
    p.profile_id = "cam_test_profile";
    p.version = version;
    p.sensor = COMMON_UNKNOWN_TAG;
    p.sensor_source = "UNK-CAM-06";
    p.driver_tag = COMMON_UNKNOWN_TAG;
    p.driver_source = "UNK-CAM-06";
    p.profile_source = "UNK-CAM-06";
    p.steps = steps;
    p.step_count = CAM_STEP_COUNT;
    p.params = params;
    p.param_count = param_count;
    return p;
}

static const char *k_test_csv =
    "# test-vector CSV, not a product profile\n"
    "record,op,id,version,sensor,sensor_source,driver_tag,driver_source,profile_source\n"
    "profile,cam_test_prof,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
    "\n"
    "param,resolution,UNKNOWN,UNK-CAM-09\n"
    "step,power_rail,\"sensor \"\"a\"\", b\",UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,"
    "K:test:1\n"
    "step,clock,CLK,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n"
    "step,reset_release,pwdn,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n"
    "step,i2c_init_write,init,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n"
    "step,stream_start,stream,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";

/* ---------- UT-CAM-01: schema/source rules + CSV -> C generator ---------- */

static void test_ut_cam_01(void)
{
    /* Source classification helpers. */
    TF_REQUIRE(cam_source_classify(NULL) == CAM_SOURCE_KIND_UNMARKED);
    TF_REQUIRE(cam_source_classify("") == CAM_SOURCE_KIND_UNMARKED);
    TF_REQUIRE(cam_source_classify("UNKNOWN") == CAM_SOURCE_KIND_UNKNOWN_TAG);
    TF_REQUIRE(cam_source_classify("UNK-CAM-07") == CAM_SOURCE_KIND_UNK_TAG);
    TF_REQUIRE(cam_source_classify("P-CAM-01") == CAM_SOURCE_KIND_PROPOSED_TAG);
    TF_REQUIRE(cam_source_classify("K:path:12") == CAM_SOURCE_KIND_BASELINE);
    TF_REQUIRE(cam_source_classify("datasheet-1") == CAM_SOURCE_KIND_OTHER);
    TF_REQUIRE(strcmp(cam_source_kind_name(CAM_SOURCE_KIND_BASELINE), "BASELINE") == 0);
    TF_REQUIRE(strcmp(cam_source_kind_name(CAM_SOURCE_KIND_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(!cam_token_marks_unknown(NULL) && !cam_token_marks_unknown(""));
    TF_REQUIRE(cam_token_marks_unknown("UNKNOWN") && cam_token_marks_unknown("UNK-CAM-07") &&
               cam_token_marks_unknown("P-CAM-01"));
    TF_REQUIRE(!cam_token_marks_unknown("5"));
    TF_REQUIRE(cam_source_is_sourced("K:path:1") && cam_source_is_sourced("external"));
    TF_REQUIRE(!cam_source_is_sourced("UNKNOWN") && !cam_source_is_sourced("UNK-CAM-07") &&
               !cam_source_is_sourced("P-CAM-01") && !cam_source_is_sourced(""));
    TF_REQUIRE(cam_source_metadata_ok("UNKNOWN", "UNK-CAM-09"));
    TF_REQUIRE(cam_source_metadata_ok("50", "K:path:1"));
    TF_REQUIRE(!cam_source_metadata_ok("50", "UNK-CAM-09"));
    TF_REQUIRE(!cam_source_metadata_ok("", "K:path:1"));
    TF_REQUIRE(!cam_source_metadata_ok("UNKNOWN", ""));
    TF_REQUIRE(strcmp(cam_step_op_name(CAM_STEP_POWER_RAIL), "power_rail") == 0);
    TF_REQUIRE(strcmp(cam_step_op_name(CAM_STEP_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(cam_status_name(CAM_ERR_ORDER), "ORDER") == 0);
    TF_REQUIRE(strcmp(cam_status_name(CAM_ERR_COUNT), COMMON_UNKNOWN_TAG) == 0);

    /* Schema/source validation of a placeholder profile. */
    cam_step_t steps[CAM_STEP_COUNT];
    make_standard_steps(steps);
    cam_param_t params[2] = { make_param("resolution"), make_param("frame_rate") };
    cam_profile_t prof = make_profile(steps, params, 2, 1u); /* test vector version 1 */
    TF_REQUIRE(cam_profile_validate(&prof) == CAM_OK);
    TF_REQUIRE(!cam_profile_version_known(CAM_PROFILE_VERSION_UNSET));
    TF_REQUIRE(cam_profile_version_known(1u));
    TF_REQUIRE(cam_profile_validate(NULL) == CAM_ERR_INVALID_ARG);

    cam_profile_t bad = prof;
    bad.profile_id = NULL;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.sensor = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.driver_tag = NULL;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.sensor_source = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    bad = prof;
    bad.driver_source = NULL;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    bad = prof;
    bad.profile_source = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    bad = prof;
    bad.sensor = "concrete-sensor"; /* concrete value needs a sourced label */
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    bad.sensor_source = "K:test:1";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_OK);
    bad = prof;
    bad.step_count = 0u;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.steps = NULL;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.params = NULL; /* param_count 2 > 0 */
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad = prof;
    bad.params = NULL;
    bad.param_count = 0u;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_OK);

    bad = prof;
    params[0].name = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    params[0] = make_param("resolution");
    params[0].value = "640"; /* concrete with placeholder source */
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    params[0].source = "K:test:1";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_OK);
    params[0] = make_param("resolution");

    /* Step-level rules. */
    cam_step_t bad_steps[CAM_STEP_COUNT];
    memcpy(bad_steps, steps, sizeof(steps));
    bad = prof;
    bad.steps = bad_steps;
    bad_steps[0].op = (cam_step_op_t)CAM_STEP_COUNT;
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_UNKNOWN_OP);
    memcpy(bad_steps, steps, sizeof(steps));
    bad_steps[0].target = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad_steps[0] = make_unknown_step(CAM_STEP_POWER_RAIL);
    bad_steps[0].source = "";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    /* A known numeric value without a sourced label is rejected. */
    bad_steps[0] = make_unknown_step(CAM_STEP_POWER_RAIL);
    bad_steps[0].delay = (cam_ns_value_t){ true, 5u, NULL };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SOURCE);
    bad_steps[0].source = "K:test:1";
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_OK);
    /* Known numeric must not be UNSET or carry a placeholder ref. */
    bad_steps[0].delay = (cam_ns_value_t){ true, CAM_NS_VALUE_UNSET, NULL };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad_steps[0].delay = (cam_ns_value_t){ true, 5u, "UNK-CAM-07" };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    /* Unknown numeric must be UNSET with an unknown marker. */
    bad_steps[0].delay = (cam_ns_value_t){ false, 5u, "UNK-CAM-07" };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad_steps[0].delay = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, NULL };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad_steps[0].delay = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, "UNK-CAM-07" };
    bad_steps[0].arg0 = (cam_u32_value_t){ true, CAM_U32_VALUE_UNSET, NULL };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);
    bad_steps[0].arg0 = (cam_u32_value_t){ true, 7u, NULL };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_OK);
    bad_steps[0].arg1 = (cam_u32_value_t){ false, 7u, "UNK-CAM-08" };
    TF_REQUIRE(cam_profile_validate(&bad) == CAM_ERR_SCHEMA);

    /* CSV -> C generator: valid input emits a self-contained fragment. */
    char out[8192];
    size_t out_len = 0;
    TF_REQUIRE(cam_profile_gen_c(NULL, out, sizeof(out), &out_len) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_profile_gen_c(k_test_csv, NULL, sizeof(out), &out_len) ==
               CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_profile_gen_c(k_test_csv, out, 0, &out_len) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_profile_gen_c(k_test_csv, out, sizeof(out), &out_len) == CAM_OK);
    TF_REQUIRE(out_len == strlen(out) && out_len > 0u);
    TF_REQUIRE(strstr(out, "const cam_profile_t cam_profile_cam_test_prof") != NULL);
    TF_REQUIRE(strstr(out, ".version = UINT32_C(1)") != NULL);
    TF_REQUIRE(strstr(out, ".step_count = (size_t)5") != NULL);
    TF_REQUIRE(strstr(out, ".param_count = (size_t)1") != NULL);
    TF_REQUIRE(strstr(out, "UNK-CAM-07") != NULL);
    TF_REQUIRE(strstr(out, "sensor \\\"a\\\", b") != NULL);
    TF_REQUIRE(strstr(out, ".known = true") == NULL);

    /* Known numeric cell with sourced label is emitted as a known value. */
    static const char *csv_known =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,5,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_known, out, sizeof(out), NULL) == CAM_OK);
    TF_REQUIRE(strstr(out, ".known = true, .ns = UINT64_C(5)") != NULL);

    /* Malformed CSV cases. */
    static const char *csv_no_profile =
        "step,power_rail,rail,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_no_profile, out, sizeof(out), NULL) == CAM_ERR_SCHEMA);
    TF_REQUIRE(cam_profile_gen_c("", out, sizeof(out), NULL) == CAM_ERR_SCHEMA);
    TF_REQUIRE(cam_profile_gen_c("# only a comment\n", out, sizeof(out), NULL) ==
               CAM_ERR_SCHEMA);
    static const char *csv_bad_cols =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06\n";
    TF_REQUIRE(cam_profile_gen_c(csv_bad_cols, out, sizeof(out), NULL) == CAM_ERR_SCHEMA);
    static const char *csv_bad_ver =
        "profile,cam_k,4294967295,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_bad_ver, out, sizeof(out), NULL) == CAM_ERR_SCHEMA);
    static const char *csv_bad_src =
        "profile,cam_k,1,concrete,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_bad_src, out, sizeof(out), NULL) == CAM_ERR_SOURCE);
    static const char *csv_bad_op =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,bogus,rail,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_bad_op, out, sizeof(out), NULL) == CAM_ERR_UNKNOWN_OP);
    static const char *csv_known_unk_src =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,5,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,UNK-CAM-06\n";
    TF_REQUIRE(cam_profile_gen_c(csv_known_unk_src, out, sizeof(out), NULL) ==
               CAM_ERR_SOURCE);
    static const char *csv_empty_num =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_empty_num, out, sizeof(out), NULL) == CAM_ERR_SCHEMA);
    static const char *csv_param_after_step =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,rail,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,K:test:1\n"
        "param,resolution,UNKNOWN,UNK-CAM-09\n";
    TF_REQUIRE(cam_profile_gen_c(csv_param_after_step, out, sizeof(out), NULL) ==
               CAM_ERR_SCHEMA);
    static const char *csv_unclosed_quote =
        "profile,cam_k,1,UNKNOWN,UNK-CAM-06,UNKNOWN,UNK-CAM-06,K:test:1\n"
        "step,power_rail,\"unterminated,UNKNOWN,UNK-CAM-07,UNK-CAM-07,UNK-CAM-08,UNK-CAM-08,"
        "K:test:1\n";
    TF_REQUIRE(cam_profile_gen_c(csv_unclosed_quote, out, sizeof(out), NULL) ==
               CAM_ERR_SCHEMA);
    /* Too-small output buffer returns FULL and still NUL-terminates. */
    char tiny_out[32];
    TF_REQUIRE(cam_profile_gen_c(k_test_csv, tiny_out, sizeof(tiny_out), NULL) ==
               CAM_ERR_FULL);
    TF_REQUIRE(tiny_out[sizeof(tiny_out) - 1u] == '\0');
}

/* ---------- UT-CAM-02: order model (A-CAM-01) ---------- */

static cam_step_t step_of(cam_step_op_t op)
{
    return make_unknown_step(op);
}

static void set_ops(cam_step_t *steps, const cam_step_op_t *ops, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        steps[i] = step_of(ops[i]);
}

static void test_ut_cam_02(void)
{
    const cam_order_rule_t *rule = cam_order_default_rule();
    TF_REQUIRE(rule != NULL && rule->entry_count == 5u);
    for (unsigned i = 0; i < 5u; ++i) {
        TF_REQUIRE(rule->entries[i].op == (cam_step_op_t)i);
        TF_REQUIRE(rule->entries[i].required == true);
    }
    TF_REQUIRE(rule->entries[4].repeatable == false);
    TF_REQUIRE(rule->entries[0].repeatable == true);

    cam_step_t steps[8];
    cam_order_report_t rep;
    cam_step_op_t ok_ops[] = { CAM_STEP_POWER_RAIL, CAM_STEP_CLOCK, CAM_STEP_CLOCK,
                               CAM_STEP_RESET_RELEASE, CAM_STEP_I2C_INIT_WRITE,
                               CAM_STEP_I2C_INIT_WRITE, CAM_STEP_STREAM_START };
    set_ops(steps, ok_ops, sizeof(ok_ops) / sizeof(ok_ops[0]));
    TF_REQUIRE(cam_order_validate(NULL, steps, 7u, &rep) == CAM_OK);
    TF_REQUIRE(rep.index == 0u && rep.observed == CAM_STEP_COUNT &&
               rep.expected == CAM_STEP_COUNT && !rep.missing_required);

    /* Missing required rank (skip I2C init writes). */
    cam_step_op_t skip_ops[] = { CAM_STEP_POWER_RAIL, CAM_STEP_CLOCK, CAM_STEP_RESET_RELEASE,
                                 CAM_STEP_STREAM_START };
    set_ops(steps, skip_ops, 4u);
    TF_REQUIRE(cam_order_validate(rule, steps, 4u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 3u && rep.observed == CAM_STEP_STREAM_START &&
               rep.expected == CAM_STEP_I2C_INIT_WRITE && rep.missing_required);

    /* Rank going backwards. */
    cam_step_op_t back_ops[] = { CAM_STEP_POWER_RAIL, CAM_STEP_CLOCK, CAM_STEP_RESET_RELEASE,
                                 CAM_STEP_I2C_INIT_WRITE, CAM_STEP_CLOCK };
    set_ops(steps, back_ops, 5u);
    TF_REQUIRE(cam_order_validate(rule, steps, 5u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 4u && rep.observed == CAM_STEP_CLOCK &&
               rep.expected == CAM_STEP_I2C_INIT_WRITE && !rep.missing_required);

    /* Non-repeatable STREAM_START repeated. */
    cam_step_op_t dup_stream[] = { CAM_STEP_POWER_RAIL, CAM_STEP_CLOCK,
                                   CAM_STEP_RESET_RELEASE, CAM_STEP_I2C_INIT_WRITE,
                                   CAM_STEP_STREAM_START, CAM_STEP_STREAM_START };
    set_ops(steps, dup_stream, 6u);
    TF_REQUIRE(cam_order_validate(rule, steps, 6u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 5u && rep.observed == CAM_STEP_STREAM_START &&
               rep.expected == CAM_STEP_STREAM_START && !rep.missing_required);

    /* Required rank missing at the end. */
    set_ops(steps, back_ops, 4u); /* power, clock, reset, i2c (no stream) */
    TF_REQUIRE(cam_order_validate(rule, steps, 4u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 4u && rep.observed == CAM_STEP_COUNT &&
               rep.expected == CAM_STEP_STREAM_START && rep.missing_required);

    /* Empty step list fails when a required rank is configured. */
    TF_REQUIRE(cam_order_validate(rule, NULL, 0u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 0u && rep.expected == CAM_STEP_POWER_RAIL &&
               rep.missing_required);

    /* Unknown op outside the enum. */
    steps[0] = step_of(CAM_STEP_COUNT);
    TF_REQUIRE(cam_order_validate(rule, steps, 1u, &rep) == CAM_ERR_UNKNOWN_OP);
    TF_REQUIRE(cam_order_validate(rule, NULL, 1u, NULL) == CAM_ERR_INVALID_ARG);

    /* Malformed rules. */
    const cam_order_entry_t bad_rule_entries[6] = {
        { CAM_STEP_POWER_RAIL, true, true }, { CAM_STEP_CLOCK, true, true },
        { CAM_STEP_RESET_RELEASE, true, true }, { CAM_STEP_I2C_INIT_WRITE, true, true },
        { CAM_STEP_STREAM_START, false, true }, { CAM_STEP_POWER_RAIL, true, false },
    };
    cam_order_rule_t br = { bad_rule_entries, 6u }; /* > CAM_STEP_COUNT entries */
    TF_REQUIRE(cam_order_validate(&br, steps, 1u, NULL) == CAM_ERR_INVALID_ARG);
    const cam_order_entry_t dup_rule_entries[] = {
        { CAM_STEP_POWER_RAIL, true, true }, { CAM_STEP_POWER_RAIL, true, true } };
    br = (cam_order_rule_t){ dup_rule_entries, 2u };
    TF_REQUIRE(cam_order_validate(&br, &steps[0], 0u, NULL) == CAM_ERR_INVALID_ARG);
    const cam_order_entry_t range_rule_entries[] = {
        { CAM_STEP_COUNT, true, true } };
    br = (cam_order_rule_t){ range_rule_entries, 1u };
    TF_REQUIRE(cam_order_validate(&br, NULL, 0u, NULL) == CAM_ERR_INVALID_ARG);
    br = (cam_order_rule_t){ NULL, 1u };
    TF_REQUIRE(cam_order_validate(&br, NULL, 0u, NULL) == CAM_ERR_INVALID_ARG);
    br = (cam_order_rule_t){ NULL, 0u };
    TF_REQUIRE(cam_order_validate(&br, NULL, 0u, NULL) == CAM_ERR_INVALID_ARG);

    /* Custom rule: op excluded from the model is an order error. */
    const cam_order_entry_t custom_entries[] = {
        { CAM_STEP_POWER_RAIL, true, true } };
    cam_order_rule_t custom = { custom_entries, 1u };
    cam_step_op_t excl_ops[] = { CAM_STEP_POWER_RAIL, CAM_STEP_CLOCK };
    set_ops(steps, excl_ops, 2u);
    TF_REQUIRE(cam_order_validate(&custom, steps, 2u, &rep) == CAM_ERR_ORDER);
    TF_REQUIRE(rep.index == 1u && rep.observed == CAM_STEP_CLOCK &&
               rep.expected == CAM_STEP_POWER_RAIL && !rep.missing_required);
    /* Custom rule with no required ranks accepts an empty sequence. */
    const cam_order_entry_t opt_entries[] = {
        { CAM_STEP_POWER_RAIL, true, false } };
    cam_order_rule_t opt = { opt_entries, 1u };
    TF_REQUIRE(cam_order_validate(&opt, NULL, 0u, NULL) == CAM_OK);
}

/* ---------- UT-CAM-03: finite retry, error codes, executor ---------- */

static void test_ut_cam_03(void)
{
    /* Retry policy validation. */
    cam_retry_policy_t pol;
    TF_REQUIRE(cam_retry_policy_valid(NULL) == CAM_ERR_NOT_CONFIGURED);
    pol = (cam_retry_policy_t){ .configured = false, .max_retries = 2u };
    TF_REQUIRE(cam_retry_policy_valid(&pol) == CAM_ERR_NOT_CONFIGURED);
    pol = (cam_retry_policy_t){ .configured = true, .max_retries = CAM_RETRY_UNSET };
    TF_REQUIRE(cam_retry_policy_valid(&pol) == CAM_ERR_INVALID_ARG);
    pol = (cam_retry_policy_t){ .configured = true, .max_retries = 0u };
    TF_REQUIRE(cam_retry_policy_valid(&pol) == CAM_OK);
    pol = (cam_retry_policy_t){ .configured = true, .max_retries = 2u }; /* test vector */

    cam_hal_mock_record_t hist[32];
    cam_hal_mock_fault_t faults[8];
    cam_hal_mock_t mock;
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_init(NULL, hist, 32, faults, 8) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_hal_mock_init(&mock, NULL, 1, faults, 8) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, NULL, 1) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);

    evt_log_line_t log_store[128];
    evt_log_t log;
    evt_log_init(&log, log_store, 128);

    cam_seq_runner_t runner;
    TF_REQUIRE(cam_seq_runner_init(NULL, cam_hal_mock_ops(), &mock, &pol, &log) ==
               CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_seq_runner_init(&runner, NULL, &mock, &pol, &log) == CAM_ERR_INVALID_ARG);
    cam_hal_ops_t bad_hal = { NULL };
    TF_REQUIRE(cam_seq_runner_init(&runner, &bad_hal, &mock, &pol, &log) ==
               CAM_ERR_INVALID_ARG);
    cam_retry_policy_t bad_pol = { true, CAM_RETRY_UNSET };
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &bad_pol, &log) ==
               CAM_ERR_INVALID_ARG);

    cam_step_t steps[CAM_STEP_COUNT];
    make_standard_steps(steps);
    cam_param_t params[1] = { make_param("resolution") };
    cam_profile_t prof = make_profile(steps, params, 1, 1u);
    TF_REQUIRE(cam_profile_validate(&prof) == CAM_OK);

    TF_REQUIRE(cam_seq_run(NULL, &prof, NULL) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_seq_run(&runner, NULL, NULL) == CAM_ERR_INVALID_ARG);

    /* Validation failures abort before touching the HAL. */
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);
    cam_profile_t badp = prof;
    badp.profile_id = "";
    TF_REQUIRE(cam_seq_run(&runner, &badp, NULL) == CAM_ERR_SCHEMA);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 0u);
    cam_step_t swapped[CAM_STEP_COUNT];
    memcpy(swapped, steps, sizeof(swapped));
    cam_step_t tmp = swapped[0];
    swapped[0] = swapped[1];
    swapped[1] = tmp;
    badp = prof;
    badp.steps = swapped;
    TF_REQUIRE(cam_seq_run(&runner, &badp, NULL) == CAM_ERR_ORDER);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 0u);

    /* Happy path: all steps run strictly in order, retry policy configured. */
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.steps_ok == 5u && runner.stats.steps_fail == 0u &&
               runner.stats.retries == 0u && runner.stats.hal_calls == 5u &&
               runner.stats.completed == true && runner.stats.current_index == 5u);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 5u && cam_hal_mock_history_count(&mock) == 5u);
    for (size_t i = 0; i < 5u; ++i) {
        const cam_hal_mock_record_t *r = cam_hal_mock_history_at(&mock, i);
        TF_REQUIRE(r != NULL && r->index == i && r->op == (cam_step_op_t)i &&
                   r->result == CAM_HAL_OK);
    }
    int found_done = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        const evt_log_line_t *ln = evt_log_at(&log, i);
        if (ln->event_id == (uint32_t)CAM_LOG_RUN_DONE)
            found_done++;
    }
    TF_REQUIRE(found_done == 1);

    /* Unconfigured retry policy: single attempt, cfg_missing logged. */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    evt_log_init(&log, log_store, 128);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, NULL, &log) == CAM_OK);
    TF_REQUIRE(runner.retry_configured == false);
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.cfg_missing == 1u && runner.stats.hal_calls == 5u &&
               cam_hal_mock_calls(&mock) == 5u);
    int found_cfg = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        if (evt_log_at(&log, i)->event_id == (uint32_t)CAM_LOG_CFG_MISSING)
            found_cfg++;
    }
    TF_REQUIRE(found_cfg == 1);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 0, false, CAM_HAL_FAIL, 0u) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 0, false, (cam_hal_result_t)CAM_HAL_RESULT_COUNT,
                                   1u) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_hal_mock_inject(NULL, 0, false, CAM_HAL_FAIL, 1u) == CAM_ERR_INVALID_ARG);
    for (int i = 0; i < 8; ++i)
        TF_REQUIRE(cam_hal_mock_inject(&mock, 0, true, CAM_HAL_OK, 1u) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 0, true, CAM_HAL_OK, 1u) == CAM_ERR_FULL);
    cam_hal_mock_clear_injections(&mock);
    cam_hal_mock_clear_injections(NULL);

    /* Retry recovers in place within budget (2 retries, fail 2x at step 2). */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    evt_log_init(&log, log_store, 128);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 2u, false, CAM_HAL_FAIL, 2u) == CAM_OK);
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.steps_ok == 5u && runner.stats.retries == 2u &&
               runner.stats.hal_calls == 7u && runner.stats.completed == true);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 7u);
    int found_retry = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        const evt_log_line_t *ln = evt_log_at(&log, i);
        if (ln->event_id == (uint32_t)CAM_LOG_STEP_RETRY) {
            found_retry++;
            TF_REQUIRE(ln->fault == FAULT_HAL && ln->arg0 == 2u &&
                       ln->arg1 == (uint32_t)found_retry);
        }
    }
    TF_REQUIRE(found_retry == 2);

    /* Budget exhausted: run aborts at the failing step, later steps not run. */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    evt_log_init(&log, log_store, 128);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 2u, false, CAM_HAL_FAIL, 3u) == CAM_OK);
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_ERR_HAL);
    TF_REQUIRE(runner.stats.steps_ok == 2u && runner.stats.steps_fail == 1u &&
               runner.stats.retries == 2u && runner.stats.hal_calls == 5u &&
               runner.stats.completed == false && runner.stats.current_index == 2u);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 5u);
    for (size_t i = 0; i < cam_hal_mock_history_count(&mock); ++i)
        TF_REQUIRE(cam_hal_mock_history_at(&mock, i)->index != 3u &&
                   cam_hal_mock_history_at(&mock, i)->index != 4u);
    const evt_log_line_t *last = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(last->event_id == (uint32_t)CAM_LOG_STEP_FAIL && last->fault == FAULT_HAL &&
               last->arg0 == 2u && last->arg1 == (uint32_t)CAM_HAL_FAIL);

    /* Injected timeout: retried and counted; unsupported is a failure. */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 4u, false, CAM_HAL_TIMEOUT, 1u) == CAM_OK);
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.timeouts == 1u && runner.stats.retries == 1u &&
               runner.stats.hal_calls == 6u);
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    cam_retry_policy_t pol0 = { true, 0u };
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol0, &log) == CAM_OK);
    TF_REQUIRE(cam_hal_mock_inject(&mock, 0u, false, CAM_HAL_UNSUPPORTED, 1u) == CAM_OK);
    TF_REQUIRE(cam_seq_run(&runner, &prof, NULL) == CAM_ERR_HAL);
    TF_REQUIRE(runner.stats.steps_fail == 1u && runner.stats.retries == 0u &&
               runner.stats.current_index == 0u);
    TF_REQUIRE(cam_hal_mock_calls(&mock) == 1u);

    /* Clock-measured timeout: known step timeout + injected deterministic clock.
     * Each clock read advances by 10 (test vector), so one step call measures
     * > 5 ns and is reported as a timeout even though the HAL returned OK. */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    evt_log_init(&log, log_store, 128);
    cam_step_t timed_steps[CAM_STEP_COUNT];
    memcpy(timed_steps, steps, sizeof(timed_steps));
    timed_steps[0].timeout = (cam_ns_value_t){ true, 5u, NULL }; /* test vector 5 ns */
    timed_steps[0].source = "K:test:1";
    cam_profile_t timed_prof = make_profile(timed_steps, NULL, 0u, 1u);
    TF_REQUIRE(cam_profile_validate(&timed_prof) == CAM_OK);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol0, &log) == CAM_OK);
    cam_test_clock_t tclk = { .value = 0u, .step = 10u };
    mono_clock_set_source(cam_clock_step_fn, &tclk);
    TF_REQUIRE(cam_seq_run(&runner, &timed_prof, NULL) == CAM_ERR_HAL);
    TF_REQUIRE(runner.stats.steps_fail == 1u && runner.stats.timeouts == 1u &&
               runner.stats.hal_calls == 1u && runner.stats.current_index == 0u);
    const evt_log_line_t *tmo = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(tmo->event_id == (uint32_t)CAM_LOG_STEP_TIMEOUT &&
               tmo->fault == FAULT_TIMEOUT && tmo->arg0 == 0u && tmo->arg1 == 1u);
    mono_clock_clear_source();
    /* Without a clock source the same profile is decided by the HAL result alone. */
    TF_REQUIRE(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    TF_REQUIRE(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);
    TF_REQUIRE(cam_seq_run(&runner, &timed_prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.hal_calls == 5u && runner.stats.timeouts == 0u);
    /* Executor reuse resets per-run stats. */
    TF_REQUIRE(cam_seq_run(&runner, &timed_prof, NULL) == CAM_OK);
    TF_REQUIRE(runner.stats.steps_ok == 5u && runner.stats.retries == 0u &&
               runner.stats.hal_calls == 5u);
}

/* ---------- UT-CAM-04: version check + fallback (loader path) ---------- */

static void test_ut_cam_04(void)
{
    cam_step_t steps[CAM_STEP_COUNT];
    make_standard_steps(steps);
    cam_param_t params[1] = { make_param("resolution") };
    cam_profile_t cand = make_profile(steps, params, 1u, 1u); /* test vector version 1 */
    cam_load_result_t load;

    TF_REQUIRE(cam_profile_load(&cand, 1u, NULL) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_profile_load(&cand, 1u, &load) == CAM_OK);
    TF_REQUIRE(load.fallback == false && load.cause == CAM_OK && load.profile == &cand);

    /* Version mismatch -> built-in fallback with PROFILE_VERSION cause. */
    TF_REQUIRE(cam_profile_load(&cand, 2u, &load) == CAM_ERR_PROFILE_VERSION);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_PROFILE_VERSION);
    TF_REQUIRE(load.profile == cam_profile_default());
    TF_REQUIRE(load.profile->version == CAM_PROFILE_VERSION_UNSET);

    /* Expected version UNSET -> NOT_CONFIGURED fallback. */
    TF_REQUIRE(cam_profile_load(&cand, CAM_PROFILE_VERSION_UNSET, &load) ==
               CAM_ERR_NOT_CONFIGURED);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_NOT_CONFIGURED &&
               load.profile == cam_profile_default());

    /* NULL candidate -> INVALID_ARG fallback. */
    TF_REQUIRE(cam_profile_load(NULL, 1u, &load) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_INVALID_ARG &&
               load.profile == cam_profile_default());

    /* Built-in default is a valid placeholder skeleton with no product values. */
    const cam_profile_t *dflt = cam_profile_default();
    TF_REQUIRE(dflt != NULL);
    TF_REQUIRE(cam_profile_validate(dflt) == CAM_OK);
    TF_REQUIRE(dflt->version == CAM_PROFILE_VERSION_UNSET);
    TF_REQUIRE(dflt->profile_id != NULL && dflt->profile_id[0] != '\0');
    TF_REQUIRE(strcmp(dflt->sensor, COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(dflt->driver_tag, COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(dflt->step_count == CAM_STEP_COUNT);
    for (size_t i = 0; i < dflt->step_count; ++i) {
        const cam_step_t *s = &dflt->steps[i];
        TF_REQUIRE(s->op == (cam_step_op_t)i);
        TF_REQUIRE(!s->delay.known && s->delay.ns == CAM_NS_VALUE_UNSET &&
                   s->delay.unknown_ref != NULL);
        TF_REQUIRE(!s->timeout.known && s->timeout.ns == CAM_NS_VALUE_UNSET &&
                   s->timeout.unknown_ref != NULL);
        TF_REQUIRE(!s->arg0.known && s->arg0.value == CAM_U32_VALUE_UNSET);
        TF_REQUIRE(!s->arg1.known && s->arg1.value == CAM_U32_VALUE_UNSET);
    }
    for (size_t i = 0; i < dflt->param_count; ++i) {
        TF_REQUIRE(strcmp(dflt->params[i].value, COMMON_UNKNOWN_TAG) == 0);
        TF_REQUIRE(dflt->params[i].source != NULL &&
                   strcmp(dflt->params[i].source, "UNK-CAM-09") == 0);
    }
}

/* ---------- UT-CAM-05: validation failures always fall back ---------- */

static void test_ut_cam_05(void)
{
    cam_step_t steps[CAM_STEP_COUNT];
    make_standard_steps(steps);
    cam_profile_t cand = make_profile(steps, NULL, 0u, 1u);
    cam_load_result_t load;

    /* Schema failure -> fallback with original cause. */
    cam_step_t bad_steps[CAM_STEP_COUNT];
    memcpy(bad_steps, steps, sizeof(bad_steps));
    bad_steps[0].target = "";
    cam_profile_t badp = cand;
    badp.steps = bad_steps;
    TF_REQUIRE(cam_profile_load(&badp, 1u, &load) == CAM_ERR_SCHEMA);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_SCHEMA &&
               load.profile == cam_profile_default());

    /* Source failure. */
    memcpy(bad_steps, steps, sizeof(bad_steps));
    bad_steps[0].source = "";
    TF_REQUIRE(cam_profile_load(&badp, 1u, &load) == CAM_ERR_SOURCE);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_SOURCE &&
               load.profile == cam_profile_default());

    /* Unknown op failure. */
    memcpy(bad_steps, steps, sizeof(bad_steps));
    bad_steps[0].op = (cam_step_op_t)CAM_STEP_COUNT;
    TF_REQUIRE(cam_profile_load(&badp, 1u, &load) == CAM_ERR_UNKNOWN_OP);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_UNKNOWN_OP &&
               load.profile == cam_profile_default());

    /* Order-model failure (schema valid, order invalid -> ORDER fallback). */
    memcpy(bad_steps, steps, sizeof(bad_steps));
    cam_step_t tmp = bad_steps[0];
    bad_steps[0] = bad_steps[1];
    bad_steps[1] = tmp;
    TF_REQUIRE(cam_profile_load(&badp, 1u, &load) == CAM_ERR_ORDER);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_ORDER &&
               load.profile == cam_profile_default());

    /* Validation runs before version comparison. */
    memcpy(bad_steps, steps, sizeof(bad_steps));
    bad_steps[0].target = "";
    TF_REQUIRE(cam_profile_load(&badp, 99u, &load) == CAM_ERR_SCHEMA);
    TF_REQUIRE(load.cause == CAM_ERR_SCHEMA && load.fallback == true);

    /* Version mismatch after a valid profile. */
    TF_REQUIRE(cam_profile_load(&cand, 7u, &load) == CAM_ERR_PROFILE_VERSION);
    TF_REQUIRE(load.fallback == true && load.cause == CAM_ERR_PROFILE_VERSION);

    /* Fallback profile itself is still schema-valid and placeholder-only. */
    TF_REQUIRE(cam_profile_validate(load.profile) == CAM_OK);
    TF_REQUIRE(load.profile->version == CAM_PROFILE_VERSION_UNSET);
}

/* ---------- UT-CAM-06: temperature event -> degrade hook placeholder ---------- */

typedef struct {
    cam_temp_level_t levels[8];
    size_t count;
} cam_hook_rec_t;

static void cam_degrade_hook(void *ctx, cam_temp_level_t level)
{
    cam_hook_rec_t *r = ctx;
    if (r->count < sizeof(r->levels) / sizeof(r->levels[0]))
        r->levels[r->count++] = level;
}

typedef struct {
    cam_temp_hook_t *hook;
} cam_bat_adapter_t;

static void cam_temp_subscriber(void *ctx, const bat_evt_t *evt)
{
    cam_bat_adapter_t *a = ctx;
    if (evt->kind == BAT_EVT_THERMAL_LEVEL)
        (void)cam_temp_hook_on_level(a->hook, (cam_temp_level_t)evt->code);
}

static void test_ut_cam_06(void)
{
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);
    cam_temp_hook_t hook;
    cam_hook_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(cam_temp_hook_init(NULL, &log) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_temp_hook_init(&hook, &log) == CAM_OK);
    TF_REQUIRE(hook.level == CAM_TEMP_LEVEL_UNKNOWN);
    cam_temp_hook_bind(&hook, cam_degrade_hook, &rec);
    cam_temp_hook_bind(NULL, cam_degrade_hook, &rec);

    TF_REQUIRE(cam_temp_hook_on_level(NULL, CAM_TEMP_LEVEL_NORMAL) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_UNKNOWN) ==
               CAM_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_COUNT) == CAM_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(hook.rejected_events == 2u && hook.temp_events == 0u && rec.count == 0u);
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(ln->event_id == (uint32_t)CAM_LOG_TEMP_REJECTED &&
               ln->fault == FAULT_UNKNOWN_EVENT && ln->arg0 == (uint32_t)CAM_TEMP_LEVEL_COUNT);

    /* NORMAL/WARN/CRITICAL are forwarded (NORMAL too, so derate can release). */
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_NORMAL) == CAM_OK);
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_WARN) == CAM_OK);
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_CRITICAL) == CAM_OK);
    TF_REQUIRE(cam_temp_hook_on_level(&hook, CAM_TEMP_LEVEL_NORMAL) == CAM_OK);
    TF_REQUIRE(rec.count == 4u && rec.levels[0] == CAM_TEMP_LEVEL_NORMAL &&
               rec.levels[1] == CAM_TEMP_LEVEL_WARN &&
               rec.levels[2] == CAM_TEMP_LEVEL_CRITICAL &&
               rec.levels[3] == CAM_TEMP_LEVEL_NORMAL);
    TF_REQUIRE(hook.level == CAM_TEMP_LEVEL_NORMAL && hook.temp_events == 4u &&
               hook.degrade_calls == 4u);
    ln = evt_log_at(&log, evt_log_count(&log) - 1u);
    TF_REQUIRE(ln->event_id == (uint32_t)CAM_LOG_TEMP_LEVEL && ln->fault == FAULT_NONE &&
               ln->module == EVT_MOD_CAM);
    TF_REQUIRE(strcmp(cam_temp_level_name(CAM_TEMP_LEVEL_WARN), "WARN") == 0);
    TF_REQUIRE(strcmp(cam_temp_level_name(CAM_TEMP_LEVEL_CRITICAL), "CRITICAL") == 0);
    TF_REQUIRE(strcmp(cam_temp_level_name(CAM_TEMP_LEVEL_NORMAL), "NORMAL") == 0);
    TF_REQUIRE(strcmp(cam_temp_level_name(CAM_TEMP_LEVEL_UNKNOWN), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(cam_temp_level_name(CAM_TEMP_LEVEL_COUNT), COMMON_UNKNOWN_TAG) == 0);

    /* Valid level without a hook bound still updates observability. */
    cam_temp_hook_t hook2;
    TF_REQUIRE(cam_temp_hook_init(&hook2, NULL) == CAM_OK);
    TF_REQUIRE(cam_temp_hook_on_level(&hook2, CAM_TEMP_LEVEL_WARN) == CAM_OK);
    TF_REQUIRE(hook2.level == CAM_TEMP_LEVEL_WARN && hook2.degrade_calls == 0u);

    /* BAT thermal publish -> subscriber adapter -> CAM degrade hook (SR-10). */
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    cam_temp_hook_t hook3;
    TF_REQUIRE(cam_temp_hook_init(&hook3, NULL) == CAM_OK);
    cam_hook_rec_t rec3;
    memset(&rec3, 0, sizeof(rec3));
    cam_temp_hook_bind(&hook3, cam_degrade_hook, &rec3);
    cam_bat_adapter_t adapter = { &hook3 };
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, cam_temp_subscriber, &adapter) == BAT_OK);
    bat_thermal_thresholds_t th = { .warn = 10, .critical = 20, .debounce_samples = 0 };
    bat_thermal_t therm;
    TF_REQUIRE(bat_thermal_init(&therm, &th, &pub, NULL) == BAT_OK);
    TF_REQUIRE(bat_thermal_update(&therm, true, 15) == BAT_OK); /* WARN published */
    TF_REQUIRE(rec3.count == 1u && rec3.levels[0] == CAM_TEMP_LEVEL_WARN);
    TF_REQUIRE(bat_thermal_update(&therm, true, 25) == BAT_OK); /* CRITICAL */
    TF_REQUIRE(rec3.count == 2u && rec3.levels[1] == CAM_TEMP_LEVEL_CRITICAL);
    TF_REQUIRE(bat_thermal_update(&therm, true, 5) == BAT_OK); /* NORMAL */
    TF_REQUIRE(rec3.count == 3u && rec3.levels[2] == CAM_TEMP_LEVEL_NORMAL);
}

/* ---------- UT-CAM-07: traceability export ---------- */

static void test_ut_cam_07(void)
{
    cam_step_t steps[CAM_STEP_COUNT];
    make_standard_steps(steps);
    cam_param_t params[2] = { make_param("resolution"), make_param("frame_rate") };
    cam_profile_t cand = make_profile(steps, params, 2u, 1u);
    cam_load_result_t load;
    cam_trace_record_t tr;

    TF_REQUIRE(cam_trace_export(NULL, &tr) == CAM_ERR_INVALID_ARG);
    TF_REQUIRE(cam_trace_export(&load, NULL) == CAM_ERR_INVALID_ARG);
    load = (cam_load_result_t){ .profile = NULL, .fallback = false, .cause = CAM_OK };
    TF_REQUIRE(cam_trace_export(&load, &tr) == CAM_ERR_NOT_CONFIGURED);

    TF_REQUIRE(cam_profile_load(&cand, 1u, &load) == CAM_OK);
    TF_REQUIRE(cam_trace_export(&load, &tr) == CAM_OK);
    TF_REQUIRE(tr.profile_id == cand.profile_id);
    TF_REQUIRE(tr.version_known == true && tr.version == 1u);
    TF_REQUIRE(tr.sensor == cand.sensor && tr.sensor_source == cand.sensor_source);
    TF_REQUIRE(tr.driver_tag == cand.driver_tag && tr.driver_source == cand.driver_source);
    TF_REQUIRE(tr.profile_source == cand.profile_source);
    TF_REQUIRE(tr.steps == cand.steps && tr.step_count == cand.step_count);
    TF_REQUIRE(tr.params == cand.params && tr.param_count == cand.param_count);
    TF_REQUIRE(tr.fallback == false && tr.cause == CAM_OK);
    TF_REQUIRE(tr.step_count == CAM_STEP_COUNT && tr.param_count == 2u);

    /* Fallback export preserves cause and marks version unknown. */
    TF_REQUIRE(cam_profile_load(&cand, 2u, &load) == CAM_ERR_PROFILE_VERSION);
    TF_REQUIRE(cam_trace_export(&load, &tr) == CAM_OK);
    TF_REQUIRE(tr.fallback == true && tr.cause == CAM_ERR_PROFILE_VERSION);
    TF_REQUIRE(tr.version_known == false && tr.version == CAM_PROFILE_VERSION_UNSET);
    TF_REQUIRE(tr.profile_id == cam_profile_default()->profile_id);
    TF_REQUIRE(tr.steps == cam_profile_default()->steps);
    TF_REQUIRE(tr.step_count == cam_profile_default()->step_count);

    /* Profile with no params exports NULL params and count 0. */
    cam_profile_t noparam = make_profile(steps, NULL, 0u, 1u);
    TF_REQUIRE(cam_profile_load(&noparam, 1u, &load) == CAM_OK);
    TF_REQUIRE(cam_trace_export(&load, &tr) == CAM_OK);
    TF_REQUIRE(tr.params == NULL && tr.param_count == 0u && tr.fallback == false);

    /* Schema failure export preserves the original cause. */
    cam_step_t bad_steps[CAM_STEP_COUNT];
    memcpy(bad_steps, steps, sizeof(bad_steps));
    bad_steps[0].payload = "";
    cam_profile_t badp = cand;
    badp.steps = bad_steps;
    TF_REQUIRE(cam_profile_load(&badp, 1u, &load) == CAM_ERR_SCHEMA);
    TF_REQUIRE(cam_trace_export(&load, &tr) == CAM_OK);
    TF_REQUIRE(tr.fallback == true && tr.cause == CAM_ERR_SCHEMA &&
               tr.version_known == false);
}

const ut_case_t camera_cases[] = {
    UT_CASE("UT-CAM-01", test_ut_cam_01),
    UT_CASE("UT-CAM-02", test_ut_cam_02),
    UT_CASE("UT-CAM-03", test_ut_cam_03),
    UT_CASE("UT-CAM-04", test_ut_cam_04),
    UT_CASE("UT-CAM-05", test_ut_cam_05),
    UT_CASE("UT-CAM-06", test_ut_cam_06),
    UT_CASE("UT-CAM-07", test_ut_cam_07),
};

const size_t camera_cases_count = sizeof(camera_cases) / sizeof(camera_cases[0]);
