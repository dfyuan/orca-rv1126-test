#include "mono_clock.h"

#include <stddef.h>

/* Single-threaded by contract (host slices run one event loop); no atomics. */
static mono_clock_fn_t s_source;
static void *s_source_ctx;
static uint64_t s_last;
static bool s_has_last;
static uint64_t s_regress;

void mono_clock_set_source(mono_clock_fn_t fn, void *ctx)
{
    s_source = fn;
    s_source_ctx = ctx;
    s_has_last = false;
    s_regress = 0;
}

void mono_clock_clear_source(void)
{
    s_source = NULL;
    s_source_ctx = NULL;
    s_has_last = false;
    s_regress = 0;
}

bool mono_clock_source_installed(void)
{
    return s_source != NULL;
}

uint64_t mono_clock_ns(void)
{
    if (s_source == NULL)
        return MONO_CLOCK_NS_UNSET;
    uint64_t raw = s_source(s_source_ctx);
    if (s_has_last && raw < s_last) {
        s_regress++;
        return s_last;
    }
    s_last = raw;
    s_has_last = true;
    return raw;
}

uint64_t mono_clock_regress_count(void)
{
    return s_regress;
}

void mono_clock_reset_stats(void)
{
    s_regress = 0;
}
