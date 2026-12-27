#include "aud_types.h"

#include <stdatomic.h>
#include <string.h>

/* SPSC ring buffer (WP-S3-AUD-03, design.md §4.4, REQ-AUD-06).
 *
 * Concurrency model and assumptions (for hw-reviewer):
 *  - Exactly one producer thread calls aud_ring_push() (ISR/DMA upper-half
 *    semantics) and exactly one consumer thread calls aud_ring_pop().
 *    aud_ring_init() happens-before both start; the ring is not re-initialised
 *    while in use.
 *  - Indices are free-running 64-bit counts, never reset: `head` counts
 *    published elements (producer-owned), `tail` counts claimed elements
 *    (consumer-owned). `tail` is stored as `(index << 1) | busy`, where the
 *    low bit means "the consumer is copying that slot" (indexes therefore
 *    advance by two in the encoded value). Slot = index % capacity, so
 *    wrap-around needs no extra state and the wrap count is kept only for
 *    observability.
 *  - Producer publishes with a release store to head after the element bytes
 *    and the consumer acquires head before copying the slot. Consumer releases
 *    tail after the copy and the producer acquires tail before reusing a slot.
 *    Together every slot hand-off is ordered without locks.
 *  - Consumer claim: pop CASes tail (t << 1) -> (t << 1) | 1 (acq_rel) to own
 *    slot t % capacity exclusively, copies, then stores (t + 1) << 1 (release,
 *    busy bit clear). While the busy bit is set the producer never evicts that
 *    slot and never writes an alias of it.
 *  - DROP_OLDEST eviction (full ring): the producer CASes tail (t << 1) ->
 *    (t + 1) << 1 (acq_rel), competing with the consumer's claim CAS on the
 *    same atomic;
 *    exactly one wins. The evicted slot index equals the producer's next write
 *    slot (head % capacity == t % capacity when head - t == capacity), so after
 *    winning the CAS the producer owns that slot outright and writes the new
 *    element there (FIFO order preserved).
 *  - If the consumer holds the busy flag when the ring is full, the producer
 *    does not spin (ISR semantics): it drops the new element and counts it as
 *    overflow, exactly like AUD_OVERFLOW_REJECT. Under REJECT policy every
 *    full-ring push is rejected and counted.
 *  - Counters: pushes/overflow/evicted/wraps are incremented only by the
 *    producer, pops/underflow only by the consumer; all are _Atomic so either
 *    side (or an observer) may snapshot them. push/pop never allocate, never
 *    lock and never block.
 * Not covered (NOT_RUN): DMA/cache coherency, interrupt masking, real audio
 * timing (UNK-AUD-06/07). */

#define RING_BUSY_BIT UINT64_C(1)

/* tail encoding: (logical index << 1) | busy bit. */
static uint64_t tail_index(uint64_t raw)
{
    return raw >> 1;
}

static uint64_t tail_encode(uint64_t index)
{
    return index << 1;
}

static unsigned char *slot_at(const aud_ring_t *ring, uint64_t idx)
{
    size_t slot = (size_t)(idx % (uint64_t)ring->capacity);
    return ring->slots + slot * ring->elem_size;
}

aud_status_t aud_ring_init(aud_ring_t *ring, void *storage, size_t elem_size,
                           size_t capacity, aud_overflow_policy_t policy)
{
    if (ring == NULL || storage == NULL || elem_size == 0 || capacity == 0)
        return AUD_ERR_INVALID_ARG;
    if ((unsigned)policy >= (unsigned)AUD_OVERFLOW_COUNT)
        return AUD_ERR_INVALID_ARG;
    if (capacity > SIZE_MAX / elem_size)
        return AUD_ERR_INVALID_ARG;

    ring->slots = storage;
    ring->elem_size = elem_size;
    ring->capacity = capacity;
    ring->policy = policy;
    atomic_init(&ring->head, UINT64_C(0));
    atomic_init(&ring->tail, UINT64_C(0));
    atomic_init(&ring->pushes, UINT64_C(0));
    atomic_init(&ring->pops, UINT64_C(0));
    atomic_init(&ring->overflow, UINT64_C(0));
    atomic_init(&ring->evicted, UINT64_C(0));
    atomic_init(&ring->underflow, UINT64_C(0));
    atomic_init(&ring->wraps, UINT64_C(0));
    return AUD_OK;
}

/* Writes the element into slot h % capacity and publishes it. Caller has
 * already ensured the slot is producer-owned. */
static void store_and_publish(aud_ring_t *ring, uint64_t h, const void *elem)
{
    memcpy(slot_at(ring, h), elem, ring->elem_size);
    if (h > UINT64_C(0) && (h % (uint64_t)ring->capacity) == UINT64_C(0))
        atomic_fetch_add_explicit(&ring->wraps, UINT64_C(1), memory_order_relaxed);
    atomic_store_explicit(&ring->head, h + UINT64_C(1), memory_order_release);
    atomic_fetch_add_explicit(&ring->pushes, UINT64_C(1), memory_order_relaxed);
}

