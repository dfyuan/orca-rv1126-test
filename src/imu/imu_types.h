#ifndef IMU_TYPES_H
#define IMU_TYPES_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"

/* The top half runs in ISR context and must never fall back to a libatomic
 * lock: the slot/queue atomics are 32/64-bit, so require them lock-free. */
_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2 && ATOMIC_LONG_LOCK_FREE == 2 &&
                   ATOMIC_INT_LOCK_FREE == 2,
               "IMU requires lock-free 32-bit and 64-bit atomics");

/* Placeholder provenance for the IMU slice (docs/design/design.md §5):
 *   ADR-07     baseline RV1126 DTS has no IMU node; the hardware side is an
 *              unsourced placeholder. No I2C bus/address, interrupt line/GPIO,
 *              register address, range, sample rate, threshold or report period
 *              appears in this slice.
 *   UNK-IMU-04 selected IMU / driver family     -> caller-supplied expected chip id
 *   UNK-IMU-05 I2C bus, address, IRQ GPIO, rail -> only the imu_hal_ops_t / mock seam
 *   UNK-IMU-06 sample rate, range, thresholds   -> caller-supplied report_len plus
 *              an optional field validator; no default exists
 *   UNK-IMU-07 report period (timing quantity)  -> never embedded; the caller paces
 *   UNK-IMU-08 queue capacity (P-IMU-02)        -> caller-provided storage, no default
 *   P-IMU-01   driver family placeholder (candidate list, not a selection)
 *   P-IMU-02   queue capacity = configuration item (UNK-IMU-08)
 *   P-IMU-03   example event fields placeholder (imu_evt_t)
 *   A-IMU-01   placeholder event table: IMU_EVT_DATA_READY + IMU_EVT_MOTION
 *   A-06       timestamps come only from the injected mono_clock_ns()
 *
 * Concurrency model: the report path is single-producer (top half,
 * imu_irq_handler, ISR context) / single-consumer (thread-side imu_process).
 * The top half never blocks, allocates, logs, sleeps or parses. The full
 * contract is in the file header of imu_irq.c.
 */

/* Module-local status codes (design.md §5.5 names IMU_ERR_ID explicitly). */
typedef enum {
    IMU_OK = 0,
    IMU_ERR_INVALID_ARG,    /* NULL or undersized caller argument */
    IMU_ERR_NOT_CONFIGURED, /* required caller config absent; no default exists */
    IMU_ERR_LEN,            /* report length != configured report_len */
    IMU_ERR_FIELD,          /* injected field validator rejected the payload */
    IMU_ERR_ID,             /* chip ID mismatch -> device disabled (IMU-07) */
    IMU_ERR_BUS,            /* bus transfer failed (mock injection) */
    IMU_ERR_EMPTY,          /* queue has nothing to pop */
    IMU_ERR_DISABLED,       /* device gate is closed (probe not passed / failed) */
    IMU_ERR_BLOCKED         /* top-half non-blocking contract violated (host guard) */
} imu_status_t;

/* ---------- Enable gate shared by the thread side and the top half ---------- */

/* Closed at init: the top half forwards nothing until imu_probe() opens it.
 * Thread side writes (imu_probe / imu_gate_set); the top half reads it with
 * acquire ordering and only checks it, never writes it. */
typedef struct {
    _Atomic bool enabled;
} imu_gate_t;

void imu_gate_set(imu_gate_t *gate, bool enabled);

/* ---------- Report parsing (IMU-01, imu_report.c) ---------- */

/* Optional payload check supplied by the caller (payload layout is the selected
 * device's business and remains UNK-IMU-04/06). NULL = structural length check
 * only. */
typedef bool (*imu_field_valid_fn)(void *ctx, const uint8_t *raw, size_t len);

typedef struct {
    size_t report_len;              /* expected report payload bytes (UNK-IMU-06) */
    imu_field_valid_fn field_valid; /* optional; NULL = length check only */
    void *field_valid_ctx;
} imu_report_cfg_t;

/* A structurally accepted report. `raw` borrows the caller's buffer. */
typedef struct {
    uint64_t ts_ns;
    uint64_t seq; /* capture sequence assigned by the top half */
    const uint8_t *raw;
    size_t raw_len;
} imu_report_t;

typedef struct {
    uint64_t parsed_ok;
    uint64_t err_len;
    uint64_t err_field;
} imu_parse_stats_t;

/* `report_len == 0` means no report layout is configured -> IMU_ERR_NOT_CONFIGURED. */
imu_status_t imu_report_cfg_valid(const imu_report_cfg_t *cfg);

/* Structural parse: length must equal cfg->report_len, then the optional field
 * validator runs. *out is written only on IMU_OK; *stats (optional) counts the
 * outcome of every call that had all arguments. */
