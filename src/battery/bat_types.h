#ifndef BAT_TYPES_H
#define BAT_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/evt_log.h"
#include "../common/mono_clock.h"
#include "../common/power_evt.h"

/* Battery management slice (WP-S3-BAT-01..04, design.md §9, ADR-11).
 *
 * Placeholder provenance:
 *   UNK-BAT-04 charger IC and current-limit mapping values: not modelled here;
 *              only the gpio-charger status lines are read (A-BAT-01).
 *   UNK-BAT-05 gauge selection and raw->percent conversion curve: the curve is
 *              injected by the caller; absent/empty => BAT_GAUGE_UNCONFIGURED.
 *   UNK-BAT-06 thermal and low-battery thresholds and debounce counts: every
 *              threshold and debounce count is injected; nothing is defaulted.
 *   UNK-BAT-07 battery specification and thermistor placement: unsourced.
 *   P-BAT-03   shutdown-step timeout: caller config; unset => unconfigured.
 *   P-BAT-04   charger sampling period: owned by the caller's scheduler; this
 *              slice has no poll timer and embeds no period.
 *
 * No hardware value (I2C address, register, coefficient, delay, threshold,
 * debounce count, period) appears in this module. An unsourced input leaves the
 * affected state machine in UNKNOWN/UNCONFIGURED/NO_DATA and publishes no guess.
 *
 * Authority (REQ-SHR-08/09/10, SR-08/09/10): BAT is the only decision owner for
 * external-power/charging state, thermal level, low-battery action and the
 * shutdown order. USB reports presence through bat_post_power_evt() and never
 * decides; consumers subscribe to bat_evt_pub events and set no thresholds.
 */

/* Percentage scale bound from the design (§9.1: 0..100 conversion table). It is
 * a domain scale, not a hardware value. Unavailable percent uses the sentinel. */
#define BAT_PERCENT_MAX 100u
#define BAT_PERCENT_UNKNOWN UINT32_MAX

/* P-BAT-03 sentinel: a known timeout must differ from it (watchdog convention). */
#define BAT_SHUTDOWN_TIMEOUT_UNSET ((uint64_t)0)

typedef enum {
    BAT_OK = 0,
    BAT_ERR_INVALID_ARG,
    BAT_ERR_NOT_CONFIGURED, /* required table/threshold/timeout unsourced */
    BAT_ERR_GAUGE,          /* gauge NACK or implausible sample (BAT-10) */
    BAT_ERR_CHARGER,        /* charger status read failed */
    BAT_ERR_SENSOR,         /* temperature reading missing/invalid */
    BAT_ERR_ILLEGAL_STATUS, /* charger status bit combination illegal */
    BAT_ERR_UNKNOWN_EVENT,  /* reporting source outside the defined enum */
    BAT_ERR_BLOCKED,        /* shutdown step still pending */
    BAT_ERR_TIMEOUT,        /* P-BAT-03 timeout elapsed, step recorded+continued */
    BAT_ERR_FULL,
    BAT_ERR_COUNT
} bat_status_t;

/* Which caller-supplied table/config is still unsourced (observability only). */
typedef enum {
    BAT_CFG_CHG_DEBOUNCE = 1,
    BAT_CFG_GAUGE_CURVE,
    BAT_CFG_THERMAL_THRESHOLDS,
    BAT_CFG_LOWBAT_THRESHOLDS,
    BAT_CFG_SHUTDOWN_TIMEOUT,
    BAT_CFG_COUNT
} bat_cfg_source_t;

