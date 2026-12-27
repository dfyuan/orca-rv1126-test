#include "test_harness.h"

#include <string.h>

#include "common/evt_log.h"
#include "common/fault_inject.h"
#include "wifi/wif_cred.h"
#include "wifi/wif_link.h"
#include "wifi/wif_ops.h"
#include "wifi/wif_prov.h"
#include "wifi/wif_types.h"

/* WIF unit tests (UT-WIF-01..05, trace.md §5).
 * Backoff values, credential bytes and policy rules below are injected test
 * vectors (UNK-WIF-06/07 stay open; no credential literal is a product value). */

typedef struct {
    wif_cred_mock_t cred_mock;
    uint8_t cred_storage[32];
    wif_ops_mock_t ops_mock;
    wif_cred_store_t store;
    uint8_t load_bytes[32];
    wif_cred_blob_t load_buf;
    wif_sm_t sm;
    wif_backoff_cfg_t cfg;
    evt_log_line_t log_storage[64];
    evt_log_t log;
} wif_fixture_t;

static const wif_backoff_cfg_t k_test_backoff = {
    .initial_ns = 100u,       /* test vector */
    .multiplier_num = 2u,
    .multiplier_den = 1u,
    .cap_ns = 1000u,
    .jitter_span_ns = 0u,
    .max_attempts = 3u,
};

static void fixture_init(wif_fixture_t *f, const wif_backoff_cfg_t *cfg, int with_log)
{
    memset(f, 0, sizeof(*f));
    if (cfg != NULL)
        f->cfg = *cfg;
    TF_CHECK(wif_cred_mock_init(&f->cred_mock, f->cred_storage, sizeof(f->cred_storage), NULL,
                                0) == COMMON_OK);
    TF_CHECK(wif_ops_mock_init(&f->ops_mock, WIF_LINK_STATUS_UP) == COMMON_OK);
    wif_cred_store_init(&f->store, wif_cred_mock_ops(&f->cred_mock), &f->cred_mock);
    f->load_buf.bytes = f->load_bytes;
    f->load_buf.len = 0;
    f->load_buf.cap = sizeof(f->load_bytes);
    evt_log_init(&f->log, f->log_storage,
                 sizeof(f->log_storage) / sizeof(f->log_storage[0]));
    TF_CHECK(wif_sm_init(&f->sm, wif_ops_mock_ops(&f->ops_mock), &f->ops_mock, &f->store,
                         &f->load_buf, cfg, NULL, NULL, with_log ? &f->log : NULL) ==
             COMMON_OK);
}

static void fixture_save_cred(wif_fixture_t *f, const uint8_t *bytes, size_t len)
{
    wif_cred_blob_t in;
    in.bytes = (uint8_t *)bytes;
    in.len = len;
    in.cap = len;
    TF_CHECK(wif_cred_store_save(&f->store, &in) == COMMON_OK);
}

/* ---------- UT-WIF-01: backoff table, attempts cap -> FAILED ---------- */

typedef struct {
    uint64_t span_seen;
    uint64_t value;
} jitter_ctx_t;

static uint64_t test_jitter(void *ctx, uint64_t span_ns)
{
    jitter_ctx_t *j = ctx;
    j->span_seen = span_ns;
    return j->value;
}

