#include "led_types.h"

/* Mock sink: records every write into a caller-sized ring and never blocks. */

static void mock_set(void *ctx, led_id_t id, led_out_t out)
{
    led_sink_mock_t *mock = ctx;
    if (mock == NULL)
        return;
    mock->set_calls++;
    if (mock->hist == NULL || mock->hist_cap == 0) {
        mock->dropped_records++;
        return;
    }
    mock->hist[mock->hist_head].id = id;
    mock->hist[mock->hist_head].out = out;
    mock->hist_head = (mock->hist_head + 1) % mock->hist_cap;
    if (mock->hist_count < mock->hist_cap)
        mock->hist_count++;
    else
        mock->dropped_records++; /* overwrote the oldest retained record */
}

static const led_sink_ops_t k_mock_ops = { .set = mock_set };

void led_sink_mock_init(led_sink_mock_t *mock, led_sink_mock_rec_t *storage, size_t cap)
{
    if (mock == NULL)
        return;
    mock->hist = storage;
    mock->hist_cap = (storage != NULL) ? cap : 0;
    mock->hist_head = 0;
    mock->hist_count = 0;
    mock->set_calls = 0;
    mock->dropped_records = 0;
}

const led_sink_ops_t *led_sink_mock_ops(void)
{
    return &k_mock_ops;
}

size_t led_sink_mock_count(const led_sink_mock_t *mock)
{
    if (mock == NULL)
        return 0;
    return mock->hist_count;
}

const led_sink_mock_rec_t *led_sink_mock_at(const led_sink_mock_t *mock, size_t index)
{
    if (mock == NULL || mock->hist == NULL || mock->hist_cap == 0 || index >= mock->hist_count)
        return NULL;
    size_t oldest = (mock->hist_head + mock->hist_cap - mock->hist_count) % mock->hist_cap;
    return &mock->hist[(oldest + index) % mock->hist_cap];
}