/* Module-local evt_log event ids (EVT_MOD_BAT). Argument encodings:
 *   BAT_LOG_CHG_STATE      arg0 = (power_state << 8) | charger_state, arg1 = flags
 *   BAT_LOG_CHG_ILLEGAL    arg0 = (present << 1) | 1, arg1 = 0
 *   BAT_LOG_GAUGE_STATE    arg0 = gauge_state, arg1 = percent or BAT_PERCENT_UNKNOWN
 *   BAT_LOG_THERMAL_LEVEL  arg0 = thermal_level, arg1 = 0
 *   BAT_LOG_LOWBAT_LEVEL   arg0 = lowbat_level, arg1 = percent or BAT_PERCENT_UNKNOWN
 *   BAT_LOG_SHUTDOWN_STEP  arg0 = step, arg1 = step result
 *   BAT_LOG_POWER_INPUT    arg0 = (source << 8) | present, arg1 = type_hint
 *   BAT_LOG_UNKNOWN_INPUT  arg0 = raw source value, arg1 = type_hint
 *   BAT_LOG_HAL_FAULT      arg0 = error counter value, arg1 = 0
 *   BAT_LOG_CFG_MISSING    arg0 = bat_cfg_source_t, arg1 = 0
 */
typedef enum {
    BAT_LOG_CHG_STATE = 1,
    BAT_LOG_CHG_ILLEGAL = 2,
    BAT_LOG_GAUGE_STATE = 3,
    BAT_LOG_THERMAL_LEVEL = 4,
    BAT_LOG_LOWBAT_LEVEL = 5,
    BAT_LOG_SHUTDOWN_STEP = 6,
    BAT_LOG_POWER_INPUT = 7,
    BAT_LOG_UNKNOWN_INPUT = 8,
    BAT_LOG_HAL_FAULT = 9,
    BAT_LOG_CFG_MISSING = 10
} bat_log_event_t;

/* ---------- Event bus: single publisher, many readers (REQ-BAT-09) ---------- */

typedef enum {
    BAT_EVT_NONE = 0,
    BAT_EVT_POWER_STATE,  /* external power / charger state decision (SR-08) */
    BAT_EVT_GAUGE_STATE,  /* gauge state or trust change (BAT-10) */
    BAT_EVT_THERMAL_LEVEL,/* thermal level change (SR-10) */
    BAT_EVT_LOWBAT_LEVEL, /* low-battery level change (SR-09) */
    BAT_EVT_SHUTDOWN_STEP,/* shutdown sequence step result (SR-09) */
    BAT_EVT_COUNT
} bat_evt_kind_t;

/* Payload encodings (code/arg are kind-specific, see the kind list above):
 *   BAT_EVT_POWER_STATE   code = bat_power_state_t,
 *                         arg  = (bat_chg_state_t << 8) | flags,
 *                                flags bit0 = illegal charger status observed
 *   BAT_EVT_GAUGE_STATE   code = bat_gauge_state_t,
 *                         arg  = percent or BAT_PERCENT_UNKNOWN
 *   BAT_EVT_THERMAL_LEVEL code = bat_thermal_level_t, arg = 0
 *   BAT_EVT_LOWBAT_LEVEL  code = bat_lowbat_level_t,
 *                         arg  = percent or BAT_PERCENT_UNKNOWN
 *   BAT_EVT_SHUTDOWN_STEP code = bat_shutdown_step_t,
 *                         arg  = bat_shutdown_step_result_t
 * The event passed to a subscriber is valid only during the callback. */
typedef struct {
    bat_evt_kind_t kind;
    uint64_t ts_ns; /* mono_clock_ns() at publish; MONO_CLOCK_NS_UNSET if none */
    uint32_t seq;   /* monotonic publish counter of this bus, starts at 1 */
    uint32_t code;
    uint32_t arg;
} bat_evt_t;

typedef void (*bat_evt_sub_fn_t)(void *ctx, const bat_evt_t *evt);

typedef struct {
    bat_evt_sub_fn_t fn;
    void *ctx;
} bat_evt_sub_t;

typedef struct {
    bat_evt_sub_t *subs; /* caller storage; capacity is caller-owned (no default) */
    size_t capacity;
    size_t count;
    uint32_t next_seq;
    uint64_t published;
    uint64_t delivered;
} bat_evt_pub_t;

void bat_evt_pub_init(bat_evt_pub_t *pub, bat_evt_sub_t *storage, size_t capacity);

/* Registers one subscriber. BAT_ERR_FULL when the caller-sized array is used up. */
bat_status_t bat_evt_pub_subscribe(bat_evt_pub_t *pub, bat_evt_sub_fn_t fn, void *ctx);

