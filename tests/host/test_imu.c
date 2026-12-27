#include "test_harness.h"

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <string.h>

#include "common/evt_log.h"
#include "common/mono_clock.h"
#include "imu/imu_types.h"

/* IMU unit tests (UT-IMU-01..06, trace.md §3).
 * Report lengths, slot sizes, capacities, chip ids and times are injected test
 * vectors only (UNK-IMU-04/06/07/08 stay open). */

typedef struct {
    uint64_t value;
} imu_test_clock_t;

static uint64_t imu_clock_static(void *ctx)
{
    imu_test_clock_t *c = ctx;
    return c->value;
}

static uint64_t imu_clock_advancing(void *ctx)
{
    imu_test_clock_t *c = ctx;
    c->value += 1u; /* test vector: one tick per call */
    return c->value;
}

/* ---------- UT-IMU-01: report parsing / bad packet drop ---------- */

typedef struct {
    uint8_t expect_first;
} field_ctx_t;

static bool field_validator(void *ctx, const uint8_t *raw, size_t len)
{
    field_ctx_t *f = ctx;
    return len >= 1u && raw[0] == f->expect_first;
}

static void test_ut_imu_01(void)
{
    TF_REQUIRE(imu_report_cfg_valid(NULL) == IMU_ERR_INVALID_ARG);
    imu_report_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    TF_REQUIRE(imu_report_cfg_valid(&cfg) == IMU_ERR_NOT_CONFIGURED);
    cfg.report_len = 6u; /* test vector report length */
    TF_REQUIRE(imu_report_cfg_valid(&cfg) == IMU_OK);

    const uint8_t raw[8] = { 0xAA, 1, 2, 3, 4, 5, 6, 7 }; /* test vector */
    imu_report_t out;
    memset(&out, 0, sizeof(out));
    imu_parse_stats_t stats;
    memset(&stats, 0, sizeof(stats));

    /* Length mismatch is dropped and counted; out is untouched. */
    TF_REQUIRE(imu_report_parse(raw, 5u, 100u, 1u, &cfg, &out, &stats) == IMU_ERR_LEN);
    TF_REQUIRE(out.raw == NULL && out.raw_len == 0u);
    TF_REQUIRE(imu_report_parse(raw, 7u, 100u, 2u, &cfg, &out, &stats) == IMU_ERR_LEN);
    TF_REQUIRE(stats.err_len == 2 && stats.parsed_ok == 0 && stats.err_field == 0);

    /* NULL arguments / missing config. */
    TF_REQUIRE(imu_report_parse(NULL, 6u, 0, 0, &cfg, &out, &stats) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_report_parse(raw, 6u, 0, 0, &cfg, NULL, &stats) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_report_parse(raw, 6u, 0, 0, NULL, &out, &stats) == IMU_ERR_INVALID_ARG);
    imu_report_cfg_t zero_cfg;
    memset(&zero_cfg, 0, sizeof(zero_cfg));
    TF_REQUIRE(imu_report_parse(raw, 6u, 0, 0, &zero_cfg, &out, &stats) ==
               IMU_ERR_NOT_CONFIGURED);

    /* Length ok, optional field validator rejects -> dropped and counted. */
    field_ctx_t fctx = { 0xAA };
    cfg.field_valid = field_validator;
    cfg.field_valid_ctx = &fctx;
    const uint8_t bad_field[6] = { 0x55, 1, 2, 3, 4, 5 }; /* test vector */
    TF_REQUIRE(imu_report_parse(bad_field, 6u, 110u, 3u, &cfg, &out, &stats) ==
               IMU_ERR_FIELD);
    TF_REQUIRE(stats.err_field == 1 && stats.parsed_ok == 0 && out.raw == NULL);

    /* Accepted report carries ts/seq/borrowed raw/length. */
    TF_REQUIRE(imu_report_parse(raw, 6u, 120u, 4u, &cfg, &out, &stats) == IMU_OK);
    TF_REQUIRE(out.ts_ns == 120u && out.seq == 4u && out.raw == raw && out.raw_len == 6u);
    TF_REQUIRE(stats.parsed_ok == 1 && stats.err_len == 2 && stats.err_field == 1);

    /* stats is optional. */
    TF_REQUIRE(imu_report_parse(raw, 6u, 130u, 5u, &cfg, &out, NULL) == IMU_OK);
    TF_REQUIRE(out.ts_ns == 130u && out.seq == 5u);
}

/* ---------- UT-IMU-02: placeholder event table + serialization ---------- */

typedef struct {
    imu_evt_t items[16];
    size_t count;
} imu_evt_rec_t;

static void imu_evt_sink(void *ctx, const imu_evt_t *evt)
{
    imu_evt_rec_t *r = ctx;
    if (r->count < sizeof(r->items) / sizeof(r->items[0]))
        r->items[r->count++] = *evt;
}

