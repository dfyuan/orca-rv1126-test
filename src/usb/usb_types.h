#ifndef USB_TYPES_H
#define USB_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/evt_log.h"
#include "../common/power_evt.h"

/* Provenance for this slice (design.md §8, ADR-10, handoff.md WP-S3-USB-01..03):
 *   P-USB-01  function combination = device generic combination placeholder
 *             (assumption A-USB-01); UVC/MSC features are not implemented.
 *   P-USB-02  VBUS debounce window is a configuration item. Its value is
 *             unsourced (UNK-USB-06), so no number is embedded here; the state
 *             machine refuses to confirm an edge until the caller supplies one.
 *   P-USB-03  descriptor structure template: every descriptor value is a
 *             symbolic slot (UNKNOWN / caller-supplied / OUT). No VID, PID,
 *             length, string or current value is defined in this slice.
 *   UNK-USB-04 endpoint/bandwidth budget unsourced -> caller-supplied ceiling.
 *   UNK-USB-05 UVC/MSC descriptors and strings unsourced -> slots stay UNKNOWN.
 *   UNK-USB-06 power-switch timing and VBUS detection circuit unsourced ->
 *              USB-05 is NOT_RUN and no switching exists in this slice.
 *
 * Authority boundary (REQ-SHR-08 / SR-08): USB only detects VBUS edges and
 * reports presence to BAT. Charging and power-path decisions belong to BAT
 * alone. Nothing under src/usb exposes a switch, current-limit or rail API. */

/* ---------- VBUS samples and the one-way report to BAT (WP-S3-USB-01/03) ---------- */

typedef enum {
    USB_TYPE_HINT_UNKNOWN = 0, /* UNK-USB-06: charger type signalling unsourced */
    USB_TYPE_HINT_COUNT
} usb_type_hint_t;

typedef struct {
    bool present;   /* VBUS level sample: true = powered */
    uint64_t ts_ns; /* caller monotonic timestamp of the sample */
    usb_type_hint_t type_hint;
} usb_vbus_evt_t;

/* Report payload sent one way to BAT (design.md §8.1: bat_power_evt_t{source=
 * USB, present, type_hint}). Alias of the shared common contract in
 * src/common/power_evt.h (ADR-15 / CR-W2-01 / FU-W2-01); source is USB by
 * construction of this port and USB fills it at report time. */
typedef power_evt_t usb_power_report_t;
typedef power_evt_sink_fn_t usb_power_report_fn_t;

/* The only operation USB holds against BAT: a one-way report. The SR-08
 * assertion in usb_power_if.c breaks if any other member is added here. */
typedef power_evt_sink_ops_t usb_power_sink_ops_t;

typedef struct {
    const usb_power_sink_ops_t *ops;
    void *ctx;
    bool bound;
    uint64_t reports;
    uint64_t accepted;
    uint64_t rejected;         /* sink returned non-OK */
    uint64_t dropped_unbound;  /* report attempted with no sink bound */
    uint64_t rejected_rebinds; /* second, different binding blocked (SR-08) */
} usb_power_if_t;

/* Clears the port to the unbound state. */
common_status_t usb_power_if_init(usb_power_if_t *port);
/* Binds the one BAT sink. Re-binding the same (ops, ctx) pair is idempotent;
 * any different second binding is refused with COMMON_ERR_BLOCKED and counted
 * in rejected_rebinds (SR-08 single-writer). */
common_status_t usb_power_if_bind(usb_power_if_t *port, const usb_power_sink_ops_t *ops, void *ctx);
bool usb_power_if_is_bound(const usb_power_if_t *port);
/* Forwards one report to the bound sink. Returns COMMON_ERR_NOT_CONFIGURED
 * (and counts dropped_unbound) when no sink is bound, so the caller keeps the
 * report pending. Never inspects or alters anything on the BAT side. */
common_status_t usb_power_if_report(usb_power_if_t *port, const usb_power_report_t *report);

/* ---------- VBUS attach/detach state machine (WP-S3-USB-01) ---------- */

#define USB_VBUS_DEBOUNCE_NS_UNSET UINT64_MAX /* P-USB-02 */