/* The single publish entry (REQ-BAT-09). Only battery module sources call this;
 * other modules only subscribe. Stamps ts_ns/seq and delivers synchronously in
 * registration order. */
bat_status_t bat_evt_pub_publish(bat_evt_pub_t *pub, bat_evt_kind_t kind,
                                 uint32_t code, uint32_t arg);

/* ---------- External-power report from USB (SR-08 input, never a decision) --- */

/* Shared power-event contract: src/common/power_evt.h (ADR-15 / CR-W2-01 /
 * FU-W2-01). BAT is the semantic authority (bat_post_power_evt); USB only
 * reports one way. Field set stays one-to-one with the common type. */
typedef power_evt_source_t bat_power_src_t;
#define BAT_POWER_SRC_UNKNOWN POWER_EVT_SRC_UNKNOWN
#define BAT_POWER_SRC_USB POWER_EVT_SRC_USB
#define BAT_POWER_SRC_COUNT POWER_EVT_SRC_COUNT
typedef power_evt_t bat_power_evt_t;

/* ---------- Charger tracking state machine (bat_chg_sm.c, BAT-01) ---------- */

typedef enum {
    BAT_CHG_UNKNOWN = 0, /* no valid charger observation yet */
    BAT_CHG_NO_CHARGER,
    BAT_CHG_CHARGING,
    BAT_CHG_CHARGE_DONE,
    BAT_CHG_FAULT,
    BAT_CHG_COUNT
} bat_chg_state_t;

typedef enum {
    BAT_POWER_UNKNOWN = 0, /* undecided or conflicting inputs */
    BAT_POWER_ON_BATTERY,
    BAT_POWER_EXTERNAL,
    BAT_POWER_COUNT
} bat_power_state_t;

/* Raw status bits of the charger IC (gpio-charger shape, ADR-11 / A-BAT-01).
 * The IC decides current; firmware only reads and tracks. */
typedef struct {
    bool charger_present;
    bool charge_done;
    bool charge_fault;
} bat_charger_status_t;

typedef struct {
    /* Returns false on bus/read failure (NACK, timeout). */
    bool (*read)(void *ctx, bat_charger_status_t *out);
} bat_charger_ops_t;

typedef struct {
    /* UNK-BAT-06: 0 means unsourced; transitions then commit on first observation. */
    uint32_t debounce_samples;
} bat_chg_cfg_t;

typedef struct {
    uint64_t polls;
    uint64_t read_faults;
    uint64_t illegal_status;
    uint64_t state_changes;      /* committed state/status bundle changes */
    uint64_t power_changes;
    uint64_t power_events;       /* reports ingested (valid source) */
    uint64_t unknown_power_events;
    uint64_t conflicting_inputs; /* charger status and USB report disagree */
    uint64_t debounce_holds;
    uint64_t transitions_without_debounce;
} bat_chg_stats_t;

typedef struct {
    const bat_charger_ops_t *ops;
    void *ops_ctx;
    bat_evt_pub_t *pub;
    evt_log_t *log;
    uint32_t debounce_samples;
    bat_chg_state_t state;   /* committed charger state */
    bool state_valid;        /* false until the first committed observation */
    bool committed_present;  /* charger presence of the committed observation */
    bool committed_illegal;  /* committed observation was an illegal combination */
    bool pending_valid;
    bat_chg_state_t pending_state;
    bool pending_present;
    bool pending_illegal;
    uint32_t pending_count;
    /* The only defined reporting input is USB (explicitly not a decision). */
    bool input_reported;
    bool input_present;
    uint32_t last_type_hint;
    bat_power_state_t power;
    bat_chg_stats_t stats;
} bat_chg_sm_t;

bat_status_t bat_chg_sm_init(bat_chg_sm_t *sm, const bat_charger_ops_t *ops, void *ops_ctx,
                             bat_evt_pub_t *pub, evt_log_t *log, const bat_chg_cfg_t *cfg);