static void test_ut_wif_01(void)
{
    /* Backoff shape validation (P-WIF-02; values are caller config). */
    TF_REQUIRE(wif_backoff_cfg_valid(NULL) == COMMON_ERR_INVALID_ARG);
    wif_backoff_cfg_t c = k_test_backoff;
    TF_REQUIRE(wif_backoff_cfg_valid(&c) == COMMON_OK);
    wif_backoff_cfg_t bad = c;
    bad.initial_ns = 0;
    TF_REQUIRE(wif_backoff_cfg_valid(&bad) == COMMON_ERR_INVALID_ARG);
    bad = c;
    bad.cap_ns = bad.initial_ns - 1u;
    TF_REQUIRE(wif_backoff_cfg_valid(&bad) == COMMON_ERR_INVALID_ARG);
    bad = c;
    bad.multiplier_den = 0;
    TF_REQUIRE(wif_backoff_cfg_valid(&bad) == COMMON_ERR_INVALID_ARG);
    bad = c;
    bad.multiplier_num = 0;
    TF_REQUIRE(wif_backoff_cfg_valid(&bad) == COMMON_ERR_INVALID_ARG);
    bad = c;
    bad.max_attempts = 0;
    TF_REQUIRE(wif_backoff_cfg_valid(&bad) == COMMON_ERR_INVALID_ARG);

    /* Delay computation: exponential growth clamped at cap; configured jitter. */
    uint64_t delay = 0;
    TF_REQUIRE(wif_backoff_delay_ns(&c, 1u, NULL, NULL, &delay) == COMMON_OK && delay == 100u);
    TF_REQUIRE(wif_backoff_delay_ns(&c, 2u, NULL, NULL, &delay) == COMMON_OK && delay == 200u);
    TF_REQUIRE(wif_backoff_delay_ns(&c, 3u, NULL, NULL, &delay) == COMMON_OK && delay == 400u);
    TF_REQUIRE(wif_backoff_delay_ns(&c, 5u, NULL, NULL, &delay) == COMMON_OK && delay == 1000u);
    TF_REQUIRE(wif_backoff_delay_ns(&c, 0u, NULL, NULL, &delay) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_backoff_delay_ns(NULL, 1u, NULL, NULL, &delay) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_backoff_delay_ns(&c, 1u, NULL, NULL, NULL) == COMMON_ERR_INVALID_ARG);

    wif_backoff_cfg_t jc = k_test_backoff;
    jc.jitter_span_ns = 50u; /* test vector */
    TF_REQUIRE(wif_backoff_delay_ns(&jc, 1u, NULL, NULL, &delay) ==
               COMMON_ERR_NOT_CONFIGURED);
    jitter_ctx_t jctx = { .span_seen = 0, .value = 30u };
    TF_REQUIRE(wif_backoff_delay_ns(&jc, 1u, test_jitter, &jctx, &delay) == COMMON_OK);
    TF_REQUIRE(jctx.span_seen == 50u && delay == 130u);
    jctx.value = 999u; /* jitter above span is clamped to span */
    TF_REQUIRE(wif_backoff_delay_ns(&jc, 1u, test_jitter, &jctx, &delay) == COMMON_OK);
    TF_REQUIRE(delay == 150u);
    jctx.value = 50u;
    TF_REQUIRE(wif_backoff_delay_ns(&jc, 5u, test_jitter, &jctx, &delay) == COMMON_OK);
    TF_REQUIRE(delay == 1000u); /* total clamped to cap */
    /* Saturation safety with a huge base. */
    wif_backoff_cfg_t huge = c;
    huge.initial_ns = UINT64_MAX - 5u;
    huge.cap_ns = UINT64_MAX;
    huge.multiplier_num = 10u;
    huge.multiplier_den = 1u;
    TF_REQUIRE(wif_backoff_delay_ns(&huge, 3u, NULL, NULL, &delay) == COMMON_OK);
    TF_REQUIRE(delay == UINT64_MAX);

    /* State machine with stored credential (test vector bytes). */
    wif_fixture_t f;
    fixture_init(&f, &k_test_backoff, 1);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(wif_sm_init(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL) ==
               COMMON_ERR_INVALID_ARG);

    /* No stored credential: normal unprovisioned boot, stays UNPROVISIONED. */
    TF_REQUIRE(wif_sm_start(&f.sm, 500u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(f.ops_mock.connect_calls == 0);
    TF_REQUIRE(f.sm.stats.cred_ops == 1);

    /* Store a test credential and start: UNPROVISIONED -> CONNECTING. */
    static const uint8_t cred[6] = { 0x41, 0x42, 0x43, 0x44, 0x45, 0x46 };
    fixture_save_cred(&f, cred, sizeof(cred));
    TF_REQUIRE(wif_sm_start(&f.sm, 1000u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING);
    TF_REQUIRE(f.ops_mock.connect_calls == 1 && f.ops_mock.last_cred_len == sizeof(cred));
    TF_REQUIRE(f.load_buf.len == sizeof(cred));
    TF_REQUIRE(memcmp(f.load_buf.bytes, cred, sizeof(cred)) == 0);
    TF_REQUIRE(f.sm.stats.conn_attempt == 1 && f.sm.attempts == 1);

    /* Failure 1 -> RECONNECTING with backoff delay from test vector. */
    TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 1000u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_RECONNECTING);
    TF_REQUIRE(f.sm.next_attempt_ns == 1100u);
    TF_REQUIRE(f.sm.stats.connect_fail == 1 && f.sm.stats.reconnect == 1 &&
               f.sm.stats.backoff_wait == 1);

    /* Tick before the deadline is a no-op; at the deadline issues attempt 2. */
    TF_REQUIRE(wif_sm_tick(&f.sm, 1099u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_RECONNECTING && f.ops_mock.connect_calls == 1);
    TF_REQUIRE(wif_sm_tick(&f.sm, 1100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING && f.ops_mock.connect_calls == 2);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 1100u) == COMMON_OK);
    TF_REQUIRE(f.sm.next_attempt_ns == 1300u); /* +200 */
    TF_REQUIRE(f.sm.stats.reconnect == 2 && f.sm.stats.backoff_wait == 2);

    /* Attempt 3 fails -> attempts cap reached -> FAILED (no more retries). */
    TF_REQUIRE(wif_sm_tick(&f.sm, 1300u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING && f.ops_mock.connect_calls == 3);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 1300u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_FAILED);
    TF_REQUIRE(f.sm.stats.conn_attempt == 3 && f.sm.stats.connect_fail == 3 &&
               f.sm.stats.connect_ok == 0 && f.sm.stats.reconnect == 2);
    TF_REQUIRE(wif_sm_tick(&f.sm, 10000u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_FAILED && f.ops_mock.connect_calls == 3);

    /* Manual retry from FAILED recovers without factory reset. */
    TF_REQUIRE(wif_sm_manual_retry(&f.sm, 2000u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING && f.ops_mock.connect_calls == 4);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, true, 2000u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTED);
    TF_REQUIRE(f.sm.stats.connect_ok == 1 && f.sm.attempts == 0 && f.sm.failures == 0);

    /* Link loss while CONNECTED: disconnect + failure path. */
    TF_REQUIRE(wif_sm_link_lost(&f.sm, 3000u) == COMMON_OK);
    TF_REQUIRE(f.ops_mock.disconnect_calls == 1);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_RECONNECTING);
    TF_REQUIRE(f.sm.next_attempt_ns == 3100u);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, true, 3100u) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_sm_tick(&f.sm, 3100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING);

    /* Ops NACK (backend failure -> COMMON_ERR_IO, FAULT_HAL log) goes to failure path. */
    fixture_init(&f, &k_test_backoff, 1);
    fixture_save_cred(&f, cred, sizeof(cred));
    fault_inject_arm(&f.ops_mock.connect_point, FAULT_HAL, 1);
    TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_RECONNECTING);
    TF_REQUIRE(f.sm.stats.connect_fail == 1 && f.sm.stats.reconnect == 1);
    TF_REQUIRE(evt_log_count(&f.log) > 0);

    /* Unconfigured backoff (cfg NULL): failure lands in FAILED, not a guessed wait. */
    fixture_init(&f, NULL, 1);
    fixture_save_cred(&f, cred, sizeof(cred));
    TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 100u) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_FAILED);
    TF_REQUIRE(f.sm.stats.connect_fail == 1);

    /* State names. */
    TF_REQUIRE(strcmp(wif_state_name(WIF_STATE_UNPROVISIONED), "UNPROVISIONED") == 0);
    TF_REQUIRE(strcmp(wif_state_name(WIF_STATE_FAILED), "FAILED") == 0);
    TF_REQUIRE(strcmp(wif_state_name(WIF_STATE_COUNT), "UNKNOWN") == 0);
    TF_REQUIRE(wif_sm_stats(NULL) == NULL && wif_sm_state(NULL) == WIF_STATE_COUNT);
}

