#include "aud_ops.h"

#include <string.h>

/* Mock codec (WP-S3-AUD-05, REQ-AUD-07, design.md §4.5/§4.7).
 *
 * The retry budget itself (P-AUD-04) is enforced by aud_sm; this mock answers
 * ACK/NACK and records what was applied, so host tests can drive both the
 * bounded-retry path and the "budget spent -> ERROR" path without hardware.
 * No codec parameter (rate, width, gain value, clock) is modelled here. */

static bool take_injected_nack(aud_hal_mock_t *mock, aud_hal_op_t op)
{
    const size_t idx = (size_t)op;
    mock->calls[idx]++;
    if (mock->fail_next[idx] == 0)
        return false;
    if (mock->fail_next[idx] != AUD_HAL_NACK_ALWAYS)
        mock->fail_next[idx]--;
    mock->nacks[idx]++;
    return true;
}

/* An operation rejected by mock state (e.g. open before params, or a step on a
 * closed codec) is reported as NACK as well and counted the same way. */
static bool reject(aud_hal_mock_t *mock, aud_hal_op_t op)
{
    mock->nacks[(size_t)op]++;
    return false;
}

static bool mock_open(void *ctx, const aud_codec_cfg_t *cfg)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_OPEN))
        return false;
    if (cfg == NULL || cfg->params == NULL || cfg->params_size == 0)
        return reject(mock, AUD_HAL_OP_OPEN); /* opaque params are required input */
    mock->opened = true;
    mock->started = false;
    return true;
}

static bool mock_close(void *ctx)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_CLOSE))
        return false;
    if (!mock->opened)
        return reject(mock, AUD_HAL_OP_CLOSE);
    mock->opened = false;
    mock->started = false;
    return true;
}

static bool mock_set_mute(void *ctx, bool muted)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_SET_MUTE))
        return false;
    if (!mock->opened)
        return reject(mock, AUD_HAL_OP_SET_MUTE);
    mock->muted = muted;
    return true;
}

static bool mock_set_gain_step(void *ctx, aud_codec_step_t step)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_SET_GAIN))
        return false;
    if (!mock->opened || step == AUD_CODEC_STEP_UNKNOWN)
        return reject(mock, AUD_HAL_OP_SET_GAIN); /* no sourced step yet */
    mock->last_gain_step = step;
    return true;
}

static bool mock_start(void *ctx)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_START))
        return false;
    if (!mock->opened)
        return reject(mock, AUD_HAL_OP_START);
    mock->started = true;
    return true;
}

static bool mock_stop(void *ctx)
{
    aud_hal_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    if (take_injected_nack(mock, AUD_HAL_OP_STOP))
        return false;
    if (!mock->opened)
        return reject(mock, AUD_HAL_OP_STOP);
    mock->started = false;
    return true;
}

static void mock_aec_hook(void *ctx, const void *samples, size_t sample_bytes)
{
    aud_hal_mock_t *mock = ctx;
    (void)samples;
    (void)sample_bytes;
    if (mock != NULL)
        mock->aec_calls++;
}

static const aud_ops_t k_mock_ops = {
    .open = mock_open,
    .close = mock_close,
    .set_mute = mock_set_mute,
    .set_gain_step = mock_set_gain_step,
    .start = mock_start,
    .stop = mock_stop,
    .aec_hook = mock_aec_hook
};

void aud_hal_mock_init(aud_hal_mock_t *mock)
{
    if (mock == NULL)
        return;
    memset(mock, 0, sizeof(*mock));
    mock->opened = false;
    mock->started = false;
    mock->muted = true; /* safe default until set_mute says otherwise */
    mock->last_gain_step = AUD_CODEC_STEP_UNKNOWN;
}

const aud_ops_t *aud_hal_mock_ops(void)
{
    return &k_mock_ops;
}

void aud_hal_mock_nack(aud_hal_mock_t *mock, aud_hal_op_t op, uint32_t count)
{
    if (mock == NULL || (unsigned)op >= (unsigned)AUD_HAL_OP_COUNT)
        return;
    mock->fail_next[(size_t)op] = count;
}