aud_status_t aud_ring_push(aud_ring_t *ring, const void *elem)
{
    if (ring == NULL || ring->slots == NULL || ring->capacity == 0 || elem == NULL)
        return AUD_ERR_INVALID_ARG;

    const uint64_t cap = (uint64_t)ring->capacity;
    /* head is producer-owned: relaxed load is sufficient to read our own index. */
    const uint64_t h = atomic_load_explicit(&ring->head, memory_order_relaxed);

    for (;;) {
        uint64_t raw = atomic_load_explicit(&ring->tail, memory_order_acquire);
        uint64_t t = tail_index(raw);

        if (h - t < cap) {
            /* Slot h % capacity is outside [t, h): producer-owned. */
            store_and_publish(ring, h, elem);
            return AUD_OK;
        }

        if (ring->policy == AUD_OVERFLOW_REJECT || (raw & RING_BUSY_BIT) != UINT64_C(0)) {
            /* Full and either REJECT or the oldest slot is being copied:
             * drop the new element without blocking (ISR semantics). */
            atomic_fetch_add_explicit(&ring->overflow, UINT64_C(1), memory_order_relaxed);
            return AUD_ERR_FULL;
        }

        /* DROP_OLDEST: claim the oldest slot by advancing tail; the CAS races
         * with the consumer's claim CAS on the same atomic. */
        uint64_t expected = raw;
        if (atomic_compare_exchange_weak_explicit(&ring->tail, &expected, tail_encode(t + UINT64_C(1)),
                                                  memory_order_acq_rel, memory_order_relaxed)) {
            atomic_fetch_add_explicit(&ring->overflow, UINT64_C(1), memory_order_relaxed);
            atomic_fetch_add_explicit(&ring->evicted, UINT64_C(1), memory_order_relaxed);
            /* Full ring: h % capacity == old tail % capacity, now ours. */
            store_and_publish(ring, h, elem);
            return AUD_OK;
        }
        /* CAS lost to the consumer (or spurious): re-read tail and re-evaluate. */
    }
}

aud_status_t aud_ring_pop(aud_ring_t *ring, void *elem_out)
{
    if (ring == NULL || ring->slots == NULL || ring->capacity == 0 || elem_out == NULL)
        return AUD_ERR_INVALID_ARG;

    uint64_t raw = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    if ((raw & RING_BUSY_BIT) != UINT64_C(0))
        return AUD_ERR_BUSY; /* single consumer contract: pop is not reentrant */

    uint64_t t = tail_index(raw);
    uint64_t h = atomic_load_explicit(&ring->head, memory_order_acquire);
    if (t == h) {
        atomic_fetch_add_explicit(&ring->underflow, UINT64_C(1), memory_order_relaxed);
        return AUD_ERR_EMPTY;
    }

    for (;;) {
        uint64_t expected = tail_encode(t);
        if (atomic_compare_exchange_weak_explicit(&ring->tail, &expected, expected | RING_BUSY_BIT,
                                                  memory_order_acq_rel, memory_order_relaxed)) {
            break;
        }
        /* A DROP_OLDEST eviction advanced tail while we were claiming. */
        t = tail_index(expected);
        h = atomic_load_explicit(&ring->head, memory_order_acquire);
        if (t == h) {
            atomic_fetch_add_explicit(&ring->underflow, UINT64_C(1), memory_order_relaxed);
            return AUD_ERR_EMPTY;
        }
    }

    /* Busy bit set: slot t % capacity cannot be evicted or overwritten. */
    memcpy(elem_out, slot_at(ring, t), ring->elem_size);
    /* Publishing the next index clears the busy bit and releases the slot. */
    atomic_store_explicit(&ring->tail, tail_encode(t + UINT64_C(1)), memory_order_release);
    atomic_fetch_add_explicit(&ring->pops, UINT64_C(1), memory_order_relaxed);
    return AUD_OK;
}

size_t aud_ring_count(const aud_ring_t *ring)
{
    if (ring == NULL)
        return 0;
    uint64_t h = atomic_load_explicit(&ring->head, memory_order_acquire);
    uint64_t t = tail_index(atomic_load_explicit(&ring->tail, memory_order_acquire));
    return (h >= t) ? (size_t)(h - t) : 0;
}

aud_ring_stats_t aud_ring_stats(const aud_ring_t *ring)
{
    aud_ring_stats_t s;
    memset(&s, 0, sizeof(s));
    if (ring == NULL)
        return s;

    uint64_t h = atomic_load_explicit(&ring->head, memory_order_acquire);
    uint64_t t = tail_index(atomic_load_explicit(&ring->tail, memory_order_acquire));
    s.pushes = atomic_load_explicit(&ring->pushes, memory_order_relaxed);
    s.pops = atomic_load_explicit(&ring->pops, memory_order_relaxed);
    s.overflow = atomic_load_explicit(&ring->overflow, memory_order_relaxed);
    s.evicted = atomic_load_explicit(&ring->evicted, memory_order_relaxed);
    s.underflow = atomic_load_explicit(&ring->underflow, memory_order_relaxed);
    s.wraps = atomic_load_explicit(&ring->wraps, memory_order_relaxed);
    s.depth = (h >= t) ? (size_t)(h - t) : 0;
    s.capacity = ring->capacity;
    s.policy = ring->policy;
    return s;
}

const char *aud_overflow_policy_name(aud_overflow_policy_t policy)
{
    switch (policy) {
    case AUD_OVERFLOW_DROP_OLDEST:
        return "DROP_OLDEST";
    case AUD_OVERFLOW_REJECT:
        return "REJECT";
    case AUD_OVERFLOW_COUNT:
    default:
        return COMMON_UNKNOWN_TAG;
    }
}