/* ---------- UT-WIF-02: opaque blob / erase / canary ---------- */

static void test_ut_wif_02(void)
{
    wif_cred_store_t empty_store;
    wif_cred_store_init(&empty_store, NULL, NULL);
    TF_REQUIRE(wif_cred_ops_valid(NULL) == COMMON_ERR_INVALID_ARG);
    wif_cred_ops_t partial = { NULL, NULL, NULL };
    TF_REQUIRE(wif_cred_ops_valid(&partial) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_cred_ops_valid(wif_cred_mock_ops(NULL)) == COMMON_ERR_INVALID_ARG);

    uint8_t storage[32];
    memset(storage, 0, sizeof(storage));
    static const uint8_t canary[] = { 'C', 'A', 'N', 'A', 'R', 'Y' }; /* test marker */
    wif_cred_mock_t mock;
    TF_REQUIRE(wif_cred_mock_init(NULL, storage, sizeof(storage), canary, sizeof(canary)) ==
               COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_cred_mock_init(&mock, NULL, sizeof(storage), canary, sizeof(canary)) ==
               COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_cred_mock_init(&mock, storage, 0, canary, sizeof(canary)) ==
               COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_cred_mock_init(&mock, storage, sizeof(storage), canary, sizeof(canary)) ==
               COMMON_OK);
    TF_REQUIRE(!wif_cred_mock_present(&mock));

    wif_cred_store_t store;
    wif_cred_store_init(&store, wif_cred_mock_ops(&mock), &mock);
    uint8_t buf[32];
    wif_cred_blob_t out = { buf, 0, sizeof(buf) };

    /* Blob shape check. */
    TF_REQUIRE(wif_cred_blob_check(NULL) == COMMON_ERR_INVALID_ARG);
    wif_cred_blob_t b = { NULL, 1, 4 };
    TF_REQUIRE(wif_cred_blob_check(&b) == COMMON_ERR_INVALID_ARG);
    b = (wif_cred_blob_t){ buf, 0, 4 };
    TF_REQUIRE(wif_cred_blob_check(&b) == COMMON_ERR_INVALID_ARG);
    b = (wif_cred_blob_t){ buf, 5, 4 };
    TF_REQUIRE(wif_cred_blob_check(&b) == COMMON_ERR_INVALID_ARG);
    b = (wif_cred_blob_t){ NULL, 0, 0 };
    TF_REQUIRE(wif_cred_blob_check(&b) == COMMON_ERR_INVALID_ARG);

    /* Empty store load -> NOT_FOUND; store wrappers count operations. */
    TF_REQUIRE(wif_cred_store_load(&store, &out) == COMMON_ERR_NOT_FOUND);
    TF_REQUIRE(wif_cred_store_load(NULL, &out) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_cred_store_load(&empty_store, &out) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_cred_store_save(&empty_store, &b) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_cred_store_erase(&empty_store) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(store.load_ops == 1 && mock.loads == 1);

    /* Save/load opaque blob, then erase zeroes bytes and counts. */
    uint8_t secret[16];
    memset(secret, 0x5A, sizeof(secret));
    memcpy(secret + 4, canary, sizeof(canary));
    b = (wif_cred_blob_t){ secret, sizeof(secret), sizeof(secret) };
    TF_REQUIRE(wif_cred_store_save(&store, &b) == COMMON_OK);
    TF_REQUIRE(wif_cred_mock_present(&mock));
    TF_REQUIRE(store.save_ops == 1 && mock.saves == 1);
    TF_REQUIRE(wif_cred_store_load(&store, &out) == COMMON_OK);
    TF_REQUIRE(out.len == sizeof(secret) && memcmp(out.bytes, secret, sizeof(secret)) == 0);
    TF_REQUIRE(store.load_ops == 2 && mock.loads == 2);
    /* The canary test marker is detectable in the stored blob on purpose. */
    TF_REQUIRE(wif_cred_canary_scan(storage, sizeof(storage), canary, sizeof(canary)) == 1);
    TF_REQUIRE(wif_cred_mock_scan(&mock, storage, sizeof(storage)) == 1);
    TF_REQUIRE(wif_cred_mock_scan(&mock, secret, sizeof(secret)) == 1);

    /* Invalid save does not reach the backend. */
    b = (wif_cred_blob_t){ secret, 0, sizeof(secret) };
    TF_REQUIRE(wif_cred_store_save(&store, &b) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(mock.saves == 1);
    TF_REQUIRE(wif_cred_store_save(NULL, &b) == COMMON_ERR_NOT_CONFIGURED);

    TF_REQUIRE(wif_cred_store_erase(&store) == COMMON_OK);
    TF_REQUIRE(store.erase_ops == 1 && mock.erases == 1);
    TF_REQUIRE(!wif_cred_mock_present(&mock));
    TF_REQUIRE(wif_cred_canary_scan(storage, sizeof(storage), canary, sizeof(canary)) == 0);
    TF_REQUIRE(wif_cred_store_load(&store, &out) == COMMON_ERR_NOT_FOUND);

    /* Blob wipe zeroes storage (volatile stores) and resets len, keeps cap. */
    memcpy(buf, secret, sizeof(secret));
    out.len = sizeof(secret);
    wif_cred_blob_wipe(&out);
    TF_REQUIRE(out.len == 0 && out.cap == sizeof(buf));
    for (size_t i = 0; i < sizeof(buf); ++i)
        TF_REQUIRE(buf[i] == 0u);
    wif_cred_blob_wipe(NULL);
    out.len = 4;
    wif_cred_blob_wipe(&out);
    TF_REQUIRE(out.len == 0);

    /* Fault injection on the mock store maps to COMMON_ERR_IO (+ FAULT_HAL). */
    fault_inject_arm(&mock.save_point, FAULT_HAL, 1);
    b = (wif_cred_blob_t){ secret, sizeof(secret), sizeof(secret) };
    TF_REQUIRE(wif_cred_store_save(&store, &b) == COMMON_ERR_IO);
    TF_REQUIRE(!wif_cred_mock_present(&mock));
    fault_inject_arm(&mock.load_point, FAULT_NOT_CONFIGURED, 1);
    TF_REQUIRE(wif_cred_store_load(&store, &out) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(wif_cred_store_save(&store, &b) == COMMON_OK);
    fault_inject_arm(&mock.erase_point, FAULT_HAL, 1);
    TF_REQUIRE(wif_cred_store_erase(&store) == COMMON_ERR_IO);
    TF_REQUIRE(wif_cred_mock_present(&mock)); /* failed erase kept the blob */
    TF_REQUIRE(wif_cred_store_erase(&store) == COMMON_OK);
    TF_REQUIRE(!wif_cred_mock_present(&mock));

    /* Canary scan edges. */
    TF_REQUIRE(wif_cred_canary_scan(NULL, 10, canary, sizeof(canary)) == 0);
    TF_REQUIRE(wif_cred_canary_scan(storage, sizeof(storage), NULL, sizeof(canary)) == 0);
    TF_REQUIRE(wif_cred_canary_scan(storage, sizeof(storage), canary, 0) == 0);
    TF_REQUIRE(wif_cred_canary_scan(canary, sizeof(canary) - 1u, canary, sizeof(canary)) == 0);
    uint8_t twice[16];
    memcpy(twice, canary, sizeof(canary));
    memcpy(twice + 6, canary, sizeof(canary));
    TF_REQUIRE(wif_cred_canary_scan(twice, 12, canary, sizeof(canary)) == 2);
    TF_REQUIRE(wif_cred_mock_scan(NULL, twice, sizeof(twice)) == 0);

    /* Credential bytes never appear in rendered SM/prov event-log lines. */
    wif_fixture_t f;
    fixture_init(&f, &k_test_backoff, 1);
    static const uint8_t marker_cred[] = { 'S', 'E', 'C', 'R', 'E', 'T', 'M', 'A', 'R', 'K',
                                           '9', '9' }; /* test marker */
    fixture_save_cred(&f, marker_cred, sizeof(marker_cred));
    TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_tick(&f.sm, 200u) == COMMON_OK);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, true, 200u) == COMMON_OK);
    TF_REQUIRE(wif_sm_link_lost(&f.sm, 300u) == COMMON_OK);
    TF_REQUIRE(wif_sm_factory_reset(&f.sm) == COMMON_OK);
    TF_REQUIRE(evt_log_count(&f.log) > 0);
    char line[256];
    for (size_t i = 0; i < evt_log_count(&f.log); ++i) {
        TF_REQUIRE(evt_log_format(evt_log_at(&f.log, i), line, sizeof(line)) > 0);
        TF_REQUIRE(wif_cred_canary_scan(line, strlen(line), marker_cred,
                                         sizeof(marker_cred)) == 0);
    }
    /* After erase the storage holds no marker either. */
    TF_REQUIRE(wif_cred_canary_scan(f.cred_storage, sizeof(f.cred_storage), marker_cred,
                                    sizeof(marker_cred)) == 0);
}