/* One charger sample (caller schedules at the P-BAT-04 period). A HAL read
 * failure holds the committed state and returns BAT_ERR_CHARGER. An illegal
 * status combination targets BAT_CHG_FAULT and returns BAT_ERR_ILLEGAL_STATUS. */
bat_status_t bat_chg_sm_poll(bat_chg_sm_t *sm);

/* SR-08: accepts a reporter event (USB), then re-derives the power decision.
 * Power is EXTERNAL/ON_BATTERY only when the committed charger observation and
 * the report agree (or no report has arrived); disagreement yields UNKNOWN. */
bat_status_t bat_post_power_evt(bat_chg_sm_t *sm, const bat_power_evt_t *evt);

/* Sink adapter for the one-way USB report port (ADR-15 / P-USB-04): ctx is the
 * bat_chg_sm_t that owns the power decision. The returned ops binds directly to
 * usb_power_if_bind() and forwards every report into bat_post_power_evt(). */
const power_evt_sink_ops_t *bat_power_sink_ops(void);

bat_chg_state_t bat_chg_sm_current_state(const bat_chg_sm_t *sm);
bat_power_state_t bat_chg_sm_current_power(const bat_chg_sm_t *sm);

/* ---------- Gauge conversion and sampling (bat_gauge.c, BAT-02) ---------- */

typedef struct {
    /* Returns false on NACK/bad data (BAT-10). No register or address is assumed. */
    bool (*read_raw)(void *ctx, uint32_t *raw_out);
} bat_gauge_ops_t;

typedef struct {
    uint32_t raw;
    uint8_t percent; /* 0..BAT_PERCENT_MAX */
} bat_gauge_point_t;

/* UNK-BAT-05: points are caller-supplied; NULL/empty => UNCONFIGURED. The raw
 * axis must be strictly ascending and defines the valid raw domain. */
typedef struct {
    const bat_gauge_point_t *points;
    size_t count;
} bat_gauge_curve_t;

typedef enum {
    BAT_GAUGE_UNCONFIGURED = 0, /* no conversion curve sourced (UNK-BAT-05) */
    BAT_GAUGE_NO_DATA,          /* curve configured, no successful sample yet */
    BAT_GAUGE_OK,
    BAT_GAUGE_DEGRADED,         /* sample failed; last value retained as untrusted */
    BAT_GAUGE_COUNT
} bat_gauge_state_t;

typedef struct {
    uint64_t samples;
    uint64_t ok_samples;
    uint64_t read_faults;
    uint64_t bad_raw; /* raw outside the calibrated domain (BAT-10) */
    uint64_t unconfigured_samples;
    uint64_t state_changes;
} bat_gauge_stats_t;

typedef struct {
    const bat_gauge_ops_t *ops;
    void *ops_ctx;
    bat_evt_pub_t *pub;
    evt_log_t *log;
    const bat_gauge_curve_t *curve;
    bool curve_configured;
    bat_gauge_state_t state;
    bool last_valid;
    uint8_t last_percent;
    uint64_t last_ts_ns;
    bat_gauge_stats_t stats;
} bat_gauge_t;

/* BAT_OK for a usable curve; BAT_ERR_NOT_CONFIGURED when absent/empty;
 * BAT_ERR_INVALID_ARG when malformed (non-ascending raw, percent > max). */
bat_status_t bat_gauge_curve_valid(const bat_gauge_curve_t *curve);

/* Piecewise-linear interpolation over the sourced curve. A raw outside the
 * curve domain is rejected with BAT_ERR_GAUGE (never clamped into a guess). */
bat_status_t bat_gauge_convert(const bat_gauge_curve_t *curve, uint32_t raw,
                               uint8_t *percent_out);

bat_status_t bat_gauge_init(bat_gauge_t *g, const bat_gauge_ops_t *ops, void *ops_ctx,
                            const bat_gauge_curve_t *curve, bat_evt_pub_t *pub, evt_log_t *log);