static bool motion_classifier(void *ctx, const uint8_t *raw, size_t len)
{
    const uint8_t *want = ctx;
    return len >= 1u && raw[0] == *want;
}

static uint32_t rd_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint64_t rd_le64(const uint8_t *p)
{
    uint64_t v = 0;
    for (unsigned i = 0; i < 8u; ++i)
        v |= (uint64_t)p[i] << (8u * i);
    return v;
}

static void test_ut_imu_02(void)
{
    /* Placeholder event table (A-IMU-01): DATA_READY + MOTION. */
    TF_REQUIRE(imu_event_type_name(IMU_EVT_DATA_READY) != NULL);
    TF_REQUIRE(strcmp(imu_event_type_name(IMU_EVT_DATA_READY), "DATA_READY") == 0);
    TF_REQUIRE(strcmp(imu_event_type_name(IMU_EVT_MOTION), "MOTION") == 0);
    TF_REQUIRE(strcmp(imu_event_type_name(IMU_EVT_COUNT), COMMON_UNKNOWN_TAG) == 0);

    imu_evt_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    uint8_t motion_byte = 0x55;
    imu_evt_engine_t eng;
    TF_REQUIRE(imu_evt_engine_init(NULL, imu_evt_sink, &rec, NULL, NULL) ==
               IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_evt_engine_init(&eng, imu_evt_sink, &rec, motion_classifier,
                                   &motion_byte) == IMU_OK);
    TF_REQUIRE(eng.next_seq == 0 && eng.stats.reports == 0);

    const uint8_t raw_motion[2] = { 0x55, 0x01 }; /* test vector */
    const uint8_t raw_still[2] = { 0x00, 0x02 };  /* test vector */
    imu_report_t rep = { .ts_ns = 1000u, .seq = 42u, .raw = raw_motion, .raw_len = 2u };
    TF_REQUIRE(imu_evt_engine_on_report(NULL, &rep) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_evt_engine_on_report(&eng, NULL) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_evt_engine_on_report(&eng, &rep) == IMU_OK);
    TF_REQUIRE(rec.count == 2);
    TF_REQUIRE(rec.items[0].type == IMU_EVT_DATA_READY && rec.items[0].seq == 0u &&
               rec.items[0].ts_ns == 1000u && rec.items[0].report_seq == 42u &&
               rec.items[0].raw_len == 2u);
    TF_REQUIRE(rec.items[1].type == IMU_EVT_MOTION && rec.items[1].seq == 1u &&
               rec.items[1].report_seq == 42u);
    TF_REQUIRE(eng.stats.reports == 1 && eng.stats.data_ready == 1 && eng.stats.motion == 1);

    rep.raw = raw_still;
    rep.ts_ns = 2000u;
    rep.seq = 43u;
    TF_REQUIRE(imu_evt_engine_on_report(&eng, &rep) == IMU_OK);
    TF_REQUIRE(rec.count == 3);
    TF_REQUIRE(rec.items[2].type == IMU_EVT_DATA_READY && rec.items[2].seq == 2u);
    TF_REQUIRE(eng.stats.reports == 2 && eng.stats.data_ready == 2 && eng.stats.motion == 1);

    /* NULL sink / NULL classifier: counted only, MOTION never fires. */
    imu_evt_engine_t eng2;
    TF_REQUIRE(imu_evt_engine_init(&eng2, NULL, NULL, NULL, NULL) == IMU_OK);
    TF_REQUIRE(imu_evt_engine_on_report(&eng2, &rep) == IMU_OK);
    TF_REQUIRE(eng2.stats.data_ready == 1 && eng2.stats.motion == 0);
    rep.raw = NULL;
    TF_REQUIRE(imu_evt_engine_on_report(&eng, &rep) == IMU_ERR_INVALID_ARG);

    /* Text format. */
    imu_evt_t evt = { .type = IMU_EVT_DATA_READY, .ts_ns = 123u, .seq = 4u,
                      .report_seq = 5u, .raw_len = 6u };
    char buf[128];
    size_t n = imu_evt_format(&evt, buf, sizeof(buf));
    TF_REQUIRE(n == strlen(buf));
    TF_REQUIRE(strcmp(buf, "type=DATA_READY ts_ns=123 seq=4 report_seq=5 raw_len=6") == 0);
    evt.ts_ns = MONO_CLOCK_NS_UNSET;
    TF_REQUIRE(imu_evt_format(&evt, buf, sizeof(buf)) > 0);
    TF_CHECK(strstr(buf, "ts_ns=UNKNOWN") != NULL);
    char small[10];
    size_t nt = imu_evt_format(&evt, small, sizeof(small));
    TF_REQUIRE(nt == sizeof(small) - 1 && small[sizeof(small) - 1] == '\0');
    TF_REQUIRE(imu_evt_format(&evt, small, 0) == 0);
    TF_REQUIRE(imu_evt_format(NULL, buf, sizeof(buf)) == 0);
    TF_REQUIRE(imu_evt_format(&evt, NULL, sizeof(buf)) == 0);

    /* Binary little-endian form. */
    evt.type = IMU_EVT_MOTION;
    evt.ts_ns = UINT64_C(0x0102030405060708);
    evt.seq = UINT64_C(0x1112131415161718);
    evt.report_seq = UINT64_C(0x2122232425262728);
    evt.raw_len = 0xA1B2C3D4u;
    uint8_t wire[IMU_EVT_WIRE_BYTES];
    memset(wire, 0xEE, sizeof(wire));
    TF_REQUIRE(imu_evt_encode(&evt, wire, sizeof(wire)) == IMU_EVT_WIRE_BYTES);
    TF_REQUIRE(wire[0] == IMU_EVT_WIRE_VERSION && wire[1] == (uint8_t)IMU_EVT_MOTION);
    TF_REQUIRE(wire[2] == 0u && wire[3] == 0u);
    TF_REQUIRE(rd_le64(&wire[4]) == evt.ts_ns);
    TF_REQUIRE(rd_le64(&wire[12]) == evt.seq);
    TF_REQUIRE(rd_le64(&wire[20]) == evt.report_seq);
    TF_REQUIRE(rd_le32(&wire[28]) == evt.raw_len);
    TF_REQUIRE(imu_evt_encode(&evt, wire, IMU_EVT_WIRE_BYTES - 1u) == 0);
    TF_REQUIRE(imu_evt_encode(NULL, wire, sizeof(wire)) == 0);
    TF_REQUIRE(imu_evt_encode(&evt, NULL, sizeof(wire)) == 0);
    imu_evt_t bad = evt;
    bad.type = IMU_EVT_COUNT;
    TF_REQUIRE(imu_evt_encode(&bad, wire, sizeof(wire)) == 0);
    bad.type = (imu_event_type_t)0;
    TF_REQUIRE(imu_evt_encode(&bad, wire, sizeof(wire)) == 0);
}