imu_status_t imu_report_parse(const uint8_t *raw, size_t len, uint64_t ts_ns, uint64_t seq,
                              const imu_report_cfg_t *cfg, imu_report_t *out,
                              imu_parse_stats_t *stats);

/* ---------- Bounded queue (IMU-03, imu_queue.c) ---------- */

/* One ring slot. `token` is the commit token: capture sequence + 1 while the
 * slot content is complete, 0 while the producer is rewriting it. The consumer
 * checks it before and after copying so a lapped slot is discarded, not parsed.
 * Metadata are relaxed atomics (no C11 data race, no 64-bit tear on 32-bit
 * targets); the payload bytes stay plain and are guarded by the token sequence
 * (seqlock convention, see imu_queue.c). */
typedef struct {
    _Atomic uint_fast64_t token;
    _Atomic uint64_t ts_ns;
    _Atomic uint64_t seq;
    _Atomic uint32_t raw_len;
    _Atomic uint32_t copy_len;
} imu_slot_t;

typedef struct {
    imu_slot_t *slots;  /* caller storage, [capacity] */
    uint8_t *payload;   /* caller storage, [capacity * slot_bytes] */
    size_t slot_bytes;  /* bytes per slot; caller's maximum storable report length */
    size_t capacity;    /* P-IMU-02 / UNK-IMU-08: caller config, no default */
    _Atomic uint64_t head;           /* producer-owned free-running write index */
    _Atomic uint64_t tail;           /* consumer-owned free-running read index */
    _Atomic uint64_t pushed;         /* producer side */
    _Atomic uint64_t dropped_oldest; /* producer side: drop-oldest reclaims; approximate count (see imu_queue.c) */
    uint64_t high_water;             /* producer side: max occupancy observed after a push */
    uint64_t popped;                 /* consumer side */
    uint64_t stale_skipped;          /* consumer side: entries the producer had already lapped */
    uint64_t torn;                   /* consumer side: slots overwritten while being copied */
} imu_queue_t;

/* Pop result. raw_len is the length the top half was handed; copy_len is what
 * was actually stored/copied (never more than slot_bytes). */
typedef struct {
    uint64_t ts_ns;
    uint64_t seq;
    uint32_t raw_len;
    uint32_t copy_len;
} imu_q_rec_t;

/* All storage is caller-provided; slot_bytes and capacity must both be non-zero. */
imu_status_t imu_queue_init(imu_queue_t *q, imu_slot_t *slots, uint8_t *payload,
                            size_t slot_bytes, size_t capacity);

/* Top-half push (single producer, ISR context). Copies min(raw_len, slot_bytes)
 * bytes and keeps the original length in the slot. Full queue -> oldest slot is
 * reclaimed and counted in dropped_oldest. Never blocks, allocates or logs. */
imu_status_t imu_queue_push(imu_queue_t *q, uint64_t ts_ns, const uint8_t *raw, size_t raw_len);

/* Thread-side pop (single consumer). Copies the record into *rec_out and its
 * payload into buf (buf_len must be at least slot_bytes). Returns IMU_ERR_EMPTY
 * when no valid entry is left. */
imu_status_t imu_queue_pop(imu_queue_t *q, imu_q_rec_t *rec_out, uint8_t *buf, size_t buf_len);

/* ---------- Top half (IMU-03, imu_irq.c) ---------- */

/* UT-IMU-06 host guard: measures virtual time across the top half. Zero elapsed
 * is the non-blocking contract itself, not a sourced timing budget (UNK-IMU-07
 * has no value). Only a deterministic injected clock makes the check meaningful. */
typedef struct {
    uint64_t checks;
    uint64_t violations;
    uint64_t max_elapsed_ns;
} imu_irq_guard_t;

typedef struct {
    imu_queue_t *queue;     /* required */
    imu_gate_t *gate;       /* optional; NULL = no gate (the top half always accepts) */
    imu_irq_guard_t *guard; /* optional UT-IMU-06 guard */
    _Atomic uint64_t isr_cnt;
    _Atomic uint64_t disabled_skips;
    _Atomic uint64_t bad_arg;
    _Atomic uint64_t no_timebase;
} imu_irq_ctx_t;

imu_status_t imu_irq_init(imu_irq_ctx_t *ctx, imu_queue_t *queue, imu_gate_t *gate,
                          imu_irq_guard_t *guard);

/* Top half (ISR context), the (ts, raw) pair of design.md §5.1: tags `raw` with
 * mono_clock_ns() and pushes it. Never blocks, allocates, logs or parses.
 * Returns IMU_OK when enqueued, IMU_ERR_DISABLED (gate closed),
 * IMU_ERR_INVALID_ARG (NULL ctx/queue/raw or zero length),
 * IMU_ERR_NOT_CONFIGURED (no monotonic clock source installed),
 * IMU_ERR_BLOCKED (host guard saw elapsed time inside the handler). */