/* One gauge sample. Failure sets BAT_GAUGE_DEGRADED, keeps the last value as
 * untrusted and returns BAT_ERR_GAUGE (BAT-10). Empty curve returns
 * BAT_ERR_NOT_CONFIGURED without touching the bus. */
bat_status_t bat_gauge_sample(bat_gauge_t *g);

bat_gauge_state_t bat_gauge_current_state(const bat_gauge_t *g);

/* Returns true when a value was ever obtained; percent_out receives the last
 * value only then. trusted_out is false unless the current state is OK. */
bool bat_gauge_last_value(const bat_gauge_t *g, uint8_t *percent_out, bool *trusted_out);

/* Mock gauge (bat_gauge_mock.c). Raw is whatever the test sets; nack injects a
 * read failure. Out-of-range injection is a raw value outside the curve. */
typedef struct {
    uint32_t raw;
    bool nack;
    uint64_t read_calls;
} bat_gauge_mock_t;

void bat_gauge_mock_init(bat_gauge_mock_t *mock);
void bat_gauge_mock_set_raw(bat_gauge_mock_t *mock, uint32_t raw);
void bat_gauge_mock_set_nack(bat_gauge_mock_t *mock, bool nack);
const bat_gauge_ops_t *bat_gauge_mock_ops(void);
uint64_t bat_gauge_mock_read_calls(const bat_gauge_mock_t *mock);

/* ---------- Thermal level (bat_thermal.c, BAT-03) ---------- */

typedef enum {
    BAT_THERMAL_UNKNOWN = 0, /* no reading or no thresholds: cannot judge */
    BAT_THERMAL_NORMAL,
    BAT_THERMAL_WARN,
    BAT_THERMAL_CRITICAL,
    BAT_THERMAL_COUNT
} bat_thermal_level_t;

/* UNK-BAT-06: injected, never defaulted. Ordering assumption (to be confirmed
 * with the sourced table): a larger reading means a higher temperature in the
 * caller's unit, which must match the threshold unit. */
typedef struct {
    int32_t warn;
    int32_t critical;
    uint32_t debounce_samples; /* 0 = unsourced -> commit immediately */
} bat_thermal_thresholds_t;

typedef struct {
    uint64_t updates;
    uint64_t unconfigured;
    uint64_t missing_readings;
    uint64_t level_changes;
    uint64_t debounce_holds;
    uint64_t transitions_without_debounce;
} bat_thermal_stats_t;

typedef struct {
    const bat_thermal_thresholds_t *thresholds; /* NULL => unsourced */
    bat_evt_pub_t *pub;
    evt_log_t *log;
    bat_thermal_level_t level;
    bool pending_valid;
    bat_thermal_level_t pending_level;
    uint32_t pending_count;
    bat_thermal_stats_t stats;
} bat_thermal_t;

/* BAT_ERR_INVALID_ARG when thresholds are present but warn >= critical. */
bat_status_t bat_thermal_init(bat_thermal_t *t, const bat_thermal_thresholds_t *thresholds,
                              bat_evt_pub_t *pub, evt_log_t *log);

/* Evaluates one temperature reading. Empty thresholds return
 * BAT_ERR_NOT_CONFIGURED; a missing reading yields UNKNOWN (never NORMAL) and
 * returns BAT_ERR_SENSOR (design §9.5). UNKNOWN transitions are not debounced. */
bat_status_t bat_thermal_update(bat_thermal_t *t, bool reading_valid, int32_t reading);

bat_thermal_level_t bat_thermal_current_level(const bat_thermal_t *t);

/* ---------- Low-battery levels and shutdown order (bat_lowbat.c, BAT-03) ---- */

typedef enum {
    BAT_LOWBAT_UNKNOWN = 0, /* cannot judge: thresholds unsourced or no trusted percent */
    BAT_LOWBAT_OK,
    BAT_LOWBAT_WARN,     /* level 1: broadcast warning */
    BAT_LOWBAT_SHUTDOWN, /* level 2: forced, terminal */
    BAT_LOWBAT_COUNT
} bat_lowbat_level_t;