/* ---------- UT-WIF-03: provisioning session gate / malformed input ---------- */

static bool test_charset_ok(const uint8_t *bytes, size_t len, void *ctx)
{
    (void)ctx;
    if (len == 0)
        return false;
    for (size_t i = 0; i < len; ++i) {
        if (bytes[i] < 0x20u || bytes[i] > 0x7Eu)
            return false;
    }
    return true;
}

static const wif_prov_deny_entry_t k_test_deny[] = {
    { (const uint8_t *)"password", 8u }, /* test-vector denylist entry, not a credential */
};
static const wif_prov_policy_t k_test_prov_policy = {
    .session_timeout_ns = 500u, /* test vector window */
    .min_blob_len = 4u,
    .max_blob_len = 16u,
    .charset_ok = test_charset_ok,
    .charset_ctx = NULL,
    .deny = k_test_deny,
    .deny_count = 1u,
};

static void test_ut_wif_03(void)
{
    /* Policy validation: every rule is caller-supplied, never defaulted. */
    TF_REQUIRE(wif_prov_policy_valid(NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_prov_policy_valid(&k_test_prov_policy) == COMMON_OK);
    wif_prov_policy_t p = k_test_prov_policy;
    p.session_timeout_ns = 0;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_NOT_CONFIGURED);
    p = k_test_prov_policy;
    p.min_blob_len = 0;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_INVALID_ARG);
    p = k_test_prov_policy;
    p.max_blob_len = p.min_blob_len - 1u;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_INVALID_ARG);
    p = k_test_prov_policy;
    p.charset_ok = NULL;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_NOT_CONFIGURED);
    p = k_test_prov_policy;
    p.deny_count = 1u;
    p.deny = NULL;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_INVALID_ARG);
    wif_prov_deny_entry_t bad_deny = { NULL, 1u };
    p.deny = &bad_deny;
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_INVALID_ARG);
    bad_deny = (wif_prov_deny_entry_t){ (const uint8_t *)"x", 0u };
    TF_REQUIRE(wif_prov_policy_valid(&p) == COMMON_ERR_INVALID_ARG);

    wif_fixture_t f;
    fixture_init(&f, &k_test_backoff, 1);
    wif_prov_t prov;
    TF_REQUIRE(wif_prov_init(NULL, &f.sm, &k_test_prov_policy) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_prov_init(&prov, NULL, &k_test_prov_policy) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_prov_init(&prov, &f.sm, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_prov_init(&prov, &f.sm, &k_test_prov_policy) == COMMON_OK);
    TF_REQUIRE(!wif_prov_session_active(&prov));

    /* Open session: UNPROVISIONED -> PROVISIONING, deadline armed. */
    TF_REQUIRE(wif_prov_session_open(NULL, 1000u) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_prov_session_open(&prov, 1000u) == COMMON_OK);
    TF_REQUIRE(wif_prov_session_active(&prov));
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_PROVISIONING);
    TF_REQUIRE(prov.deadline_ns == 1500u);
    TF_REQUIRE(prov.sessions_opened == 1);
    TF_REQUIRE(wif_prov_session_open(&prov, 1000u) == COMMON_ERR_INVALID_ARG);

    /* Malformed inputs are rejected and never stored. */
    uint8_t in_bytes[20];
    memset(in_bytes, 'a', sizeof(in_bytes));
    wif_cred_blob_t in = { in_bytes, 0, sizeof(in_bytes) };

    TF_REQUIRE(wif_prov_session_submit(&prov, NULL, 1000u) == COMMON_ERR_INVALID_ARG);
    in.len = 0;
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1000u) == COMMON_ERR_INVALID_ARG);
    in.len = 3; /* below min_blob_len */
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1000u) == COMMON_ERR_INVALID_ARG);
    in.len = 17; /* above max_blob_len */
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1000u) == COMMON_ERR_INVALID_ARG);
    in.len = 6;
    in_bytes[2] = 0x01; /* control byte fails charset */
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1000u) == COMMON_ERR_INVALID_ARG);
    static const uint8_t pwd[8] = { 'p', 'a', 's', 's', 'w', 'o', 'r', 'd' };
    in.bytes = (uint8_t *)pwd;
    in.len = sizeof(pwd);
    in.cap = sizeof(pwd);
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1000u) == COMMON_ERR_INVALID_ARG);

    TF_REQUIRE(prov.rejects == 5u);
    TF_REQUIRE(f.sm.stats.input_reject == 5u);
    TF_REQUIRE(f.cred_mock.saves == 0u);
    TF_REQUIRE(!wif_cred_mock_present(&f.cred_mock));
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_PROVISIONING);
    TF_REQUIRE(wif_prov_session_active(&prov));

    /* Reject reason codes are logged in order (INPUT_REJECT arg0). */
    uint32_t reasons[8];
    size_t nreasons = 0;
    for (size_t i = 0; i < evt_log_count(&f.log); ++i) {
        const evt_log_line_t *ln = evt_log_at(&f.log, i);
        if (ln->event_id == (uint32_t)WIF_EVT_ID_INPUT_REJECT && nreasons < 8)
            reasons[nreasons++] = ln->arg0;
    }
    TF_REQUIRE(nreasons >= 5u);
    const wif_prov_reject_t want[] = {
        WIF_PROV_REJECT_LEN_BOUNDS, WIF_PROV_REJECT_LEN_BOUNDS,
        WIF_PROV_REJECT_LEN_BOUNDS, WIF_PROV_REJECT_CHARSET,
        WIF_PROV_REJECT_DEFAULT_CRED,
    };
    size_t base = nreasons - 5u;
    for (size_t i = 0; i < 5u; ++i)
        TF_REQUIRE(reasons[base + i] == (uint32_t)want[i]);

    /* Submit at/after the deadline closes the session and rejects. */
    in.bytes = in_bytes;
    in.len = 6;
    in.cap = sizeof(in_bytes);
    in_bytes[2] = 'c';
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 1500u) == COMMON_ERR_NOT_FOUND);
    TF_REQUIRE(!wif_prov_session_active(&prov));
    TF_REQUIRE(prov.sessions_timed_out == 1u);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(prov.rejects == 6u);
    TF_REQUIRE(f.cred_mock.saves == 0u);

    /* Poll closes an expired session; before the deadline it is a no-op. */
    TF_REQUIRE(wif_prov_session_open(&prov, 2000u) == COMMON_OK);
    TF_REQUIRE(wif_prov_session_poll(&prov, 2499u) == COMMON_OK);
    TF_REQUIRE(wif_prov_session_active(&prov));
    TF_REQUIRE(wif_prov_session_poll(&prov, 2500u) == COMMON_OK);
    TF_REQUIRE(!wif_prov_session_active(&prov));
    TF_REQUIRE(prov.sessions_timed_out == 2u);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(wif_prov_session_poll(NULL, 0u) == COMMON_ERR_INVALID_ARG);

    /* Cancel closes the session without storing anything. */
    TF_REQUIRE(wif_prov_session_open(&prov, 3000u) == COMMON_OK);
    wif_prov_session_cancel(&prov);
    TF_REQUIRE(!wif_prov_session_active(&prov));
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    wif_prov_session_cancel(&prov); /* idempotent */
    wif_prov_session_cancel(NULL);

    /* Inactive submit is rejected without touching storage. */
    TF_REQUIRE(wif_prov_session_submit(&prov, &in, 3100u) == COMMON_ERR_NOT_FOUND);
    TF_REQUIRE(prov.rejects == 7u);
    TF_REQUIRE(f.cred_mock.saves == 0u);

    /* Valid submit stores the blob and hands over to CONNECTING. */
    TF_REQUIRE(wif_prov_session_open(&prov, 4000u) == COMMON_OK);
    static const uint8_t good_cred[6] = { 'a', 'b', 'c', 'd', 'e', 'f' }; /* test vector */
    wif_cred_blob_t good_in = { (uint8_t *)good_cred, sizeof(good_cred), sizeof(good_cred) };
    TF_REQUIRE(wif_prov_session_submit(&prov, &good_in, 4100u) == COMMON_OK);
    TF_REQUIRE(!wif_prov_session_active(&prov));
    TF_REQUIRE(prov.sessions_completed == 1u);
    TF_REQUIRE(f.cred_mock.saves == 1u && wif_cred_mock_present(&f.cred_mock));
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_CONNECTING);
    TF_REQUIRE(f.ops_mock.connect_calls == 1u);
    TF_REQUIRE(f.cred_mock.len == sizeof(good_cred));
    TF_REQUIRE(memcmp(f.cred_mock.storage, good_cred, sizeof(good_cred)) == 0);
    TF_REQUIRE(wif_prov_session_submit(&prov, &good_in, 4200u) == COMMON_ERR_NOT_FOUND);
}