/* ---------- UT-IMU-03: monotonic timestamp tagging + mono_clock concurrency ---------- */

#define IMU_CLK_THREADS 4
#define IMU_CLK_ITERS 20000

static _Atomic uint64_t g_imu_clk_counter;

static uint64_t imu_clock_shared(void *ctx)
{
    (void)ctx;
    return atomic_fetch_add(&g_imu_clk_counter, 1u) + 1u;
}

typedef struct {
    int bad;
} imu_clk_thread_t;

static void *imu_clk_thread(void *arg)
{
    imu_clk_thread_t *t = arg;
    const uint64_t total = (uint64_t)(IMU_CLK_THREADS * IMU_CLK_ITERS);
    for (int i = 0; i < IMU_CLK_ITERS; ++i) {
        uint64_t v = mono_clock_ns();
        if (v == MONO_CLOCK_NS_UNSET || v < 1u || v > total)
            t->bad++;
    }
    return NULL;
}

static void test_ut_imu_03(void)
{
    /* Queue + IRQ timestamp tagging from the injected monotonic clock. */
    imu_slot_t slots[4];
    uint8_t payload[4 * 8];
    imu_queue_t q;
    TF_REQUIRE(imu_queue_init(&q, slots, payload, 8u, 4u) == IMU_OK); /* test vector */

    imu_test_clock_t clk = { .value = 500u }; /* test vector */
    mono_clock_set_source(imu_clock_static, &clk);
    imu_gate_t gate;
    imu_gate_set(&gate, true);
    imu_irq_ctx_t irq;
    TF_REQUIRE(imu_irq_init(&irq, &q, &gate, NULL) == IMU_OK);

    const uint8_t raw1[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }; /* test vector */
    const uint8_t raw2[8] = { 8, 7, 6, 5, 4, 3, 2, 1 };
    TF_REQUIRE(imu_irq_handler(&irq, raw1, 8u) == IMU_OK);
    clk.value = 600u;
    TF_REQUIRE(imu_irq_handler(&irq, raw2, 8u) == IMU_OK);
    TF_REQUIRE(atomic_load(&irq.isr_cnt) == 2u);

    uint8_t buf[8];
    memset(buf, 0, sizeof(buf));
    imu_q_rec_t rec;
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_OK);
    TF_REQUIRE(rec.ts_ns == 500u && rec.seq == 0u && rec.raw_len == 8u && rec.copy_len == 8u);
    TF_REQUIRE(memcmp(buf, raw1, 8) == 0);
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_OK);
    TF_REQUIRE(rec.ts_ns == 600u && rec.seq == 1u);
    TF_REQUIRE(memcmp(buf, raw2, 8) == 0);
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_ERR_EMPTY);

    /* No clock installed: report is not forwarded (no guessed timestamp). */
    mono_clock_clear_source();
    TF_REQUIRE(imu_irq_handler(&irq, raw1, 8u) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(atomic_load(&irq.no_timebase) == 1u);
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_ERR_EMPTY);

    /* Bad argument / gate closed paths. */
    mono_clock_set_source(imu_clock_static, &clk);
    TF_REQUIRE(imu_irq_handler(&irq, NULL, 8u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_irq_handler(&irq, raw1, 0u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(atomic_load(&irq.bad_arg) == 2u);
    imu_gate_set(&gate, false);
    TF_REQUIRE(imu_irq_handler(&irq, raw1, 8u) == IMU_ERR_DISABLED);
    TF_REQUIRE(atomic_load(&irq.disabled_skips) == 1u);
    imu_gate_set(&gate, true);

    /* Oversized report keeps original length, copies only slot_bytes. */
    uint8_t big[12];
    for (size_t i = 0; i < sizeof(big); ++i)
        big[i] = (uint8_t)(i + 1u);
    TF_REQUIRE(imu_irq_handler(&irq, big, sizeof(big)) == IMU_OK);
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_OK);
    TF_REQUIRE(rec.raw_len == 12u && rec.copy_len == 8u);
    TF_REQUIRE(memcmp(buf, big, 8) == 0);

    TF_REQUIRE(imu_irq_init(NULL, &q, NULL, NULL) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_irq_init(&irq, NULL, NULL, NULL) == IMU_ERR_NOT_CONFIGURED);

    /* mono_clock ISR-safety: concurrent callers, lock-free clamp invariants. */
    atomic_store(&g_imu_clk_counter, 0u);
    mono_clock_set_source(imu_clock_shared, NULL);
    pthread_t th[IMU_CLK_THREADS];
    imu_clk_thread_t targs[IMU_CLK_THREADS];
    memset(targs, 0, sizeof(targs));
    for (int i = 0; i < IMU_CLK_THREADS; ++i)
        TF_REQUIRE(pthread_create(&th[i], NULL, imu_clk_thread, &targs[i]) == 0);
    for (int i = 0; i < IMU_CLK_THREADS; ++i)
        TF_REQUIRE(pthread_join(th[i], NULL) == 0);
    for (int i = 0; i < IMU_CLK_THREADS; ++i)
        TF_REQUIRE(targs[i].bad == 0);
    const uint64_t total = (uint64_t)(IMU_CLK_THREADS * IMU_CLK_ITERS);
    TF_REQUIRE(atomic_load(&g_imu_clk_counter) == total);
    TF_REQUIRE(mono_clock_ns() == total + 1u);
    TF_REQUIRE(mono_clock_regress_count() <= total);
    mono_clock_reset_stats();
    TF_REQUIRE(mono_clock_regress_count() == 0);
    mono_clock_clear_source();
}

/* ---------- UT-IMU-04: queue overflow, consumer logs, concurrency ---------- */

#define IMU_STRESS_N 30000u
#define IMU_STRESS_CAP 8u /* test vector */
#define IMU_STRESS_SLOT 8u

typedef struct {
    imu_queue_t *q;
    _Atomic int done;
    uint32_t pushed;
    uint32_t popped;
    uint32_t bad_payload;
    uint32_t bad_meta;
    int order_violation;
} imu_stress_t;

static void put_le64(uint8_t *dst, uint64_t v)
{
    for (unsigned i = 0; i < 8u; ++i)
        dst[i] = (uint8_t)((v >> (8u * i)) & 0xFFu);
}

static void *imu_producer_thread(void *arg)
{
    imu_stress_t *s = arg;
    for (uint32_t i = 0; i < IMU_STRESS_N; ++i) {
        uint8_t raw[IMU_STRESS_SLOT];
        put_le64(raw, (uint64_t)i);
        if (imu_queue_push(s->q, (uint64_t)i * 10u, raw, sizeof(raw)) != IMU_OK)
            s->pushed = UINT32_MAX; /* signal unexpected failure */
        else
            s->pushed++;
    }
    atomic_store(&s->done, 1);
    return NULL;
}

static void *imu_consumer_thread(void *arg)
{
    imu_stress_t *s = arg;
    uint8_t buf[IMU_STRESS_SLOT];
    imu_q_rec_t rec;
    uint64_t prev = 0;
    int have_prev = 0;
    for (;;) {
        imu_status_t st = imu_queue_pop(s->q, &rec, buf, sizeof(buf));
        if (st == IMU_OK) {
            uint64_t decoded = 0;
            for (unsigned i = 0; i < 8u; ++i)
                decoded |= (uint64_t)buf[i] << (8u * i);
            if (decoded != rec.seq)
                s->bad_payload++;
            if (rec.raw_len != IMU_STRESS_SLOT || rec.copy_len != IMU_STRESS_SLOT ||
                rec.ts_ns != rec.seq * 10u)
                s->bad_meta++;
            if (have_prev && rec.seq <= prev)
                s->order_violation = 1;
            prev = rec.seq;
            have_prev = 1;
            s->popped++;
        } else if (st == IMU_ERR_EMPTY) {
            if (atomic_load(&s->done) && s->q->tail == s->q->head)
                break;
            sched_yield();
        } else {
            s->bad_meta++;
            break;
        }
    }
    return NULL;
}

typedef struct {
    imu_evt_t items[8];
    size_t count;
} imu_consumer_rec_t;

static void consumer_sink(void *ctx, const imu_evt_t *evt)
{
    imu_consumer_rec_t *r = ctx;
    if (r->count < sizeof(r->items) / sizeof(r->items[0]))
        r->items[r->count++] = *evt;
}

static bool consumer_field_ok(void *ctx, const uint8_t *raw, size_t len)
{
    (void)ctx;
    return len >= 1u && raw[0] == 0xAAu;
}

static void test_ut_imu_04(void)
{
    /* Deterministic capacity/full/empty behaviour + alternating overwrite. */
    imu_slot_t slots[3];
    uint8_t payload[3 * 4];
    imu_queue_t q;
    TF_REQUIRE(imu_queue_init(NULL, slots, payload, 4u, 3u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_init(&q, NULL, payload, 4u, 3u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_init(&q, slots, NULL, 4u, 3u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_init(&q, slots, payload, 0u, 3u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_init(&q, slots, payload, 4u, 0u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_init(&q, slots, payload, 4u, 3u) == IMU_OK);

    imu_q_rec_t rec;
    uint8_t buf[4];
    TF_REQUIRE(imu_queue_push(&q, 0, NULL, 4u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_push(NULL, 0, buf, 4u) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(imu_queue_pop(&q, NULL, buf, 4u) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_pop(&q, &rec, NULL, 4u) == IMU_ERR_INVALID_ARG);
    uint8_t tiny[3];
    TF_REQUIRE(imu_queue_pop(&q, &rec, tiny, sizeof(tiny)) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_ERR_EMPTY);

    for (uint32_t i = 0; i < 5u; ++i) {
        uint32_t raw = i;
        TF_REQUIRE(imu_queue_push(&q, (uint64_t)(i + 1u) * 10u, (const uint8_t *)&raw,
                                  4u) == IMU_OK);
    }
    TF_REQUIRE(atomic_load(&q.dropped_oldest) == 2u);
    TF_REQUIRE(atomic_load(&q.pushed) == 5u);
    TF_REQUIRE(q.capacity == 3u);
    /* high_water is documented as max occupancy observed after a push. */
    TF_CHECK(q.high_water <= q.capacity);

    for (uint32_t want = 2; want < 5u; ++want) {
        uint32_t raw = 0xFFFFFFFFu;
        TF_REQUIRE(imu_queue_pop(&q, &rec, (uint8_t *)&raw, 4u) == IMU_OK);
        TF_REQUIRE(raw == want && rec.seq == want && rec.raw_len == 4u && rec.copy_len == 4u);
        TF_REQUIRE(rec.ts_ns == (uint64_t)(want + 1u) * 10u);
    }
    TF_REQUIRE(imu_queue_pop(&q, &rec, buf, sizeof(buf)) == IMU_ERR_EMPTY);
    TF_REQUIRE(q.stale_skipped == 2u && q.popped == 3u && q.torn == 0u);

    /* Alternating overwrite/read on a small ring. */
    imu_slot_t slots2[2];
    uint8_t payload2[2 * 4];
    imu_queue_t q2;
    TF_REQUIRE(imu_queue_init(&q2, slots2, payload2, 4u, 2u) == IMU_OK);
    uint32_t v;
    for (v = 0; v < 2; ++v)
        TF_REQUIRE(imu_queue_push(&q2, v, (const uint8_t *)&v, 4u) == IMU_OK);
    TF_REQUIRE(imu_queue_pop(&q2, &rec, (uint8_t *)&v, 4u) == IMU_OK && v == 0u);
    v = 2;
    TF_REQUIRE(imu_queue_push(&q2, 2u, (const uint8_t *)&v, 4u) == IMU_OK);
    TF_REQUIRE(imu_queue_pop(&q2, &rec, (uint8_t *)&v, 4u) == IMU_OK && v == 1u);
    TF_REQUIRE(imu_queue_pop(&q2, &rec, (uint8_t *)&v, 4u) == IMU_OK && v == 2u);
    TF_REQUIRE(imu_queue_pop(&q2, &rec, (uint8_t *)&v, 4u) == IMU_ERR_EMPTY);

    /* Consumer side: overflow log + parse-drop logs + event engine. */
    imu_slot_t slots3[2];
    uint8_t payload3[2 * 4];
    imu_queue_t q3;
    TF_REQUIRE(imu_queue_init(&q3, slots3, payload3, 4u, 2u) == IMU_OK);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);
    imu_consumer_rec_t crec;
    memset(&crec, 0, sizeof(crec));
    imu_evt_engine_t eng;
    TF_REQUIRE(imu_evt_engine_init(&eng, consumer_sink, &crec, NULL, NULL) == IMU_OK);
    imu_report_cfg_t rcfg = { .report_len = 4u, .field_valid = consumer_field_ok };
    uint8_t scratch[4];
    imu_consumer_t cons;
    TF_REQUIRE(imu_consumer_init(&cons, &q3, &rcfg, &eng, scratch, sizeof(scratch), &log) ==
               IMU_OK);
    /* Producer overflow before any pop: 5 pushes into capacity 2. */
    for (uint32_t i = 0; i < 5u; ++i) {
        uint8_t raw[4] = { 0xAA, (uint8_t)i, 0x00, 0x00 };
        TF_REQUIRE(imu_queue_push(&q3, i, raw, 4u) == IMU_OK);
    }
    uint8_t raw_badlen[4] = { 0xAA, 0x01, 0x02, 0x03 };
    TF_REQUIRE(imu_queue_push(&q3, 99u, raw_badlen, 3u) == IMU_OK); /* overwrites oldest */
    /* Queue retains the last two pushes: seq4 valid (0xAA,4) and bad-len seq5. */
    TF_REQUIRE(imu_process(&cons) == IMU_OK);
    TF_REQUIRE(crec.count == 1 && crec.items[0].type == IMU_EVT_DATA_READY);
    TF_REQUIRE(imu_process(&cons) == IMU_ERR_LEN);
    TF_REQUIRE(imu_process(&cons) == IMU_ERR_EMPTY);
    TF_REQUIRE(cons.stats.records == 2 && cons.stats.parse.parsed_ok == 1 &&
               cons.stats.parse.err_len == 1);
    /* Overflow log: 5 overflow drops happened before the consumer drained. */
    int found_overflow = 0;
    int found_drop_len = 0;
    for (size_t i = 0; i < evt_log_count(&log); ++i) {
        const evt_log_line_t *ln = evt_log_at(&log, i);
        if (ln->event_id == (uint32_t)IMU_LOG_QUEUE_OVERFLOW) {
            found_overflow++;
            TF_REQUIRE(ln->fault == FAULT_OVERFLOW && ln->arg0 == 4u && ln->arg1 == 4u);
        }
        if (ln->event_id == (uint32_t)IMU_LOG_PARSE_DROP_LEN) {
            found_drop_len++;
            TF_REQUIRE(ln->arg0 == 3u && ln->arg1 == 0u);
        }
    }
    TF_REQUIRE(found_overflow == 1 && found_drop_len == 1);

    /* Field-validator rejection is logged as PARSE_DROP_FIELD. */
    uint8_t raw_badfield[4] = { 0x55, 0x00, 0x00, 0x00 };
    TF_REQUIRE(imu_queue_push(&q3, 100u, raw_badfield, 4u) == IMU_OK);
    TF_REQUIRE(imu_process(&cons) == IMU_ERR_FIELD);
    const evt_log_line_t *last = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(last != NULL && last->event_id == (uint32_t)IMU_LOG_PARSE_DROP_FIELD &&
               last->arg0 == 4u);

    /* Bounded pthread stress: whole-slot consistency + accounting identity. */
    imu_slot_t sslots[IMU_STRESS_CAP];
    uint8_t spayload[IMU_STRESS_CAP * IMU_STRESS_SLOT];
    imu_queue_t sq;
    TF_REQUIRE(imu_queue_init(&sq, sslots, spayload, IMU_STRESS_SLOT, IMU_STRESS_CAP) ==
               IMU_OK);
    imu_stress_t ss;
    memset(&ss, 0, sizeof(ss));
    ss.q = &sq;
    atomic_init(&ss.done, 0);
    pthread_t prod;
    pthread_t cth;
    TF_REQUIRE(pthread_create(&prod, NULL, imu_producer_thread, &ss) == 0);
    TF_REQUIRE(pthread_create(&cth, NULL, imu_consumer_thread, &ss) == 0);
    TF_REQUIRE(pthread_join(prod, NULL) == 0);
    TF_REQUIRE(pthread_join(cth, NULL) == 0);
    TF_REQUIRE(ss.pushed == IMU_STRESS_N);
    TF_REQUIRE(ss.bad_payload == 0);
    TF_REQUIRE(ss.bad_meta == 0);
    TF_REQUIRE(ss.order_violation == 0);
    TF_REQUIRE(ss.popped == sq.popped);
    TF_REQUIRE(ss.popped + (uint32_t)sq.stale_skipped + (uint32_t)sq.torn == IMU_STRESS_N);
    TF_REQUIRE(sq.capacity == IMU_STRESS_CAP);
    TF_REQUIRE(sq.high_water >= IMU_STRESS_CAP);
}

/* ---------- UT-IMU-05: chip-ID self-check and disable ---------- */

static void test_ut_imu_05(void)
{
    const uint16_t test_id = 0x1234u; /* test vector chip id (UNK-IMU-04) */
    imu_hal_mock_t mock;
    imu_hal_mock_init(&mock, test_id);
    TF_REQUIRE(imu_hal_mock_ops() != NULL);
    TF_REQUIRE(imu_hal_ops_valid(NULL) == IMU_ERR_NOT_CONFIGURED);
    imu_hal_ops_t no_read = { NULL };
    TF_REQUIRE(imu_hal_ops_valid(&no_read) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(imu_hal_ops_valid(imu_hal_mock_ops()) == IMU_OK);

    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    imu_device_t dev;
    imu_device_init(&dev, test_id);
    TF_REQUIRE(dev.state == IMU_DEV_UNPROBED);
    TF_REQUIRE(dev.chip_id == IMU_CHIP_ID_UNKNOWN);
    TF_REQUIRE(atomic_load(&dev.gate.enabled) == false);
    TF_REQUIRE(dev.stats.id_check == 0 && dev.stats.id_ok == 0);

    /* Expected id not configured: no bus read, stays UNPROBED, gate closed. */
    imu_device_t unset;
    imu_device_init(&unset, IMU_CHIP_ID_UNKNOWN);
    TF_REQUIRE(imu_probe(&unset, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(unset.state == IMU_DEV_UNPROBED);
    TF_REQUIRE(mock.read_calls == 0);
    TF_REQUIRE(imu_probe(NULL, imu_hal_mock_ops(), &mock, NULL) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_probe(&dev, NULL, &mock, NULL) == IMU_ERR_NOT_CONFIGURED);

    /* Match: READY + gate open + ID_CHECK log. */
    TF_REQUIRE(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_OK);
    TF_REQUIRE(dev.state == IMU_DEV_READY);
    TF_REQUIRE(atomic_load(&dev.gate.enabled) == true);
    TF_REQUIRE(dev.chip_id == test_id);
    TF_REQUIRE(mock.read_calls == 1);
    TF_REQUIRE(dev.stats.id_check == 1 && dev.stats.id_ok == 1 && dev.stats.id_mismatch == 0);
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_ID_CHECK &&
               ln->fault == FAULT_NONE && ln->arg0 == test_id && ln->arg1 == test_id);

    /* Mismatch: DISABLED, gate closed, ID_MISMATCH log, recovery needs new probe. */
    imu_hal_mock_set_chip_id(&mock, 0x9999u); /* test vector wrong id */
    TF_REQUIRE(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_ID);
    TF_REQUIRE(dev.state == IMU_DEV_DISABLED);
    TF_REQUIRE(atomic_load(&dev.gate.enabled) == false);
    TF_REQUIRE(dev.chip_id == 0x9999u);
    TF_REQUIRE(dev.stats.id_mismatch == 1 && dev.stats.id_ok == 1);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_ID_MISMATCH &&
               ln->arg0 == 0x9999u && ln->arg1 == test_id);

    /* Bus error: ERROR + gate closed + BUS_ERROR log. */
    imu_hal_mock_set_read_status(&mock, IMU_ERR_BUS);
    TF_REQUIRE(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_BUS);
    TF_REQUIRE(dev.state == IMU_DEV_ERROR);
    TF_REQUIRE(atomic_load(&dev.gate.enabled) == false);
    TF_REQUIRE(dev.stats.bus_err == 1);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_BUS_ERROR &&
               ln->arg0 == (uint32_t)IMU_ERR_BUS);

    /* Zero id reply (unknown sentinel) is a bus/configuration error, not a match. */
    imu_hal_mock_set_chip_id(&mock, IMU_CHIP_ID_UNKNOWN);
    imu_hal_mock_set_read_status(&mock, IMU_OK);
    TF_REQUIRE(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(dev.state == IMU_DEV_ERROR);
    TF_REQUIRE(dev.stats.bus_err == 2);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_BUS_ERROR &&
               ln->fault == FAULT_NOT_CONFIGURED);

    /* Recovery via a new probe after the device answers the expected id. */
    imu_hal_mock_set_chip_id(&mock, test_id);
    TF_REQUIRE(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_OK);
    TF_REQUIRE(dev.state == IMU_DEV_READY);
    TF_REQUIRE(atomic_load(&dev.gate.enabled) == true);
    TF_REQUIRE(dev.stats.id_ok == 2);

    /* Mock helpers are NULL-safe; init resets counters. */
    imu_hal_mock_init(NULL, 0);
    imu_hal_mock_set_chip_id(NULL, 0);
    imu_hal_mock_set_read_status(NULL, IMU_ERR_BUS);
    imu_hal_mock_init(&mock, test_id);
    TF_REQUIRE(mock.read_calls == 0 && mock.irq_fires == 0 && mock.chip_id == test_id);
}

/* ---------- UT-IMU-06: top-half non-blocking host guard ---------- */

static void test_ut_imu_06(void)
{
    imu_slot_t slots[2];
    uint8_t payload[8];
    imu_queue_t q;
    TF_REQUIRE(imu_queue_init(&q, slots, payload, 4u, 2u) == IMU_OK);
    imu_gate_t gate;
    imu_gate_set(&gate, true);
    imu_irq_guard_t guard;
    memset(&guard, 0, sizeof(guard));
    imu_irq_ctx_t irq;
    TF_REQUIRE(imu_irq_init(&irq, &q, &gate, &guard) == IMU_OK);

    /* Deterministic clock that does not move inside the handler: zero elapsed. */
    imu_test_clock_t clk = { .value = 100u }; /* test vector */
    mono_clock_set_source(imu_clock_static, &clk);
    const uint8_t raw[4] = { 1, 2, 3, 4 }; /* test vector */
    TF_REQUIRE(imu_irq_handler(&irq, raw, sizeof(raw)) == IMU_OK);
    TF_REQUIRE(guard.checks == 1 && guard.violations == 0 && guard.max_elapsed_ns == 0);
    TF_REQUIRE(imu_irq_handler(&irq, raw, sizeof(raw)) == IMU_OK);
    TF_REQUIRE(guard.checks == 2 && guard.violations == 0);

    /* Clock advancing by one tick per read: handler is charged elapsed time and
     * rejected as a non-blocking contract violation. */
    clk.value = 100u;
    mono_clock_set_source(imu_clock_advancing, &clk);
    TF_REQUIRE(imu_irq_handler(&irq, raw, sizeof(raw)) == IMU_ERR_BLOCKED);
    TF_REQUIRE(guard.checks == 3 && guard.violations == 1);
    TF_REQUIRE(guard.max_elapsed_ns == 2u);

    /* Without a clock source the guard is inert and the handler refuses to tag. */
    mono_clock_clear_source();
    uint64_t checks_before = guard.checks;
    TF_REQUIRE(imu_irq_handler(&irq, raw, sizeof(raw)) == IMU_ERR_NOT_CONFIGURED);
    TF_REQUIRE(guard.checks == checks_before && guard.violations == 1);
    TF_REQUIRE(atomic_load(&irq.no_timebase) == 1u);

    /* Mock interrupt helpers drive the same handler and report burst errors. */
    imu_test_clock_t clk2 = { .value = 900u };
    mono_clock_set_source(imu_clock_static, &clk2);
    imu_irq_guard_t guard2;
    memset(&guard2, 0, sizeof(guard2));
    imu_irq_ctx_t irq2;
    TF_REQUIRE(imu_irq_init(&irq2, &q, &gate, &guard2) == IMU_OK);
    imu_hal_mock_t mock;
    imu_hal_mock_init(&mock, 0x1234u);
    uint8_t mbuf[4];
    TF_REQUIRE(imu_hal_mock_irq(&mock, &irq2, mbuf, sizeof(mbuf)) == IMU_OK);
    TF_REQUIRE(mock.irq_fires == 1 && guard2.checks == 1 && guard2.violations == 0);
    TF_REQUIRE(imu_hal_mock_irq(NULL, &irq2, mbuf, sizeof(mbuf)) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_hal_mock_irq(&mock, &irq2, NULL, sizeof(mbuf)) == IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_hal_mock_irq_burst(&mock, &irq2, mbuf, sizeof(mbuf), 0u) ==
               IMU_ERR_INVALID_ARG);
    TF_REQUIRE(imu_hal_mock_irq_burst(&mock, &irq2, mbuf, sizeof(mbuf), 3u) == IMU_OK);
    TF_REQUIRE(mock.irq_fires == 4 && guard2.checks == 4);
    mono_clock_clear_source();
}

const ut_case_t imu_cases[] = {
    UT_CASE("UT-IMU-01", test_ut_imu_01),
    UT_CASE("UT-IMU-02", test_ut_imu_02),
    UT_CASE("UT-IMU-03", test_ut_imu_03),
    UT_CASE("UT-IMU-04", test_ut_imu_04),
    UT_CASE("UT-IMU-05", test_ut_imu_05),
    UT_CASE("UT-IMU-06", test_ut_imu_06),
};

const size_t imu_cases_count = sizeof(imu_cases) / sizeof(imu_cases[0]);