/* UNK-BAT-06: injected, never defaulted. shutdown_percent must be < warn_percent. */
typedef struct {
    uint8_t warn_percent;
    uint8_t shutdown_percent;
    uint32_t debounce_samples; /* 0 = unsourced -> commit immediately */
} bat_lowbat_thresholds_t;

/* REQ-BAT-05 / REQ-SHR-11 order; the enum order is the required sequence. */
typedef enum {
    BAT_SHUTDOWN_STEP_FLUSH_BUSINESS = 0, /* 1. flush business data */
    BAT_SHUTDOWN_STEP_WIFI_OFF,           /* 2. stop WiFi */
    BAT_SHUTDOWN_STEP_PERIPH_OFF,         /* 3. stop peripherals */
    BAT_SHUTDOWN_STEP_POWER_OFF,          /* 4. cut power */
    BAT_SHUTDOWN_STEP_COUNT
} bat_shutdown_step_t;

typedef enum {
    BAT_STEP_DONE = 0,
    BAT_STEP_TIMEOUT,               /* P-BAT-03 timeout elapsed: recorded, continued */
    BAT_STEP_ABANDONED_UNCONFIGURED,/* timeout unsourced: continued after one attempt */
    BAT_STEP_ABANDONED_NO_CLOCK,    /* no monotonic clock: cannot bound, continued */
    BAT_STEP_RESULT_COUNT
} bat_shutdown_step_result_t;

typedef struct {
    /* Runs or polls one shutdown step. Returns true when the step completed and
     * false while it is still pending; it must return (no unbounded blocking). */
    bool (*run)(void *ctx, bat_shutdown_step_t step);
} bat_shutdown_ops_t;

typedef struct {
    bool timeout_known;  /* P-BAT-03: false = unsourced */
    uint64_t timeout_ns; /* must be != BAT_SHUTDOWN_TIMEOUT_UNSET when known */
} bat_shutdown_cfg_t;

typedef struct {
    uint64_t started;
    uint64_t polls;
    uint64_t steps_done;
    uint64_t steps_timeout;
    uint64_t steps_abandoned_unconfigured;
    uint64_t steps_abandoned_no_clock;
    uint64_t finished;
} bat_shutdown_stats_t;

typedef struct {
    const bat_shutdown_ops_t *ops;
    void *ops_ctx;
    bat_evt_pub_t *pub;
    evt_log_t *log;
    bool timeout_known;
    uint64_t timeout_ns;
    bool active;
    bool done;
    bat_shutdown_step_t current;
    bool attempt_made;
    uint64_t step_started_ns;
    bat_shutdown_stats_t stats;
} bat_shutdown_seq_t;

/* BAT_ERR_INVALID_ARG for a NULL/invalid ops, or a config that is inconsistent
 * (known timeout == UNSET, unknown timeout != UNSET). An unsourced timeout is
 * accepted and recorded as unconfigured; a pending step is then abandoned after
 * one attempt so the sequence always reaches POWER_OFF (no hang). */
bat_status_t bat_shutdown_seq_init(bat_shutdown_seq_t *seq, const bat_shutdown_ops_t *ops,
                                   void *ops_ctx, bat_evt_pub_t *pub, evt_log_t *log,
                                   const bat_shutdown_cfg_t *cfg);

/* Idempotent; starts at FLUSH_BUSINESS. A finished sequence is not restarted. */
bat_status_t bat_shutdown_seq_start(bat_shutdown_seq_t *seq);

/* Advances at most one step attempt per call:
 *   BAT_OK              step completed or sequence inactive/done
 *   BAT_ERR_BLOCKED     step pending, timeout not reached
 *   BAT_ERR_TIMEOUT     P-BAT-03 timeout elapsed, step recorded and continued
 *   BAT_ERR_NOT_CONFIGURED  timeout/clock unsourced, step recorded and continued */
bat_status_t bat_shutdown_seq_poll(bat_shutdown_seq_t *seq);
bool bat_shutdown_seq_active(const bat_shutdown_seq_t *seq);
bool bat_shutdown_seq_done(const bat_shutdown_seq_t *seq);
bat_shutdown_step_t bat_shutdown_seq_current(const bat_shutdown_seq_t *seq);

