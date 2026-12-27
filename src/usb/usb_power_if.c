#include "usb_types.h"

#include <stddef.h>
#include <string.h>

/* USB -> BAT power boundary (WP-S3-USB-03, REQ-SHR-08 / SR-08).
 *
 * Authority rule (design.md §8, ADR-10, hw-review.md R-4): USB only detects
 * VBUS edges and reports presence. Charging, current limiting and power-path
 * switching are BAT's single decision; USB-05 is NOT_RUN and no switching
 * timing exists in this slice (UNK-USB-06). This file implements exactly one
 * operation, the one-way report, and refuses a second writer.
 *
 * SR-08 double-writer prohibition is asserted at two levels:
 *   1. compile time: usb_power_sink_ops_t carries report as its only member
 *      and the payload carries source (fixed to USB) + presence + type hint
 *      only, so no second write path (switch, current limit, set-point) can be
 *      added unnoticed;
 *   2. run time: a port binds one sink once; a different second binding is
 *      rejected with COMMON_ERR_BLOCKED and counted.
 */

_Static_assert(offsetof(usb_power_sink_ops_t, report) == 0 &&
                   sizeof(usb_power_sink_ops_t) == sizeof(usb_power_report_fn_t),
               "SR-08: report must be the only USB->BAT power operation");
_Static_assert(offsetof(usb_power_report_t, type_hint) + sizeof(uint32_t) ==
                   sizeof(usb_power_report_t),
               "SR-08: report payload is presence + hint only, no power set-point");

common_status_t usb_power_if_init(usb_power_if_t *port)
{
    if (port == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(port, 0, sizeof(*port));
    return COMMON_OK;
}

common_status_t usb_power_if_bind(usb_power_if_t *port, const usb_power_sink_ops_t *ops, void *ctx)
{
    if (port == NULL || ops == NULL || ops->report == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (port->bound) {
        if (port->ops == ops && port->ctx == ctx)
            return COMMON_OK; /* same writer rebinding is idempotent */
        port->rejected_rebinds++;
        return COMMON_ERR_BLOCKED;
    }
    port->ops = ops;
    port->ctx = ctx;
    port->bound = true;
    return COMMON_OK;
}

bool usb_power_if_is_bound(const usb_power_if_t *port)
{
    return port != NULL && port->bound && port->ops != NULL && port->ops->report != NULL;
}

common_status_t usb_power_if_report(usb_power_if_t *port, const usb_power_report_t *report)
{
    if (port == NULL || report == NULL)
        return COMMON_ERR_INVALID_ARG;
    if (report->source != POWER_EVT_SRC_USB)
        return COMMON_ERR_INVALID_ARG;
    if ((unsigned)report->type_hint >= (unsigned)USB_TYPE_HINT_COUNT)
        return COMMON_ERR_INVALID_ARG;
    if (!usb_power_if_is_bound(port)) {
        port->dropped_unbound++;
        return COMMON_ERR_NOT_CONFIGURED;
    }

    port->reports++;
    common_status_t st = port->ops->report(port->ctx, report);
    if (st == COMMON_OK)
        port->accepted++;
    else
        port->rejected++;
    return st;
}
