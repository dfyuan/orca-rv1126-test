#ifndef AUD_TYPES_H
#define AUD_TYPES_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"

/* AUD slice shared types (WP-S3-AUD-01, design.md §4).
 *
 * Provenance / placeholder map (unknowns.md):
 *   P-AUD-01 codec reference examples only: rk809_codec
 *            (K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:793) and es8311
 *            (K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:266); the selection
 *            itself is UNK-AUD-04. This slice talks to aud_ops_t only.
 *   P-AUD-02 buffer capacity tiers: the enum names a size class only; the
 *            element count of a tier is caller configuration passed to
 *            aud_ring_init(), never a constant in this slice.
 *   P-AUD-03 overflow policy default: AUD_OVERFLOW_DROP_OLDEST with counting.
 *   P-AUD-04 retry budget: caller configuration (AUD_RETRY_UNSET until given).
 *   UNK-AUD-05 gain range/step table: empty until sourced; rows carry a source.
 *   UNK-AUD-06 sample rate / bit depth / channels: not modelled; codec params
 *            travel opaquely through aud_codec_cfg_t.
 *   UNK-AUD-07 I2S pinout / MCLK: not modelled; no clock or pin value here.
 */

/* Module result codes. common_status_t has no code for a codec NACK or a muted
 * pull, so AUD carries its own enum; the common meanings are kept. */
typedef enum {
    AUD_OK = 0,
    AUD_ERR_INVALID_ARG,
    AUD_ERR_STATE,          /* command not allowed in the current state */
    AUD_ERR_NOT_CONFIGURED, /* required config/table absent (UNK-* still open) */
    AUD_ERR_HAL,            /* codec op NACKed after the retry budget -> ERROR */
    AUD_ERR_FULL,           /* push rejected: ring full (overflow counted) */
    AUD_ERR_EMPTY,          /* pop on an empty ring (underflow counted) */
    AUD_ERR_MUTED,          /* element popped and discarded: mute gate closed */
    AUD_ERR_BUSY,           /* STOPPING drain unfinished, or pop re-entered */
    AUD_ERR_COUNT
} aud_status_t;

/* ---------- Configuration enums (WP-S3-AUD-01) ---------- */

/* P-AUD-02: capacity tier names a size class; the actual element count is the
 * caller's configured ring capacity, never derived from this enum. */
typedef enum {
    AUD_BUF_TIER_SMALL = 0,
    AUD_BUF_TIER_MEDIUM,
    AUD_BUF_TIER_LARGE,
    AUD_BUF_TIER_COUNT
} aud_buf_tier_t;

/* design.md §4.4 overflow policy; caller picks one (P-AUD-03 default). */
typedef enum {
    AUD_OVERFLOW_DROP_OLDEST = 0,
    AUD_OVERFLOW_REJECT,
    AUD_OVERFLOW_COUNT
} aud_overflow_policy_t;

/* Event priority carried by aud_evt_t (design.md §4 gives no rank for audio
 * events; values are symbolic and order is declaration order). */
typedef enum {
    AUD_PRIO_UNKNOWN = 0,
    AUD_PRIO_LOW,
    AUD_PRIO_NORMAL,
    AUD_PRIO_HIGH,
    AUD_PRIO_COUNT
} aud_prio_t;

/* ---------- Gain map (WP-S3-AUD-02) ---------- */

/* Control-side gain gear id. The real gear list belongs to the sourced map
 * table (UNK-AUD-05); only the "unset" sentinel is fixed here. */
typedef uint32_t aud_gain_tier_t;
#define AUD_GAIN_TIER_UNKNOWN UINT32_MAX

/* Opaque codec step handed to ops->set_gain_step(); the register encoding is
 * codec-specific (UNK-AUD-05) and never decoded in this slice. */
typedef uint32_t aud_codec_step_t;
#define AUD_CODEC_STEP_UNKNOWN UINT32_MAX

/* Outcome of one gain lookup. */
typedef enum {
    AUD_GAIN_APPLY_UNCONFIGURED = 0, /* table empty: UNK-AUD-05 still open */
    AUD_GAIN_APPLY_OK,               /* tier resolved without clamping */
    AUD_GAIN_APPLY_CLAMPED,          /* tier outside table range: clamped to edge */
    AUD_GAIN_APPLY_COUNT
} aud_gain_apply_t;

/* One gain-map row. `codec` marks which codec example the row assumes (ADR-06
 * requires every row to name its codec assumption); `source` is the mandatory
 * provenance column (datasheet page / UNK id). Both must be non-empty. */
typedef struct {
    aud_gain_tier_t tier;
    aud_codec_step_t codec_step;
    const char *codec;
    const char *source;
} aud_gain_entry_t;

typedef struct {
    const aud_gain_entry_t *entries;
    size_t count;
} aud_gain_tbl_t;

