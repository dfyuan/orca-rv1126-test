#include "led_types.h"

#include "../common/mono_clock.h"

common_status_t led_sink_ops_valid(const led_sink_ops_t *ops)
{
    if (ops == NULL || ops->set == NULL)
        return COMMON_ERR_NOT_CONFIGURED;
    return COMMON_OK;
}

common_status_t led_sink_write(const led_sink_ops_t *ops, void *ctx, led_id_t id,
                               led_out_t out, led_sink_guard_t *guard)
{
    common_status_t valid = led_sink_ops_valid(ops);
    if (valid != COMMON_OK)
        return valid;

    /* LED-04 non-blocking contract: no time may pass inside the sink. Measured
     * only with an injected deterministic clock; a wall clock would advance on
     * its own and make the check meaningless. */
    bool timed = guard != NULL && mono_clock_source_installed();
    uint64_t before = timed ? mono_clock_ns() : 0;

    ops->set(ctx, id, out);

    if (!timed)
        return COMMON_OK;

    uint64_t after = mono_clock_ns(); /* clamps regressions, so after >= before */
    uint64_t elapsed = after - before;
    guard->checks++;
    if (elapsed > guard->max_elapsed_ns)
        guard->max_elapsed_ns = elapsed;
    if (elapsed != 0) {
        guard->violations++;
        return COMMON_ERR_BLOCKED;
    }
    return COMMON_OK;
}