typedef struct {
    uint64_t inputs;
    uint64_t unconfigured;
    uint64_t untrusted;         /* no trusted percent (BAT-10) */
    uint64_t level_changes;
    uint64_t debounce_holds;
    uint64_t transitions_without_debounce;
    uint64_t warns;             /* entries into WARN */
    uint64_t shutdowns;         /* entries into SHUTDOWN (at most one: latch) */
    uint64_t latch_holds;       /* SHUTDOWN kept against a lower target */
} bat_lowbat_stats_t;

typedef struct {
    const bat_lowbat_thresholds_t *thresholds; /* NULL => unsourced */
    bat_shutdown_seq_t *shutdown; /* optional; started on entering SHUTDOWN */
    bat_evt_pub_t *pub;
    evt_log_t *log;
    bat_lowbat_level_t level;
    bool shutdown_latched;
    bool pending_valid;
    bat_lowbat_level_t pending_level;
    uint32_t pending_count;
    bat_lowbat_stats_t stats;
} bat_lowbat_t;

/* BAT_ERR_INVALID_ARG when thresholds are present but out of range
 * (shutdown_percent >= warn_percent, or either above BAT_PERCENT_MAX). */
bat_status_t bat_lowbat_init(bat_lowbat_t *l, const bat_lowbat_thresholds_t *thresholds,
                             bat_shutdown_seq_t *shutdown, bat_evt_pub_t *pub, evt_log_t *log);

/* Evaluates one gauge result. Empty thresholds -> UNKNOWN + BAT_ERR_NOT_CONFIGURED;
 * untrusted percent -> UNKNOWN + BAT_ERR_GAUGE (BAT-10); percent above the scale
 * -> BAT_ERR_INVALID_ARG with no change. Entering SHUTDOWN latches (terminal)
 * and starts `shutdown` when attached. */
bat_status_t bat_lowbat_update(bat_lowbat_t *l, bool percent_valid, uint8_t percent);

bat_lowbat_level_t bat_lowbat_current_level(const bat_lowbat_t *l);

/* ---------- Charger and shutdown mocks (bat_hal_mock.c, BAT-04) ---------- */

typedef struct {
    bool present;
    bool charge_done;
    bool charge_fault;
    bool nack; /* read-failure injection */
    uint64_t read_calls;
} bat_charger_mock_t;

void bat_charger_mock_init(bat_charger_mock_t *mock);
/* jitter injection is a caller-driven status sequence across repeated polls. */
void bat_charger_mock_set_status(bat_charger_mock_t *mock, bool present, bool charge_done,
                                 bool charge_fault);
void bat_charger_mock_set_nack(bat_charger_mock_t *mock, bool nack);
const bat_charger_ops_t *bat_charger_mock_ops(void);

typedef struct {
    bat_shutdown_step_t step;
    bool completed;
} bat_shutdown_mock_rec_t;

typedef struct {
    bat_shutdown_mock_rec_t *hist; /* caller storage */
    size_t hist_cap;
    size_t hist_head;
    size_t hist_count;
    uint64_t calls;
    uint64_t dropped;
    bat_shutdown_step_t blocked_step;
    bool block_enabled;
} bat_shutdown_mock_t;

void bat_shutdown_mock_init(bat_shutdown_mock_t *mock, bat_shutdown_mock_rec_t *storage,
                            size_t cap);
/* Blocking injection: run() returns false for `step` while enabled. */
void bat_shutdown_mock_block_step(bat_shutdown_mock_t *mock, bat_shutdown_step_t step);
void bat_shutdown_mock_unblock(bat_shutdown_mock_t *mock);
const bat_shutdown_ops_t *bat_shutdown_mock_ops(void);
size_t bat_shutdown_mock_count(const bat_shutdown_mock_t *mock);
const bat_shutdown_mock_rec_t *bat_shutdown_mock_at(const bat_shutdown_mock_t *mock,
                                                    size_t index);

#endif
