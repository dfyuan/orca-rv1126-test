#ifndef POWER_EVT_H
#define POWER_EVT_H

#include <stdbool.h>
#include <stdint.h>

#include "common_types.h"

/* Shared power-event contract between the USB detector and the BAT decision
 * side (design.md §8.1/§12 G-W2-1, ADR-15, P-USB-04, CR-W2-01, FU-W2-01).
 *
 * Authority (REQ-SHR-08 / SR-08): BAT is the sole owner of charging, power-path
 * and type decisions, so the semantic authority for this event is the BAT entry
 * point bat_post_power_evt() (src/battery/bat_types.h). USB only emits a
 * one-way report through usb_power_if and carries no decision field.
 *
 * Both modules share this single definition: USB aliases usb_power_report_t and
 * usb_power_sink_ops_t to the types below, and BAT aliases bat_power_evt_t and
 * bat_power_src_t to them. Fields stay one-to-one; neither side may extend the
 * payload unilaterally. Contract changes go through the CR queue (ADR-12/15).
 *
 * type_hint is opaque to this contract: BAT records it and never trusts it. The
 * USB-side meaning lives in usb_type_hint_t (src/usb/usb_types.h). */

typedef enum {
    POWER_EVT_SRC_UNKNOWN = 0,
    POWER_EVT_SRC_USB,
    POWER_EVT_SRC_COUNT
} power_evt_source_t;

typedef struct {
    power_evt_source_t source; /* reporting module (USB for the USB port) */
    bool present;              /* reporter's debounced observation */
    uint32_t type_hint;        /* opaque reporter hint; recorded, never trusted */
} power_evt_t;

/* Sink contract: the decision side installs one implementation. ctx is the
 * sink owner's state; the event is valid only during the call. */
typedef common_status_t (*power_evt_sink_fn_t)(void *ctx, const power_evt_t *evt);

typedef struct {
    power_evt_sink_fn_t report;
} power_evt_sink_ops_t;

#endif