typedef struct {
    bool debounce_known;   /* false until a sourced window is supplied */
    uint64_t debounce_ns;  /* USB_VBUS_DEBOUNCE_NS_UNSET while debounce_known is false */
} usb_vbus_config_t;

typedef enum {
    USB_VBUS_STATE_DETACHED = 0,         /* stable, no VBUS */
    USB_VBUS_STATE_DEBOUNCE,             /* candidate level inside its window */
    USB_VBUS_STATE_ATTACHED_REPORTED,    /* stable VBUS, attach reported to BAT */
    USB_VBUS_STATE_COUNT
} usb_vbus_state_t;

/* Module-local evt_log event ids (EVT_MOD_USB). Argument encoding:
 *   DEBOUNCE_START / NOT_CONFIGURED: a0 = candidate present, a1 = type hint / 0
 *   DEBOUNCE_CANCEL:                 a0 = cancelled candidate present, a1 = 0
 *   BOUNCE_DROPPED:                  a0 = candidate present, a1 = bounces in window
 *   ATTACH_CONFIRMED:                a0 = type hint, a1 = bounces in window
 *   DETACH_CONFIRMED:                a0 = 0, a1 = bounces in window
 *   REPORT_ACCEPTED / REPORT_FAILED: a0 = present, a1 = attempts for this report
 *   STALE_SAMPLE:                    a0 = state, a1 = 0 (post) / 1 (tick)
 *   INVALID_EVENT:                   a0 = state, a1 = (present << 8) | type hint */
typedef enum {
    USB_EVT_ID_DEBOUNCE_START = 1,
    USB_EVT_ID_DEBOUNCE_CANCEL = 2,
    USB_EVT_ID_BOUNCE_DROPPED = 3,
    USB_EVT_ID_ATTACH_CONFIRMED = 4,
    USB_EVT_ID_DETACH_CONFIRMED = 5,
    USB_EVT_ID_REPORT_ACCEPTED = 6,
    USB_EVT_ID_REPORT_FAILED = 7,
    USB_EVT_ID_NOT_CONFIGURED = 8,
    USB_EVT_ID_STALE_SAMPLE = 9,
    USB_EVT_ID_INVALID_EVENT = 10
} usb_log_event_t;

typedef struct {
    uint64_t samples;
    uint64_t edges;            /* level changes away from the stable state */
    uint64_t bounces;          /* candidate repeats inside the debounce window */
    uint64_t debounce_cancels; /* edge returned to the stable level inside the window */
    uint64_t attaches;
    uint64_t detaches;
    uint64_t report_attempts;  /* includes pending retries */
    uint64_t reports_accepted;
    uint64_t reports_failed;
    uint64_t not_configured;   /* edge seen while the debounce window is unsourced */
    uint64_t stale_samples;    /* non-monotonic timestamps rejected */
    uint64_t invalid_samples;  /* malformed events rejected */
} usb_vbus_sm_stats_t;

typedef struct {
    usb_power_if_t *power; /* one-way report port (WP-S3-USB-03) */
    evt_log_t *log;        /* optional structured log */
    usb_vbus_config_t cfg;
    usb_vbus_state_t state;
    bool candidate_present;
    usb_type_hint_t candidate_hint;
    uint64_t candidate_since_ns;
    uint32_t window_bounces;  /* bounces counted in the current debounce window */
    uint64_t last_ts_ns;
    bool last_ts_valid;
    bool report_pending;      /* last confirmed presence not yet accepted by BAT */
    bool pending_present;
    usb_type_hint_t pending_hint;
    uint32_t report_attempts; /* attempts for the current confirmed report */
    usb_vbus_sm_stats_t stats;
} usb_vbus_sm_t;

const char *usb_vbus_state_name(usb_vbus_state_t state);

/* A known window must be non-zero and not UNSET; an unknown window must be
 * UNSET. COMMON_OK also when debounce_known is false (the unconfigured state
 * is legal, it just never confirms an edge). */
common_status_t usb_vbus_config_validate(const usb_vbus_config_t *cfg);

common_status_t usb_vbus_sm_init(usb_vbus_sm_t *sm, usb_power_if_t *power,
                                 const usb_vbus_config_t *cfg, evt_log_t *log);

