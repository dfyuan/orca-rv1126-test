#include "bat_types.h"

#include <string.h>

/* Mock charger and shutdown actions for host tests (BAT-04).
 * Fault injection without any hardware assumption:
 *   NACK      : bat_charger_mock_set_nack(true)
 *   illegal   : bat_charger_mock_set_status() with a contradictory bit set
 *   jitter    : the test supplies a changing bit sequence across polls
 *   out-range : a gauge raw value outside the injected curve (bat_gauge_mock)
 *   blocking  : bat_shutdown_mock_block_step() makes run() report pending */

static bool charger_mock_read(void *ctx, bat_charger_status_t *out)
{
    bat_charger_mock_t *mock = ctx;
    if (mock == NULL || out == NULL)
        return false;
    mock->read_calls++;
    if (mock->nack)
        return false;
    out->charger_present = mock->present;
    out->charge_done = mock->charge_done;
    out->charge_fault = mock->charge_fault;
    return true;
}

static const bat_charger_ops_t k_charger_mock_ops = { .read = charger_mock_read };

void bat_charger_mock_init(bat_charger_mock_t *mock)
{
    if (mock == NULL)
        return;
    memset(mock, 0, sizeof(*mock));
}

void bat_charger_mock_set_status(bat_charger_mock_t *mock, bool present, bool charge_done,
                                 bool charge_fault)
{
    if (mock == NULL)
        return;
    mock->present = present;
    mock->charge_done = charge_done;
    mock->charge_fault = charge_fault;
}

void bat_charger_mock_set_nack(bat_charger_mock_t *mock, bool nack)
{
    if (mock != NULL)
        mock->nack = nack;
}

const bat_charger_ops_t *bat_charger_mock_ops(void)
{
    return &k_charger_mock_ops;
}

/* ---------- Shutdown action mock ---------- */

static bool shutdown_mock_run(void *ctx, bat_shutdown_step_t step)
{
    bat_shutdown_mock_t *mock = ctx;
    if (mock == NULL)
        return false;
    mock->calls++;
    bool completed = !(mock->block_enabled && mock->blocked_step == step);

    if (mock->hist == NULL || mock->hist_cap == 0) {
        mock->dropped++;
        return completed;
    }
    mock->hist[mock->hist_head].step = step;
    mock->hist[mock->hist_head].completed = completed;
    mock->hist_head = (mock->hist_head + 1) % mock->hist_cap;
    if (mock->hist_count < mock->hist_cap)
        mock->hist_count++;
    else
        mock->dropped++; /* overwrote the oldest retained record */
    return completed;
}

static const bat_shutdown_ops_t k_shutdown_mock_ops = { .run = shutdown_mock_run };

void bat_shutdown_mock_init(bat_shutdown_mock_t *mock, bat_shutdown_mock_rec_t *storage,
                            size_t cap)
{
    if (mock == NULL)
        return;
    memset(mock, 0, sizeof(*mock));
    mock->hist = storage;
    mock->hist_cap = (storage != NULL) ? cap : 0;
}

void bat_shutdown_mock_block_step(bat_shutdown_mock_t *mock, bat_shutdown_step_t step)
{
    if (mock == NULL)
        return;
    mock->block_enabled = true;
    mock->blocked_step = step;
}

void bat_shutdown_mock_unblock(bat_shutdown_mock_t *mock)
{
    if (mock != NULL)
        mock->block_enabled = false;
}

const bat_shutdown_ops_t *bat_shutdown_mock_ops(void)
{
    return &k_shutdown_mock_ops;
}

size_t bat_shutdown_mock_count(const bat_shutdown_mock_t *mock)
{
    return (mock != NULL) ? mock->hist_count : 0u;
}

const bat_shutdown_mock_rec_t *bat_shutdown_mock_at(const bat_shutdown_mock_t *mock,
                                                    size_t index)
{
    if (mock == NULL || mock->hist == NULL || mock->hist_cap == 0 || index >= mock->hist_count)
        return NULL;
    size_t oldest = (mock->hist_head + mock->hist_cap - mock->hist_count) % mock->hist_cap;
    return &mock->hist[(oldest + index) % mock->hist_cap];
}
