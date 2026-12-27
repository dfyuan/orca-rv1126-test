#ifndef AUD_SM_H
#define AUD_SM_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "aud_ops.h"
#include "aud_types.h"
#include "../common/fault_inject.h"

/* AUD recording state machine (WP-S3-AUD-04, design.md §4.1/§4.5/§4.7,
 * REQ-AUD-07/08).
 *
 * States: IDLE -> READY(muted) -> RECORDING -> STOPPING -> READY; ERROR is
 * reachable from any codec transaction and recovery needs a new open command
 * (no unbounded automatic retry). The mute gate is an independent flag; both
 * the mute gate and the state are atomic so the consumer-side pull can decide
 * from them while the control thread toggles mute/close.
 *
 * Concurrency model: all commands except aud_sm_pull() are issued from ONE
 * control thread (state changes, retries, callbacks, evt_log and stats are not
 * shared across control callers). aud_sm_pull() may run on one consumer thread
 * concurrently; it only reads the atomic state and mute gate and touches the
 * ring (SPSC). The optional event callback and evt_log are invoked from the
 * control thread only.
 *
 * P-AUD-04 retry budget: `retry_limit` (retries after the first attempt) is a
 * required caller input; AUD_RETRY_UNSET means "not configured". No retry
 * count is embedded here. */

#define AUD_RETRY_UNSET UINT32_MAX

typedef void (*aud_evt_cb_t)(void *ctx, const aud_evt_t *evt);

typedef struct {
    const aud_ops_t *ops;      /* required; all callbacks except aec_hook must be set */
    void *ops_ctx;             /* passed through to every callback */
    aud_codec_cfg_t codec_cfg; /* opaque params (UNK-AUD-06/07); must be non-empty */
    uint32_t retry_limit;      /* P-AUD-04; AUD_RETRY_UNSET = not configured */
    aud_ring_t *ring;          /* optional capture ring (AUD-03) drained on stop */
    aud_gain_map_t *gain_map;  /* optional gain map (AUD-02) used by apply_gain */
    evt_log_t *log;            /* optional structured log (EVT_MOD_AUD) */
    aud_evt_cb_t on_evt;       /* optional event observer (REQ-AUD-08) */
    void *on_evt_ctx;
    /* Optional shared injection registry (REQ-SYS-05): init registers the
     * aud.open/close/set_mute/set_gain/start/stop points. A point that cannot
     * be registered (registry full) simply stays unavailable. */
    fault_inject_registry_t *inject_reg;
} aud_sm_cfg_t;

typedef struct {
    uint64_t hal_calls;        /* codec attempts including retries */
    uint64_t hal_failures;     /* attempts that NACKed (or were injected) */
    uint64_t hal_retries;      /* retries issued after a failed attempt */
    uint64_t state_changes;
    uint64_t mute_changes;
    uint64_t error_entries;    /* transitions into ERROR */
    uint64_t events;
    uint64_t rejected;         /* commands refused by state/argument checks */
} aud_sm_stats_t;

typedef struct {
    const aud_ops_t *ops;
    void *ops_ctx;
    aud_codec_cfg_t codec_cfg;
    uint32_t retry_limit;
    aud_ring_t *ring;
    aud_gain_map_t *gain_map;
    evt_log_t *log;
    aud_evt_cb_t on_evt;
    void *on_evt_ctx;
    fault_inject_point_t *inject[AUD_HAL_OP_COUNT];
    _Atomic aud_state_t state;
    _Atomic bool muted;
    fault_code_t last_fault;
    aud_sm_stats_t stats;
} aud_sm_t;

/* Validates ops, requires retry_limit != AUD_RETRY_UNSET and non-empty opaque
 * codec params. AUD_ERR_NOT_CONFIGURED on missing input; AUD_ERR_INVALID_ARG
 * on NULL sm/cfg. On failure *sm is zeroed and unusable. Initial state is
 * IDLE with the mute gate closed (safe default). */
aud_status_t aud_sm_init(aud_sm_t *sm, const aud_sm_cfg_t *cfg);

/* IDLE or ERROR -> READY: opens the codec (bounded retry) and enforces the
 * mute gate on it (READY is always muted). From ERROR this is the explicit new
 * transaction recovery. Returns AUD_ERR_HAL after the retry budget is spent;
 * the machine is then in ERROR and last_fault holds the fault code. */
aud_status_t aud_sm_open(aud_sm_t *sm);

/* READY -> IDLE (closed): closes the codec with bounded retry. */
aud_status_t aud_sm_close(aud_sm_t *sm);

/* READY -> RECORDING: starts the stream with bounded retry. */
aud_status_t aud_sm_start(aud_sm_t *sm);

/* RECORDING -> STOPPING: stops the stream with bounded retry. Moves on to
 * READY immediately when no ring is bound or the ring is already empty;
 * otherwise it stays in STOPPING until aud_sm_stop_finish() sees it drained. */
aud_status_t aud_sm_stop(aud_sm_t *sm);

/* STOPPING -> READY once the bound ring is empty; AUD_ERR_BUSY while it still
 * holds elements; AUD_ERR_STATE when not in STOPPING. */
aud_status_t aud_sm_stop_finish(aud_sm_t *sm);

/* Sets the independent mute gate in READY/RECORDING/STOPPING: applies it to
 * the codec with bounded retry, then updates the atomic gate. Setting the
 * value the gate already holds is an idempotent no-op (no HAL traffic). */
aud_status_t aud_sm_set_mute(aud_sm_t *sm, bool muted);

/* Looks `tier` up in the bound gain map and applies the resulting opaque codec
 * step with bounded retry (READY/RECORDING/STOPPING). AUD_ERR_NOT_CONFIGURED
 * when no map is bound or the table is empty (UNK-AUD-05). `result_out` is
 * optional. */
aud_status_t aud_sm_apply_gain(aud_sm_t *sm, aud_gain_tier_t tier,
                               aud_gain_result_t *result_out);

/* Consumer side: pops one element from the bound ring in RECORDING or
 * STOPPING. The mute gate is read as one atomic flag; a muted pull still pops
 * (keeps the ring drained) but returns AUD_ERR_MUTED and the caller discards
 * the element. On a delivered element the optional ops->aec_hook is invoked
 * (placeholder). Returns AUD_ERR_EMPTY when the ring is empty (underflow
 * counted by the ring), AUD_ERR_STATE outside RECORDING/STOPPING,
 * AUD_ERR_NOT_CONFIGURED without a bound ring. Does not change the state. */
aud_status_t aud_sm_pull(aud_sm_t *sm, void *elem_out);

aud_state_t aud_sm_state(const aud_sm_t *sm);
bool aud_sm_is_muted(const aud_sm_t *sm);
/* Closed = state is IDLE or ERROR (REQ-AUD-08 observability). */
bool aud_sm_is_closed(const aud_sm_t *sm);
fault_code_t aud_sm_last_fault(const aud_sm_t *sm);
aud_sm_stats_t aud_sm_stats(const aud_sm_t *sm);
const char *aud_state_name(aud_state_t state);

#endif