/* ---------- UT-WIF-04: factory reset from any state (P-WIF-05 sequence) ---------- */

static uint64_t find_last_event(const evt_log_t *log, uint32_t event_id, uint32_t arg0)
{
    for (size_t i = evt_log_count(log); i > 0; --i) {
        const evt_log_line_t *ln = evt_log_at(log, i - 1u);
        if (ln->event_id == event_id && ln->arg0 == arg0)
            return (uint64_t)(i - 1u);
    }
    return UINT64_MAX;
}

/* WIF_EVT_ID_STATE encodes arg0 = from, arg1 = to. */
static uint64_t find_last_state_to(const evt_log_t *log, uint32_t to_state)
{
    for (size_t i = evt_log_count(log); i > 0; --i) {
        const evt_log_line_t *ln = evt_log_at(log, i - 1u);
        if (ln->event_id == WIF_EVT_ID_STATE && ln->arg1 == to_state)
            return (uint64_t)(i - 1u);
    }
    return UINT64_MAX;
}

static uint64_t find_last_event_any(const evt_log_t *log, uint32_t event_id)
{
    for (size_t i = evt_log_count(log); i > 0; --i) {
        const evt_log_line_t *ln = evt_log_at(log, i - 1u);
        if (ln->event_id == event_id)
            return (uint64_t)(i - 1u);
    }
    return UINT64_MAX;
}