/* Built-in table lives in gain_map_tbl.c; empty until UNK-AUD-05 is sourced. */
extern const aud_gain_entry_t *const aud_gain_default_entries;
extern const size_t aud_gain_default_count;

typedef struct {
    aud_gain_apply_t outcome;
    aud_codec_step_t codec_step;
    aud_gain_tier_t applied_tier;
} aud_gain_result_t;

/* Gain map instance (single-threaded control use). `tbl` is borrowed and must
 * outlive the map; NULL selects the built-in default table. */
typedef struct {
    const aud_gain_tbl_t *tbl;
    evt_log_t *log;
    uint64_t lookups;
    uint64_t clamped;
    uint64_t not_configured;
} aud_gain_map_t;

/* `tbl == NULL` = built-in default table.
 *   AUD_OK                 table has >= 1 well-formed row
 *   AUD_ERR_NOT_CONFIGURED table is empty (UNK-AUD-05 not sourced yet)
 *   AUD_ERR_INVALID_ARG    malformed row: UNKNOWN tier/step, empty codec or
 *                          source column, or tiers not strictly ascending */
aud_status_t aud_gain_tbl_valid(const aud_gain_tbl_t *tbl);

/* Bind-time validation: malformed tables are rejected and leave *map
 * unchanged; an empty table is accepted (the not-configured state) and NULL
 * selects the built-in default. */
aud_status_t aud_gain_map_init(aud_gain_map_t *map, const aud_gain_tbl_t *tbl, evt_log_t *log);

/* Injection seam: bind a sourced table to an existing map (NULL restores the
 * built-in default). Same validation rules as init; on error the previous
 * binding is kept. */
aud_status_t aud_gain_map_bind(aud_gain_map_t *map, const aud_gain_tbl_t *tbl);

/* Looks up `tier` and returns the mapped codec step.
 *   AUD_ERR_INVALID_ARG    NULL map/out, or tier == AUD_GAIN_TIER_UNKNOWN
 *   AUD_ERR_NOT_CONFIGURED empty table -> outcome UNCONFIGURED, step UNKNOWN
 *   AUD_OK                 floor lookup: greatest row with row.tier <= tier;
 *                          a tier below the first or above the last row is
 *                          clamped to that boundary row and counted as
 *                          AUD_GAIN_APPLY_CLAMPED (design.md §4 failure table) */
aud_status_t aud_gain_map_lookup(aud_gain_map_t *map, aud_gain_tier_t tier,
                                 aud_gain_result_t *out);

/* ---------- Events (WP-S3-AUD-01) ---------- */

/* Recording state machine states (design.md §4.1):
 * IDLE -> READY(muted) -> RECORDING -> STOPPING -> READY; ERROR reachable. */
typedef enum {
    AUD_STATE_IDLE = 0, /* closed: codec not open */
    AUD_STATE_READY,    /* open, muted gate applied at open */
    AUD_STATE_RECORDING,
    AUD_STATE_STOPPING, /* stream stopped, ring draining before READY */
    AUD_STATE_ERROR,    /* closed: last transaction failed */
    AUD_STATE_COUNT
} aud_state_t;

typedef enum {
    AUD_EVT_KIND_NONE = 0,
    AUD_EVT_KIND_STATE,  /* state changed */
    AUD_EVT_KIND_MUTE,   /* mute gate changed */
    AUD_EVT_KIND_CLOSED, /* open/closed transition */
    AUD_EVT_KIND_ERROR,  /* entered (or stayed in) ERROR */
    AUD_EVT_KIND_COUNT
} aud_evt_kind_t;

/* Event published to the observer (REQ-AUD-08 observability). `state`, `muted`
 * and `closed` are the snapshot after the reported change; `closed` is derived
 * from state (IDLE and ERROR are closed). */
typedef struct {
    aud_evt_kind_t kind;
    aud_state_t state;
    bool muted;
    bool closed;
    aud_prio_t priority;
    fault_code_t fault;
    uint32_t arg; /* kind-specific detail, 0 when unused */
} aud_evt_t;

/* Opaque codec/stream parameters supplied by the caller. Sample rate, bit
 * depth, channels (UNK-AUD-06) and I2S/MCLK details (UNK-AUD-07) are
 * deliberately not modelled as fields; the real driver adapter interprets
 * `params`, this slice only requires it to be present. */
typedef struct {
    const void *params;
    size_t params_size;
} aud_codec_cfg_t;

/* ---------- SPSC ring buffer (WP-S3-AUD-03) ---------- */

typedef struct {
    uint64_t pushes;   /* stored elements (including drop-oldest evictions) */
    uint64_t pops;     /* elements returned by pop */
    uint64_t overflow; /* push attempts that hit a full ring and dropped something */
    uint64_t evicted;  /* drop-oldest evictions (subset of overflow) */
    uint64_t underflow; /* pop attempts on an empty ring */
    uint64_t wraps;    /* producer slot-index wrap-arounds */
    size_t depth;      /* approximate elements present at snapshot time */
    size_t capacity;
    aud_overflow_policy_t policy;
} aud_ring_stats_t;

