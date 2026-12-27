#ifndef MONO_CLOCK_H
#define MONO_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* Monotonic time base (REQ-SYS-09, A-06, A-SYS-01). The only time source in the
 * PoC slices is an injected callback; no platform clock is compiled in and no
 * frequency/period value is assumed. Callers must install a source before they
 * rely on timestamps; otherwise mono_clock_ns() returns MONO_CLOCK_NS_UNSET.
 *
 * ISR-safe (CR-W2-03): mono_clock_ns() and the non-reconfiguring queries may
 * be called from ISR and thread contexts concurrently. The state is atomic and
 * lock-free; the injected callback itself must be reentrant/ISR-safe.
 * mono_clock_set_source()/mono_clock_clear_source() are setup steps and must
 * not race calls in flight (install before interrupts are enabled). */
typedef uint64_t (*mono_clock_fn_t)(void *ctx);

/* Sentinel for "no time base installed". A source must never return this value. */
#define MONO_CLOCK_NS_UNSET UINT64_MAX

void mono_clock_set_source(mono_clock_fn_t fn, void *ctx);
void mono_clock_clear_source(void);
bool mono_clock_source_installed(void);

/* Returns the injected source value, clamped so the result never goes below a
 * previously returned value (design.md §5 failure table: timestamp regression is
 * recorded and clamped). Returns MONO_CLOCK_NS_UNSET when no source is installed.
 * Safe to call from ISR context. */
uint64_t mono_clock_ns(void);

/* Number of source regressions observed and clamped since the last reset/install. */
uint64_t mono_clock_regress_count(void);
void mono_clock_reset_stats(void);

#endif
