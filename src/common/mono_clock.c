#include "mono_clock.h"

#include <stdatomic.h>
#include <stddef.h>

/* ISR-safe (CR-W2-03): a top-half handler and thread-side callers may call
 * mono_clock_ns() concurrently. All shared state is atomic and lock-free (the
 * static assert keeps it off a libatomic lock); the clamp state advances by a
 * CAS max update, so a lower observed value never moves s_last backwards and a
 * 64-bit store cannot tear on a 32-bit target. Installing/clearing the source
 * is a setup step and must not race calls in flight. */
_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2,
               "mono_clock requires lock-free 64-bit atomics");

/* s_last == MONO_CLOCK_NS_UNSET encodes "no sample yet": a source must never
 * return the sentinel (mono_clock.h), so it is free as the empty marker. */
static _Atomic(mono_clock_fn_t) s_source;
static _Atomic(void *) s_source_ctx;
static _Atomic uint64_t s_last = MONO_CLOCK_NS_UNSET;
static _Atomic uint64_t s_regress;

void mono_clock_set_source(mono_clock_fn_t fn, void *ctx)
{
    atomic_store_explicit(&s_source, (mono_clock_fn_t)0, memory_order_release);
    atomic_store_explicit(&s_last, MONO_CLOCK_NS_UNSET, memory_order_relaxed);
    atomic_store_explicit(&s_regress, 0, memory_order_relaxed);
    atomic_store_explicit(&s_source_ctx, ctx, memory_order_relaxed);
    atomic_store_explicit(&s_source, fn, memory_order_release);
}

void mono_clock_clear_source(void)
{
    atomic_store_explicit(&s_source, (mono_clock_fn_t)0, memory_order_release);
    atomic_store_explicit(&s_source_ctx, NULL, memory_order_relaxed);
    atomic_store_explicit(&s_last, MONO_CLOCK_NS_UNSET, memory_order_relaxed);
    atomic_store_explicit(&s_regress, 0, memory_order_relaxed);
}

bool mono_clock_source_installed(void)
{
    return atomic_load_explicit(&s_source, memory_order_acquire) != (mono_clock_fn_t)0;
}

uint64_t mono_clock_ns(void)
{
    mono_clock_fn_t fn = atomic_load_explicit(&s_source, memory_order_acquire);
    if (fn == (mono_clock_fn_t)0)
        return MONO_CLOCK_NS_UNSET;
    void *ctx = atomic_load_explicit(&s_source_ctx, memory_order_relaxed);
    uint64_t raw = fn(ctx);

    uint64_t last = atomic_load_explicit(&s_last, memory_order_relaxed);
    for (;;) {
        if (last != MONO_CLOCK_NS_UNSET && raw < last) {
            /* Includes a sample overtaken by a concurrent caller: it is below
               the published maximum, so it is clamped and counted. */
            (void)atomic_fetch_add_explicit(&s_regress, 1, memory_order_relaxed);
            return last;
        }
        if (atomic_compare_exchange_weak_explicit(&s_last, &last, raw,
                                                  memory_order_relaxed,
                                                  memory_order_relaxed))
            return raw;
        /* CAS failed: `last` was reloaded with the value another caller stored. */
    }
}

uint64_t mono_clock_regress_count(void)
{
    return atomic_load_explicit(&s_regress, memory_order_relaxed);
}

void mono_clock_reset_stats(void)
{
    atomic_store_explicit(&s_regress, 0, memory_order_relaxed);
}
