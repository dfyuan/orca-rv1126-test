#ifndef AUD_OPS_H
#define AUD_OPS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "aud_types.h"

/* AUD HAL boundary (WP-S3-AUD-01, design.md §4.1, ADR-06).
 *
 * The slice only ever calls aud_ops_t; rk809_codec and es8311 are reference
 * node examples (P-AUD-01, selection UNK-AUD-04) and neither is bound here.
 * Every callback returns true for ACK and false for NACK; a real driver adapter
 * maps bus errors to false, the mock (aud_hal_mock.c) injects NACKs. No codec
 * parameter (sample rate, width, channel count, gain value, clock) appears in
 * this contract (UNK-AUD-05/06/07): configuration travels as opaque params and
 * gain steps as opaque codec steps. */

typedef struct {
    /* Opens/configures the codec from opaque caller params. */
    bool (*open)(void *ctx, const aud_codec_cfg_t *cfg);
    bool (*close)(void *ctx);
    bool (*set_mute)(void *ctx, bool muted);
    /* Applies one opaque step returned by the gain map (UNK-AUD-05). */
    bool (*set_gain_step)(void *ctx, aud_codec_step_t step);
    bool (*start)(void *ctx);
    bool (*stop)(void *ctx);
    /* AEC/denoise placeholder (REQ-AUD-05, design.md §4.8): no algorithm is
     * implemented in the PoC; optional (may be NULL). When present the state
     * machine calls it once per delivered element pulled while recording. */
    void (*aec_hook)(void *ctx, const void *samples, size_t sample_bytes);
} aud_ops_t;

/* AUD_OK when all required callbacks (everything except aec_hook) are set;
 * AUD_ERR_INVALID_ARG on NULL ops; AUD_ERR_NOT_CONFIGURED on missing callback. */
aud_status_t aud_ops_valid(const aud_ops_t *ops);

/* ---------- Mock codec (WP-S3-AUD-05) ---------- */

#define AUD_HAL_NACK_ALWAYS UINT32_MAX

typedef struct {
    uint32_t calls[AUD_HAL_OP_COUNT];
    uint32_t nacks[AUD_HAL_OP_COUNT];     /* NACKs returned per op */
    uint32_t fail_next[AUD_HAL_OP_COUNT]; /* remaining NACKs; ALWAYS = until re-armed */
    bool opened;
    bool started;
    bool muted;
    aud_codec_step_t last_gain_step;
    uint64_t aec_calls;
} aud_hal_mock_t;

void aud_hal_mock_init(aud_hal_mock_t *mock);
const aud_ops_t *aud_hal_mock_ops(void);

/* Arms the next `count` calls of `op` to return NACK
 * (AUD_HAL_NACK_ALWAYS = until re-armed, 0 = disarm). The retry budget itself
 * is enforced by the state machine (P-AUD-04); the mock only answers ACK/NACK. */
void aud_hal_mock_nack(aud_hal_mock_t *mock, aud_hal_op_t op, uint32_t count);

#endif