/* Consumes one VBUS level sample (jitter/bounce sequences are just sample
 * streams). A monotonically later timestamp is required, so time is entirely
 * injected. Behaviour:
 *  - a stable-level sample is a no-op; an edge enters DEBOUNCE;
 *  - inside DEBOUNCE, a return to the stable level cancels the debounce and a
 *    repeat of the candidate counts as a dropped bounce;
 *  - once the window has elapsed the candidate confirms (at this sample's
 *    timestamp, before the sample itself is interpreted), the transition is
 *    logged and the presence is reported one way to BAT;
 *  - a rejected report stays pending (single coalescing slot; latest confirmed
 *    presence wins) and is retried by the next post() or tick().
 * Returns COMMON_OK when the sample is consumed without a failed report
 * delivery; COMMON_ERR_NOT_CONFIGURED when an edge arrives with no window
 * configured (state unchanged, never guessed); COMMON_ERR_INVALID_ARG for
 * NULL/invalid fields or a non-monotonic timestamp; otherwise the failed
 * report's status after the state has already confirmed. */
common_status_t usb_vbus_sm_post(usb_vbus_sm_t *sm, const usb_vbus_evt_t *evt);

/* Timer tick: retries a pending report and confirms a debounce whose window
 * has elapsed. The tick period itself is a platform choice and is not defined
 * here (UNK-USB-06). */
common_status_t usb_vbus_sm_tick(usb_vbus_sm_t *sm, uint64_t ts_ns);

/* NULL returns USB_VBUS_STATE_COUNT. */
usb_vbus_state_t usb_vbus_sm_state(const usb_vbus_sm_t *sm);
bool usb_vbus_sm_report_pending(const usb_vbus_sm_t *sm);

/* ---------- Descriptor template and validator (WP-S3-USB-02, P-USB-03) ---------- */

typedef enum {
    USB_DESC_VAL_UNKNOWN = 0, /* no sourced value yet (UNK-USB-04/05) */
    USB_DESC_VAL_SOURCED,     /* caller supplied a value */
    USB_DESC_VAL_OUT,         /* PoC out of scope (USB-09/10: VID/PID/serial) */
    USB_DESC_VAL_COUNT
} usb_desc_val_state_t;

typedef struct {
    usb_desc_val_state_t state;
    uint32_t value; /* read only when state == USB_DESC_VAL_SOURCED */
} usb_desc_field_t;

usb_desc_field_t usb_desc_field_unknown(void);
usb_desc_field_t usb_desc_field_sourced(uint32_t value);
usb_desc_field_t usb_desc_field_out(void);

typedef enum {
    USB_DESC_KIND_DEVICE = 0,
    USB_DESC_KIND_CONFIGURATION,
    USB_DESC_KIND_INTERFACE,
    USB_DESC_KIND_ENDPOINT,
    USB_DESC_KIND_SET,
    USB_DESC_KIND_COUNT
} usb_desc_kind_t;

/* Field slots follow the device generic-combination structure (P-USB-01).
 * Every slot is symbolic: no descriptor length, class, string, VID/PID or
 * power value exists here. */
typedef struct {
    usb_desc_field_t length;         /* descriptor body length (bLength) */
    usb_desc_field_t type;           /* descriptor type code */
    usb_desc_field_t bcd_usb;
    usb_desc_field_t device_class;   /* generic combination = P-USB-01 slot */
    usb_desc_field_t device_subclass;
    usb_desc_field_t device_protocol;
    usb_desc_field_t max_packet_size0;
    usb_desc_field_t id_vendor;      /* OUT: USB-09 production identity */
    usb_desc_field_t id_product;     /* OUT */
    usb_desc_field_t bcd_device;
    usb_desc_field_t i_manufacturer; /* string indices only; strings UNK-USB-05 */
    usb_desc_field_t i_product;
    usb_desc_field_t i_serial;       /* OUT: USB-09/10 */
    usb_desc_field_t num_configurations;
} usb_device_desc_t;

typedef struct {
    usb_desc_field_t length;
    usb_desc_field_t type;
    usb_desc_field_t total_length; /* config + interfaces + endpoints lengths */
    usb_desc_field_t num_interfaces;
    usb_desc_field_t config_value;
    usb_desc_field_t i_configuration;
    usb_desc_field_t attributes;
    usb_desc_field_t max_power; /* bus power draw: unsourced, never a literal */
} usb_config_desc_t;

