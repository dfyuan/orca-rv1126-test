#include "bat_types.h"

#include <string.h>

/* Mock gauge for host tests (BAT-02). Holds one raw sample and an optional
 * read-failure flag; it assumes no register map because the slice has none. */

static bool mock_read_raw(void *ctx, uint32_t *raw_out)
{
    bat_gauge_mock_t *mock = ctx;
    if (mock == NULL || raw_out == NULL)
        return false;
    mock->read_calls++;
    if (mock->nack)
        return false;
    *raw_out = mock->raw;
    return true;
}

static const bat_gauge_ops_t k_mock_ops = { .read_raw = mock_read_raw };

void bat_gauge_mock_init(bat_gauge_mock_t *mock)
{
    if (mock == NULL)
        return;
    memset(mock, 0, sizeof(*mock));
}

void bat_gauge_mock_set_raw(bat_gauge_mock_t *mock, uint32_t raw)
{
    if (mock != NULL)
        mock->raw = raw;
}

void bat_gauge_mock_set_nack(bat_gauge_mock_t *mock, bool nack)
{
    if (mock != NULL)
        mock->nack = nack;
}

const bat_gauge_ops_t *bat_gauge_mock_ops(void)
{
    return &k_mock_ops;
}

uint64_t bat_gauge_mock_read_calls(const bat_gauge_mock_t *mock)
{
    return (mock != NULL) ? mock->read_calls : 0u;
}