imu_status_t imu_irq_handler(imu_irq_ctx_t *ctx, const uint8_t *raw, size_t raw_len);

/* ---------- Event engine and serialization (IMU-02, imu_events.c) ---------- */

typedef enum {
    IMU_EVT_DATA_READY = 1, /* placeholder: one accepted report (A-IMU-01) */
    IMU_EVT_MOTION = 2,     /* placeholder example event (A-IMU-01) */
    IMU_EVT_COUNT
} imu_event_type_t;

/* P-IMU-03 example event field set placeholder. */
typedef struct {
    imu_event_type_t type;
    uint64_t ts_ns;      /* report timestamp taken in the top half */
    uint64_t seq;        /* engine-local monotonic sequence, 0-based */
    uint64_t report_seq; /* capture sequence of the source report */
    uint32_t raw_len;    /* source report length */
} imu_evt_t;

typedef void (*imu_evt_sink_fn)(void *ctx, const imu_evt_t *evt);
/* Optional motion classifier injected by the caller. NULL = IMU_EVT_MOTION never
 * fires (the threshold is UNK-IMU-06, so the slice carries no rule of its own). */
typedef bool (*imu_motion_fn)(void *ctx, const uint8_t *raw, size_t len);

typedef struct {
    uint64_t reports;
    uint64_t data_ready;
    uint64_t motion;
} imu_evt_stats_t;

typedef struct {
    imu_evt_sink_fn sink; /* optional; NULL = events are counted only */
    void *sink_ctx;
    imu_motion_fn motion_fn;
    void *motion_ctx;
    uint64_t next_seq;
    imu_evt_stats_t stats;
} imu_evt_engine_t;

imu_status_t imu_evt_engine_init(imu_evt_engine_t *eng, imu_evt_sink_fn sink, void *sink_ctx,
                                 imu_motion_fn motion_fn, void *motion_ctx);

/* Emits IMU_EVT_DATA_READY for an accepted report, then IMU_EVT_MOTION when the
 * injected classifier says so. Each event goes to the sink (when present). */
imu_status_t imu_evt_engine_on_report(imu_evt_engine_t *eng, const imu_report_t *rep);

/* Text form: key=value line, NUL-terminated when buf_len > 0. Returns the length
 * written excluding NUL, 0 on invalid arguments. */
size_t imu_evt_format(const imu_evt_t *evt, char *buf, size_t buf_len);

/* Binary form, little-endian, IMU_EVT_WIRE_BYTES bytes:
 *   [0]      format version (IMU_EVT_WIRE_VERSION)
 *   [1]      event type
 *   [2..3]   reserved, 0
 *   [4..11]  ts_ns      (LE64)
 *   [12..19] seq        (LE64)
 *   [20..27] report_seq (LE64)
 *   [28..31] raw_len    (LE32)
 * Returns the bytes written, or 0 on invalid arguments/capacity. */
#define IMU_EVT_WIRE_VERSION 1u
#define IMU_EVT_WIRE_BYTES 32u
size_t imu_evt_encode(const imu_evt_t *evt, uint8_t *buf, size_t buf_len);
const char *imu_event_type_name(imu_event_type_t type);

/* ---------- Thread-side consumer (IMU-02, imu_events.c) ---------- */

typedef struct {
    uint64_t records; /* records popped from the queue */
    imu_parse_stats_t parse;
} imu_process_stats_t;

typedef struct {
    imu_queue_t *queue;
    imu_report_cfg_t report_cfg;
    imu_evt_engine_t *engine;
    evt_log_t *log;         /* optional structured log; never touched by the top half */
    uint8_t *scratch;       /* caller buffer, at least queue->slot_bytes */
    size_t scratch_len;
    uint64_t overflow_seen; /* last dropped_oldest value already logged */
    imu_process_stats_t stats;
} imu_consumer_t;

/* report_cfg->report_len must fit in queue->slot_bytes; scratch must be at least
 * queue->slot_bytes long. */
imu_status_t imu_consumer_init(imu_consumer_t *c, imu_queue_t *queue,
                               const imu_report_cfg_t *report_cfg, imu_evt_engine_t *engine,
                               uint8_t *scratch, size_t scratch_len, evt_log_t *log);

/* One thread-side step: pops at most one record, validates and parses it, and
 * feeds the event engine. Returns IMU_OK when a report produced events,
 * IMU_ERR_EMPTY when the queue is empty, IMU_ERR_LEN / IMU_ERR_FIELD when the
 * record was dropped and counted. */
imu_status_t imu_process(imu_consumer_t *c);

