/*
 * IMU-03 top half (hw-reviewer trigger: ISR context).
 *
 * imu_irq_handler() is the only function in this slice that runs in interrupt
 * context. It stays minimal on purpose: read the injected monotonic clock, copy
 * the report into the next queue slot, commit the slot and bump counters. It
 * never blocks, sleeps, retries, polls, allocates, logs, parses or calls the
 * event engine or any HAL op. Everything else (imu_process, imu_probe, evt_log,
 * serialization) runs on the thread side only.
 *
 * Shared state between the top half (ISR) and the thread side:
 *   - imu_irq_ctx_t counters (isr_cnt, disabled_skips, bad_arg, no_timebase) are
 *     _Atomic uint64_t written only here (relaxed) and readable by the thread at
 *     any time.
 *   - imu_gate_t::enabled is written only by the thread side (imu_probe /
 *     imu_gate_set, release) and read here with acquire ordering; a closed gate
 *     returns before touching the queue.
 *   - imu_queue_t is single-producer (this handler) / single-consumer
 *     (imu_process). head is producer-owned, tail consumer-owned; both are
 *     _Atomic free-running counters. Each slot carries a commit token (capture
 *     sequence + 1) that the consumer checks before and after copying, so a slot
 *     lapped by the producer is discarded (stale_skipped / torn), never parsed.
 *     Slot writes use a release fence after token=0 and the consumer an acquire
 *     fence before the re-check (see imu_queue.c). Producer-side counters
 *     (pushed, dropped_oldest, high_water) are written only here; consumer-side
 *     counters only by the consumer.
 *   - The monotonic clock source itself is installed once before the path runs
 *     (mono_clock_set_source) and is not reconfigured while interrupts are live.
 *     mono_clock_ns() is ISR-safe (CR-W2-03): atomic lock-free state with a CAS
 *     max update, so the 64-bit clamp value cannot tear on a 32-bit target and
 *     concurrent thread-side callers cannot corrupt the regression count.
 *
 * Host guard (UT-IMU-06): when ctx->guard is set and a deterministic clock
 * source is installed, virtual time across the handler must not advance. Any
 * elapsed time means the handler waited and is reported as IMU_ERR_BLOCKED. The
 * guard's zero budget is the non-blocking contract itself, not a sourced timing
 * budget (UNK-IMU-07 carries no value).
 */

#include "imu_types.h"

#include "../common/mono_clock.h"

imu_status_t imu_irq_init(imu_irq_ctx_t *ctx, imu_queue_t *queue, imu_gate_t *gate,
                          imu_irq_guard_t *guard)
{
    if (ctx == NULL)
        return IMU_ERR_INVALID_ARG;
    if (queue == NULL)
        return IMU_ERR_NOT_CONFIGURED;

    ctx->queue = queue;
    ctx->gate = gate;
    ctx->guard = guard;
    atomic_init(&ctx->isr_cnt, 0);
    atomic_init(&ctx->disabled_skips, 0);
    atomic_init(&ctx->bad_arg, 0);
    atomic_init(&ctx->no_timebase, 0);
    return IMU_OK;
}

imu_status_t imu_irq_handler(imu_irq_ctx_t *ctx, const uint8_t *raw, size_t raw_len)
{
    if (ctx == NULL || ctx->queue == NULL)
        return IMU_ERR_INVALID_ARG;

    bool timed = ctx->guard != NULL && mono_clock_source_installed();
    uint64_t before = timed ? mono_clock_ns() : 0;

    (void)atomic_fetch_add_explicit(&ctx->isr_cnt, 1, memory_order_relaxed);

    imu_status_t st;
    if (ctx->gate != NULL && !atomic_load_explicit(&ctx->gate->enabled, memory_order_acquire)) {
        (void)atomic_fetch_add_explicit(&ctx->disabled_skips, 1, memory_order_relaxed);
        st = IMU_ERR_DISABLED;
    } else if (raw == NULL || raw_len == 0) {
        (void)atomic_fetch_add_explicit(&ctx->bad_arg, 1, memory_order_relaxed);
        st = IMU_ERR_INVALID_ARG;
    } else if (!mono_clock_source_installed()) {
        /* No timestamp source means no monotonic tag; the report is not
         * forwarded rather than enqueued with a guessed stamp (A-06). */
        (void)atomic_fetch_add_explicit(&ctx->no_timebase, 1, memory_order_relaxed);
        st = IMU_ERR_NOT_CONFIGURED;
    } else {
        st = imu_queue_push(ctx->queue, mono_clock_ns(), raw, raw_len);
    }

    if (timed) {
        uint64_t after = mono_clock_ns(); /* regressions are clamped upstream */
        uint64_t elapsed = after - before;
        ctx->guard->checks++;
        if (elapsed > ctx->guard->max_elapsed_ns)
            ctx->guard->max_elapsed_ns = elapsed;
        if (elapsed != 0) {
            ctx->guard->violations++;
            return IMU_ERR_BLOCKED;
        }
    }
    return st;
}