static void test_ut_wif_04(void)
{
    static const uint8_t cred[5] = { 1, 2, 3, 4, 5 }; /* test vector */
    static const wif_backoff_cfg_t cfg = {
        .initial_ns = 10u, .multiplier_num = 2u, .multiplier_den = 1u,
        .cap_ns = 20u, .jitter_span_ns = 0u, .max_attempts = 2u,
    };
    TF_REQUIRE(wif_sm_factory_reset(NULL) == COMMON_ERR_INVALID_ARG);

    /* Factory reset from each state reaches UNPROVISIONED with erase first. */
    const wif_state_t targets[] = {
        WIF_STATE_UNPROVISIONED, WIF_STATE_PROVISIONING, WIF_STATE_CONNECTING,
        WIF_STATE_CONNECTED, WIF_STATE_RECONNECTING, WIF_STATE_FAILED,
    };
    for (size_t t = 0; t < sizeof(targets) / sizeof(targets[0]); ++t) {
        wif_fixture_t f;
        fixture_init(&f, &cfg, 1);
        fixture_save_cred(&f, cred, sizeof(cred));
        wif_state_t target = targets[t];
        switch (target) {
        case WIF_STATE_UNPROVISIONED:
            break;
        case WIF_STATE_PROVISIONING:
            TF_REQUIRE(wif_sm_provisioning_begin(&f.sm) == COMMON_OK);
            break;
        case WIF_STATE_CONNECTING:
            TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
            break;
        case WIF_STATE_CONNECTED:
            TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
            TF_REQUIRE(wif_sm_connect_result(&f.sm, true, 100u) == COMMON_OK);
            break;
        case WIF_STATE_RECONNECTING:
            TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
            TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 100u) == COMMON_OK);
            break;
        case WIF_STATE_FAILED:
            TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
            TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 100u) == COMMON_OK);
            TF_REQUIRE(wif_sm_tick(&f.sm, 110u) == COMMON_OK);
            TF_REQUIRE(wif_sm_connect_result(&f.sm, false, 110u) == COMMON_OK);
            break;
        default:
            TF_REQUIRE(0);
            break;
        }
        TF_REQUIRE(wif_sm_state(&f.sm) == target);
        uint64_t disconnects_before = f.ops_mock.disconnect_calls;
        TF_REQUIRE(wif_sm_factory_reset(&f.sm) == COMMON_OK);
        TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
        TF_REQUIRE(!wif_sm_cred_invalid(&f.sm));
        TF_REQUIRE(f.sm.stats.factory_resets == 1u);
        TF_REQUIRE(f.cred_mock.erases == 1u);
        TF_REQUIRE(f.store.erase_ops == 1u);
        TF_REQUIRE(!wif_cred_mock_present(&f.cred_mock));
        TF_REQUIRE(f.load_buf.len == 0u); /* loaded blob wiped */
        for (size_t i = 0; i < sizeof(f.load_bytes); ++i)
            TF_REQUIRE(f.load_bytes[i] == 0u);
        uint64_t expect_disconnect =
            (target == WIF_STATE_CONNECTED || target == WIF_STATE_CONNECTING) ? 1u : 0u;
        TF_REQUIRE(f.ops_mock.disconnect_calls == disconnects_before + expect_disconnect);
        /* Erase (CRED_OP arg0=3) precedes the state move and FACTORY_RESET. */
        uint64_t erase_idx = find_last_event(&f.log, WIF_EVT_ID_CRED_OP, 3u);
        uint64_t state_idx = find_last_state_to(&f.log, (uint32_t)WIF_STATE_UNPROVISIONED);
        uint64_t reset_idx = find_last_event_any(&f.log, WIF_EVT_ID_FACTORY_RESET);
        TF_REQUIRE(erase_idx != UINT64_MAX && state_idx != UINT64_MAX &&
                   reset_idx != UINT64_MAX);
        TF_REQUIRE(erase_idx < state_idx && state_idx < reset_idx);
    }

    /* P-WIF-05: cancel the provisioning session before factory reset. */
    wif_fixture_t f;
    fixture_init(&f, &cfg, 1);
    fixture_save_cred(&f, cred, sizeof(cred));
    static const wif_prov_policy_t prov_pol = {
        .session_timeout_ns = 1000u,
        .min_blob_len = 1u,
        .max_blob_len = 16u,
        .charset_ok = test_charset_ok,
    };
    wif_prov_t prov;
    TF_REQUIRE(wif_prov_init(&prov, &f.sm, &prov_pol) == COMMON_OK);
    TF_REQUIRE(wif_prov_session_open(&prov, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_PROVISIONING);
    wif_prov_session_cancel(&prov);
    TF_REQUIRE(!wif_prov_session_active(&prov));
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(f.cred_mock.erases == 0u); /* cancel does not erase */
    TF_REQUIRE(wif_sm_factory_reset(&f.sm) == COMMON_OK);
    TF_REQUIRE(f.cred_mock.erases == 1u);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);

    /* Erase failure: FAILED + cred_invalid, only factory reset clears it. */
    fixture_init(&f, &cfg, 1);
    fixture_save_cred(&f, cred, sizeof(cred));
    TF_REQUIRE(wif_sm_start(&f.sm, 100u) == COMMON_OK);
    TF_REQUIRE(wif_sm_connect_result(&f.sm, true, 100u) == COMMON_OK);
    fault_inject_arm(&f.cred_mock.erase_point, FAULT_HAL, 1);
    TF_REQUIRE(wif_sm_factory_reset(&f.sm) == COMMON_ERR_IO);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_FAILED);
    TF_REQUIRE(wif_sm_cred_invalid(&f.sm));
    TF_REQUIRE(f.sm.stats.erase_failures == 1u);
    TF_REQUIRE(f.sm.stats.factory_resets == 1u);
    TF_REQUIRE(f.cred_mock.present); /* failed erase kept stored bytes */
    TF_REQUIRE(wif_sm_manual_retry(&f.sm, 200u) == COMMON_ERR_BLOCKED);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_FAILED);
    /* Second factory reset succeeds and clears the invariant. */
    TF_REQUIRE(wif_sm_factory_reset(&f.sm) == COMMON_OK);
    TF_REQUIRE(wif_sm_state(&f.sm) == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(!wif_sm_cred_invalid(&f.sm));
    TF_REQUIRE(f.sm.stats.erase_failures == 1u);
    TF_REQUIRE(f.sm.stats.factory_resets == 2u);
    TF_REQUIRE(!f.cred_mock.present);
}