/* push is ISR-callable and must never fall back to a libatomic lock: the ring's
 * shared counters are 32/64-bit, so require them lock-free (same contract as
 * imu_types.h / mono_clock.c). */
_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2 && ATOMIC_LONG_LOCK_FREE == 2 &&
                   ATOMIC_INT_LOCK_FREE == 2,
               "AUD requires lock-free 32-bit and 64-bit atomics");

/* Single-producer/single-consumer ring (design.md §4.4, REQ-AUD-06).
 * Storage, element size and capacity are caller-supplied (P-AUD-02); no
 * capacity default exists here. push/pop allocate nothing, lock nothing and
 * never block (push is ISR-callable). See aud_ring.c for the concurrency
 * model and memory orders. */
typedef struct {
    unsigned char *slots;
    size_t elem_size;
    size_t capacity;
    aud_overflow_policy_t policy;
    _Atomic uint64_t head;      /* producer-published count; release on publish */
    _Atomic uint64_t tail;      /* (consumer claim count << 1) | busy bit (bit 0) */
    _Atomic uint64_t pushes;
    _Atomic uint64_t pops;
    _Atomic uint64_t overflow;
    _Atomic uint64_t evicted;
    _Atomic uint64_t underflow;
    _Atomic uint64_t wraps;
} aud_ring_t;

aud_status_t aud_ring_init(aud_ring_t *ring, void *storage, size_t elem_size,
                           size_t capacity, aud_overflow_policy_t policy);

/* Producer side. AUD_OK when stored; AUD_ERR_FULL when the new element was
 * dropped (REJECT policy, or DROP_OLDEST while the consumer holds the oldest
 * slot); AUD_ERR_INVALID_ARG on bad ring/elem. */
aud_status_t aud_ring_push(aud_ring_t *ring, const void *elem);

/* Consumer side. AUD_OK with the oldest element copied to elem_out;
 * AUD_ERR_EMPTY (underflow counted); AUD_ERR_BUSY if pop is re-entered while
 * this single consumer still holds the busy claim. */
aud_status_t aud_ring_pop(aud_ring_t *ring, void *elem_out);

/* Approximate element count (reads head and tail separately). */
size_t aud_ring_count(const aud_ring_t *ring);
aud_ring_stats_t aud_ring_stats(const aud_ring_t *ring);
const char *aud_overflow_policy_name(aud_overflow_policy_t policy);

/* ---------- Shared log ids / injection points (WP-S3-AUD-01) ---------- */

/* evt_log event ids emitted with EVT_MOD_AUD. arg encoding:
 *   STATE:  arg0 = new state, arg1 = fault code (0 = none)
 *   MUTE:   arg0 = muted (0/1), arg1 = fault code
 *   CLOSED: arg0 = closed (0/1), arg1 = fault code
 *   ERROR:  arg0 = state, arg1 = fault code
 *   HAL_RETRY: arg0 = aud_hal_op_t, arg1 = attempt index that failed (1-based)
 *   GAIN_CLAMP: arg0 = requested tier, arg1 = applied tier
 *   GAIN_UNCONFIGURED: arg0 = requested tier, arg1 = AUD_GAIN_TIER_UNKNOWN */
typedef enum {
    AUD_EVT_ID_STATE = 1,
    AUD_EVT_ID_MUTE = 2,
    AUD_EVT_ID_CLOSED = 3,
    AUD_EVT_ID_ERROR = 4,
    AUD_EVT_ID_HAL_RETRY = 5,
    AUD_EVT_ID_GAIN_CLAMP = 6,
    AUD_EVT_ID_GAIN_UNCONFIGURED = 7
} aud_log_event_t;

/* Fault-injection point names registered by aud_sm_init() (REQ-SYS-05). */
#define AUD_INJECT_OPEN "aud.open"
#define AUD_INJECT_CLOSE "aud.close"
#define AUD_INJECT_MUTE "aud.set_mute"
#define AUD_INJECT_GAIN "aud.set_gain"
#define AUD_INJECT_START "aud.start"
#define AUD_INJECT_STOP "aud.stop"

/* HAL operations; the enum doubles as the per-op index in mock counters and
 * in the state machine's injection-point table (order is fixed). */
typedef enum {
    AUD_HAL_OP_OPEN = 0,
    AUD_HAL_OP_CLOSE,
    AUD_HAL_OP_SET_MUTE,
    AUD_HAL_OP_SET_GAIN,
    AUD_HAL_OP_START,
    AUD_HAL_OP_STOP,
    AUD_HAL_OP_COUNT
} aud_hal_op_t;

#endif