/* Module-local evt_log event ids (EVT_MOD_IMU).
 *   PARSE_DROP_LEN / PARSE_DROP_FIELD: arg0 = raw_len, arg1 = 0.
 *   QUEUE_OVERFLOW: arg0 = newly dropped entries (saturating), arg1 = total dropped.
 *   ID_CHECK: arg0 = chip id, arg1 = expected id.
 *   ID_MISMATCH: arg0 = chip id, arg1 = expected id.
 *   BUS_ERROR: arg0 = imu_status_t from the id read, arg1 = 0. */
typedef enum {
    IMU_LOG_PARSE_DROP_LEN = 1,
    IMU_LOG_PARSE_DROP_FIELD = 2,
    IMU_LOG_QUEUE_OVERFLOW = 3,
    IMU_LOG_ID_CHECK = 4,
    IMU_LOG_ID_MISMATCH = 5,
    IMU_LOG_BUS_ERROR = 6
} imu_log_event_t;

/* ---------- Device self-check and HAL seam (IMU-04, imu_probe.c / imu_hal_mock.c) ---------- */

#define IMU_CHIP_ID_UNKNOWN ((uint16_t)0) /* UNK-IMU-04: chip id not sourced yet */

typedef enum {
    IMU_DEV_UNPROBED = 0, /* no successful probe yet; gate closed */
    IMU_DEV_READY,        /* id matched; gate open */
    IMU_DEV_ERROR,        /* id read failed; gate closed; recovery requires a new probe */
    IMU_DEV_DISABLED      /* id mismatch (IMU-07); gate closed; recovery requires a new probe */
} imu_dev_state_t;

typedef struct {
    uint64_t id_check; /* bus ID reads performed */
    uint64_t id_ok;
    uint64_t id_mismatch;
    uint64_t bus_err;
} imu_probe_stats_t;

typedef struct {
    imu_dev_state_t state;
    uint16_t expected_id; /* UNK-IMU-04: caller config, IMU_CHIP_ID_UNKNOWN = not configured */
    uint16_t chip_id;     /* last id read from the bus */
    imu_gate_t gate;
    imu_probe_stats_t stats;
} imu_device_t;

/* The only bus operation the slice needs for IMU-07. Register/bus specifics are
 * the adapter's business; the slice carries no address or register value. */
typedef struct {
    imu_status_t (*read_id)(void *ctx, uint16_t *id_out);
} imu_hal_ops_t;

imu_status_t imu_hal_ops_valid(const imu_hal_ops_t *ops);

/* Resets the device to UNPROBED, chip_id unknown, gate closed, stats zero. */
void imu_device_init(imu_device_t *dev, uint16_t expected_id);

/* ID self-check (IMU-07). Closes the gate on entry. On match: state READY, gate
 * open, IMU_OK. On mismatch: state DISABLED, IMU_ERR_ID. On bus failure: state
 * ERROR and the read status is returned. With expected_id unset: state stays
 * UNPROBED and IMU_ERR_NOT_CONFIGURED. Re-probing is the recovery path. */
imu_status_t imu_probe(imu_device_t *dev, const imu_hal_ops_t *ops, void *hal_ctx,
                       evt_log_t *log);

/* Mock bus / interrupt source (imu_hal_mock.c). Caller configures the chip id
 * it wants the mock to answer with; the mock never invents one. */
typedef struct {
    uint16_t chip_id;         /* read_id reply (UNK-IMU-04: caller config) */
    imu_status_t read_status; /* IMU_OK, or an injected error */
    uint64_t read_calls;
    uint64_t irq_fires;
    uint32_t payload_fill;    /* deterministic mock payload fill seed */
} imu_hal_mock_t;

void imu_hal_mock_init(imu_hal_mock_t *mock, uint16_t chip_id);
const imu_hal_ops_t *imu_hal_mock_ops(void);
void imu_hal_mock_set_chip_id(imu_hal_mock_t *mock, uint16_t chip_id); /* wrong-ID injection */
void imu_hal_mock_set_read_status(imu_hal_mock_t *mock, imu_status_t status); /* bus error injection */

/* Raises one mock interrupt: fills buf[0..len) with a deterministic mock pattern
 * (mock data only, not a device encoding) and calls imu_irq_handler(). Pass the
 * configured report length for a normal report, or any other length to inject a
 * short/long report. buf must hold len bytes. */
imu_status_t imu_hal_mock_irq(imu_hal_mock_t *mock, imu_irq_ctx_t *irq, uint8_t *buf, size_t len);

/* Raises `count` consecutive interrupts (count > 0) without a consumer in
 * between; with count > queue capacity this injects overflow. Returns the first
 * non-IMU_OK status, or IMU_OK. */
imu_status_t imu_hal_mock_irq_burst(imu_hal_mock_t *mock, imu_irq_ctx_t *irq, uint8_t *buf,
                                    size_t len, size_t count);

#endif