/* ---------- UT-WIF-05: version traceability + temperature derate hook ---------- */

typedef struct {
    wif_temp_level_t levels[8];
    size_t count;
} derate_rec_t;

static void derate_hook(void *ctx, wif_temp_level_t level)
{
    derate_rec_t *r = ctx;
    if (r->count < sizeof(r->levels) / sizeof(r->levels[0]))
        r->levels[r->count++] = level;
}

static common_status_t budget_hook(void *ctx, wif_budget_t *out)
{
    const wif_budget_t *src = ctx;
    *out = *src;
    return COMMON_OK;
}

static common_status_t budget_hook_fail(void *ctx, wif_budget_t *out)
{
    (void)ctx;
    (void)out;
    return COMMON_ERR_IO;
}

static void test_ut_wif_05(void)
{
    wif_fixture_t f;
    fixture_init(&f, &k_test_backoff, 1);
    wif_link_t link;
    TF_REQUIRE(wif_link_init(NULL, &f.sm, &f.log) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_init(&link, NULL, &f.log) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_init(&link, &f.sm, &f.log) == COMMON_OK);
    TF_REQUIRE(link.temp_level == WIF_TEMP_LEVEL_UNKNOWN);

    /* Traceability export carries unconfigured/unknown tags where unsourced. */
    wif_version_record_t rec;
    TF_REQUIRE(wif_link_export_version(NULL, &rec) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_export_version(&link, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_export_version(&link, &rec) == COMMON_OK);
    TF_REQUIRE(rec.slice_id != NULL && strcmp(rec.slice_id, "wif-poc-slice") == 0);
    TF_REQUIRE(rec.driver_tag != NULL && strcmp(rec.driver_tag, "bcmdhd") == 0);
    TF_REQUIRE(strcmp(rec.chip_type, COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(rec.firmware_rev, COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(rec.backoff_configured == true);
    TF_REQUIRE(rec.backoff.initial_ns == k_test_backoff.initial_ns &&
               rec.backoff.cap_ns == k_test_backoff.cap_ns &&
               rec.backoff.max_attempts == k_test_backoff.max_attempts);
    TF_REQUIRE(rec.state == WIF_STATE_UNPROVISIONED);
    TF_REQUIRE(rec.temp_level == WIF_TEMP_LEVEL_UNKNOWN);

    /* Ex-unconfigured backoff and live SM state are reflected. */
    wif_fixture_t g;
    fixture_init(&g, NULL, 0);
    wif_link_t link_g;
    TF_REQUIRE(wif_link_init(&link_g, &g.sm, NULL) == COMMON_OK);
    TF_REQUIRE(wif_sm_provisioning_begin(&g.sm) == COMMON_OK);
    TF_REQUIRE(wif_link_export_version(&link_g, &rec) == COMMON_OK);
    TF_REQUIRE(rec.backoff_configured == false);
    TF_REQUIRE(rec.backoff.initial_ns == 0u && rec.backoff.max_attempts == 0u);
    TF_REQUIRE(rec.state == WIF_STATE_PROVISIONING);

    /* Temperature levels: unknown/out-of-range rejected, others forwarded. */
    derate_rec_t drec;
    memset(&drec, 0, sizeof(drec));
    wif_link_bind_derate_hook(&link, derate_hook, &drec);
    wif_link_bind_derate_hook(NULL, derate_hook, &drec);
    TF_REQUIRE(wif_link_on_temp_level(NULL, WIF_TEMP_LEVEL_NORMAL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_UNKNOWN) ==
               COMMON_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_COUNT) ==
               COMMON_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(drec.count == 0u && link.temp_events == 0u && link.derate_calls == 0u);
    TF_REQUIRE(evt_log_count(&f.log) >= 2u);
    const evt_log_line_t *ln = evt_log_at(&f.log, evt_log_count(&f.log) - 1);
    TF_REQUIRE(ln->event_id == WIF_EVT_ID_TEMP_LEVEL && ln->fault == FAULT_UNKNOWN_EVENT);

    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_NORMAL) == COMMON_OK);
    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_WARN) == COMMON_OK);
    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_CRITICAL) == COMMON_OK);
    TF_REQUIRE(wif_link_on_temp_level(&link, WIF_TEMP_LEVEL_NORMAL) == COMMON_OK);
    TF_REQUIRE(drec.count == 4u);
    TF_REQUIRE(drec.levels[0] == WIF_TEMP_LEVEL_NORMAL &&
               drec.levels[1] == WIF_TEMP_LEVEL_WARN &&
               drec.levels[2] == WIF_TEMP_LEVEL_CRITICAL &&
               drec.levels[3] == WIF_TEMP_LEVEL_NORMAL);
    TF_REQUIRE(link.temp_level == WIF_TEMP_LEVEL_NORMAL);
    TF_REQUIRE(link.temp_events == 4u && link.derate_calls == 4u);
    ln = evt_log_at(&f.log, evt_log_count(&f.log) - 1);
    TF_REQUIRE(ln->event_id == WIF_EVT_ID_TEMP_LEVEL && ln->fault == FAULT_NONE &&
               ln->arg0 == (uint32_t)WIF_TEMP_LEVEL_NORMAL);
    TF_REQUIRE(wif_link_export_version(&link, &rec) == COMMON_OK);
    TF_REQUIRE(rec.temp_level == WIF_TEMP_LEVEL_NORMAL);

    /* Valid level without a hook bound still updates state/observability. */
    derate_rec_t unused;
    memset(&unused, 0, sizeof(unused));
    wif_link_bind_derate_hook(&link_g, NULL, NULL);
    TF_REQUIRE(wif_link_on_temp_level(&link_g, WIF_TEMP_LEVEL_WARN) == COMMON_OK);
    TF_REQUIRE(link_g.temp_level == WIF_TEMP_LEVEL_WARN && link_g.temp_events == 1u &&
               link_g.derate_calls == 0u);

    /* Budget placeholder: unconfigured without a hook, hook output passthrough. */
    wif_budget_t budget;
    memset(&budget, 0xFF, sizeof(budget));
    TF_REQUIRE(wif_link_budget_sample(NULL, &budget) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_budget_sample(&link, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(wif_link_budget_sample(&link, &budget) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(!budget.known && budget.throughput == 0u && budget.power == 0u &&
               budget.coexistence == 0u);
    const wif_budget_t want = { .known = true, .throughput = 11u, .power = 22u,
                                .coexistence = 33u }; /* test vector */
    wif_link_bind_budget_hook(&link, budget_hook, (void *)&want);
    wif_link_bind_budget_hook(NULL, budget_hook, NULL);
    TF_REQUIRE(wif_link_budget_sample(&link, &budget) == COMMON_OK);
    TF_REQUIRE(budget.known && budget.throughput == 11u && budget.power == 22u &&
               budget.coexistence == 33u);
    wif_link_bind_budget_hook(&link, budget_hook_fail, NULL);
    TF_REQUIRE(wif_link_budget_sample(&link, &budget) == COMMON_ERR_IO);
}

const ut_case_t wifi_cases[] = {
    UT_CASE("UT-WIF-01", test_ut_wif_01),
    UT_CASE("UT-WIF-02", test_ut_wif_02),
    UT_CASE("UT-WIF-03", test_ut_wif_03),
    UT_CASE("UT-WIF-04", test_ut_wif_04),
    UT_CASE("UT-WIF-05", test_ut_wif_05),
};

const size_t wifi_cases_count = sizeof(wifi_cases) / sizeof(wifi_cases[0]);