typedef struct {
    usb_desc_field_t length;
    usb_desc_field_t type;
    usb_desc_field_t interface_number;
    usb_desc_field_t alternate_setting;
    usb_desc_field_t num_endpoints;
    usb_desc_field_t interface_class;
    usb_desc_field_t interface_subclass;
    usb_desc_field_t interface_protocol;
    usb_desc_field_t i_interface;
} usb_interface_desc_t;

typedef struct {
    usb_desc_field_t length;
    usb_desc_field_t type;
    usb_desc_field_t b_endpoint_address; /* uniqueness key, compared as-is */
    usb_desc_field_t bm_attributes;
    usb_desc_field_t w_max_packet_size;
    usb_desc_field_t b_interval; /* timing unsourced */
} usb_endpoint_desc_t;

#define USB_ENDPOINT_BUDGET_UNSET UINT32_MAX /* UNK-USB-04 */

typedef struct {
    usb_device_desc_t device; /* exactly one (P-USB-01) */
    usb_config_desc_t config; /* exactly one (P-USB-01) */
    const usb_interface_desc_t *interfaces; /* caller storage */
    size_t interface_count;
    const usb_endpoint_desc_t *endpoints; /* caller storage */
    size_t endpoint_count;
    /* UNK-USB-04: ceiling supplied by the caller; UNSET = not configured and
     * the budget is not enforced (no value is assumed). */
    uint32_t endpoint_budget;
} usb_desc_set_t;

typedef enum {
    USB_DESC_ERR_NONE = 0,
    USB_DESC_ERR_NULL_ARG,
    USB_DESC_ERR_FIELD_UNKNOWN,       /* required field has no sourced value yet */
    USB_DESC_ERR_OUT_OF_SCOPE,        /* OUT field (VID/PID/serial) carries a value */
    USB_DESC_ERR_ENUM_RANGE,          /* field state or set shape out of range */
    USB_DESC_ERR_LENGTH_INCONSISTENT, /* total_length != config + interfaces + endpoints */
    USB_DESC_ERR_COUNT_INCONSISTENT,  /* num_configurations / num_interfaces mismatch */
    USB_DESC_ERR_ENDPOINT_DUP,        /* endpoint address used twice */
    USB_DESC_ERR_ENDPOINT_BUDGET,     /* endpoint_count exceeds the configured ceiling */
    USB_DESC_ERR_COUNT
} usb_desc_err_t;

typedef struct {
    usb_desc_err_t err;
    usb_desc_kind_t kind; /* descriptor the error is attributed to */
    size_t index;         /* array index for INTERFACE/ENDPOINT, else 0 */
} usb_desc_result_t;

const char *usb_desc_err_name(usb_desc_err_t err);
const char *usb_desc_kind_name(usb_desc_kind_t kind);

/* Pure structural validator; allocates nothing and never writes to `set`.
 * Check order: argument shape, required/OUT fields (device, config, then each
 * interface and endpoint in order), endpoint budget, then consistency
 * (num_configurations, num_interfaces, total length, endpoint uniqueness).
 * Returns:
 *   COMMON_OK                      structure complete and consistent
 *   COMMON_ERR_NOT_CONFIGURED      a required field is still UNKNOWN
 *   COMMON_ERR_FULL                endpoint budget exceeded
 *   COMMON_ERR_INVALID_ARG         otherwise (NULL, OUT value set, bad state,
 *                                  inconsistent length/count, duplicate endpoint)
 * `result` (optional) receives the precise cause; on COMMON_OK it is NONE. */
common_status_t usb_desc_validate(const usb_desc_set_t *set, usb_desc_result_t *result);

/* P-USB-03 table: device generic-combination placeholder (P-USB-01). All field
 * slots are UNKNOWN except the OUT identity fields; there are no interfaces,
 * no endpoints and no endpoint budget (UNK-USB-04/05). It is structure only,
 * not an enumeration target. */
const usb_desc_set_t *usb_desc_tbl_template(void);

#endif
