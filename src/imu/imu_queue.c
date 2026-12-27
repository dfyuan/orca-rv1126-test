#include "imu_types.h"

#include <string.h>

/* IMU-03 bounded queue: single-producer (top half) / single-consumer (thread
 * side), drop-oldest when full (REQ-IMU-06), all storage caller-provided.
 *
 * Indices are free-running _Atomic counters, not modulo indices: head owns the
 * least significant side (producer), tail the consumer. A push never waits for
 * the consumer; when the producer laps it, the overwritten entry has already
 * been counted in dropped_oldest and the consumer discards it (stale_skipped)
 * or, if it was copying the slot at that moment, the post-copy token re-check
 * discards it (torn). No entry leaves the queue half-written.
 *
 * Slot rewrite is a seqlock-style token protocol valid on weak memory:
 *   producer: token=0 relaxed -> release fence -> payload memcpy + metadata
 *             relaxed stores -> token=seq+1 release -> head=seq+1 release
 *   consumer: token acquire check -> metadata relaxed loads + payload memcpy
 *             -> acquire fence -> token relaxed re-check
 * The producer's release fence orders the token=0 store before every payload
 * and metadata write; the release token store pairs with the consumer's
 * acquire token load; the consumer's acquire fence orders the copy before the
 * re-check, so a lap by the producer is always observed as a changed token.
 * Payload bytes stay plain memory (seqlock convention): a copy racing a rewrite
 * is discarded, never parsed. Metadata are relaxed atomics so there is no C11
 * data race and no 64-bit tear on 32-bit targets.
 *
 * dropped_oldest is approximate: the producer counts a reclaim before the
 * overwrite takes effect, so a pop that completes concurrently for the same
 * slot is counted in both dropped_oldest and popped (never in stale_skipped or
 * torn for that entry). The counters are per-side statistics, not a partition. */

imu_status_t imu_queue_init(imu_queue_t *q, imu_slot_t *slots, uint8_t *payload,
                            size_t slot_bytes, size_t capacity)
{
    if (q == NULL || slots == NULL || payload == NULL || slot_bytes == 0 || capacity == 0)
        return IMU_ERR_INVALID_ARG;

    q->slots = slots;
    q->payload = payload;
    q->slot_bytes = slot_bytes;
    q->capacity = capacity;
    for (size_t i = 0; i < capacity; i++) {
        atomic_init(&slots[i].token, 0);
        atomic_init(&slots[i].ts_ns, 0);
        atomic_init(&slots[i].seq, 0);
        atomic_init(&slots[i].raw_len, 0);
        atomic_init(&slots[i].copy_len, 0);
    }
    atomic_init(&q->head, 0);
    atomic_init(&q->tail, 0);
    atomic_init(&q->pushed, 0);
    atomic_init(&q->dropped_oldest, 0);
    q->high_water = 0;
    q->popped = 0;
    q->stale_skipped = 0;
    q->torn = 0;
    return IMU_OK;
}

imu_status_t imu_queue_push(imu_queue_t *q, uint64_t ts_ns, const uint8_t *raw, size_t raw_len)
{
    if (q == NULL || q->slots == NULL || q->payload == NULL || q->capacity == 0 ||
        q->slot_bytes == 0)
        return IMU_ERR_NOT_CONFIGURED;
    if (raw == NULL)
        return IMU_ERR_INVALID_ARG;

    uint64_t head = atomic_load_explicit(&q->head, memory_order_relaxed);
    uint64_t tail = atomic_load_explicit(&q->tail, memory_order_acquire);
    uint64_t used = head - tail; /* the consumer never passes head */

    /* Full or already lapped: this write index holds the oldest unread entry,
       so reclaiming it is the DROP_OLDEST policy. The count is approximate: it
       is taken before the overwrite below, so a pop that completes concurrently
       for this same slot is counted in both dropped_oldest and popped. */
    if (used >= (uint64_t)q->capacity)
        (void)atomic_fetch_add_explicit(&q->dropped_oldest, 1, memory_order_relaxed);

    size_t idx = (size_t)(head % (uint64_t)q->capacity);
    imu_slot_t *slot = &q->slots[idx];
    size_t copy_len = (raw_len < q->slot_bytes) ? raw_len : q->slot_bytes;
    uint64_t raw_len64 = (uint64_t)raw_len;
    uint64_t copy_len64 = (uint64_t)copy_len;

    atomic_store_explicit(&slot->token, 0, memory_order_relaxed);
    /* Publish token=0 before any payload/metadata rewrite (weak memory). */
    atomic_thread_fence(memory_order_release);
    memcpy(q->payload + idx * q->slot_bytes, raw, copy_len);
    atomic_store_explicit(&slot->ts_ns, ts_ns, memory_order_relaxed);
    atomic_store_explicit(&slot->seq, head, memory_order_relaxed);
    atomic_store_explicit(&slot->raw_len,
                          (raw_len64 > UINT32_MAX) ? UINT32_MAX : (uint32_t)raw_len64,
                          memory_order_relaxed);
    atomic_store_explicit(&slot->copy_len,
                          (copy_len64 > UINT32_MAX) ? UINT32_MAX : (uint32_t)copy_len64,
                          memory_order_relaxed);
    atomic_store_explicit(&slot->token, (uint_fast64_t)(head + 1), memory_order_release);
    atomic_store_explicit(&q->head, head + 1, memory_order_release);

    (void)atomic_fetch_add_explicit(&q->pushed, 1, memory_order_relaxed);
    /* Occupancy after this push is min(used + 1, capacity): a full or lapped
       queue stays at capacity because the oldest slot was reclaimed in place.
       used = head - tail keeps growing while the consumer lags, so it must be
       clamped here to keep high_water a true max occupancy. */
    uint64_t capacity = (uint64_t)q->capacity;
    uint64_t occupancy = (used >= capacity) ? capacity : used + 1;
    if (occupancy > q->high_water)
        q->high_water = occupancy;
    return IMU_OK;
}

imu_status_t imu_queue_pop(imu_queue_t *q, imu_q_rec_t *rec_out, uint8_t *buf, size_t buf_len)
{
    if (q == NULL || rec_out == NULL || buf == NULL)
        return IMU_ERR_INVALID_ARG;
    if (q->slots == NULL || q->payload == NULL || q->capacity == 0 || q->slot_bytes == 0)
        return IMU_ERR_NOT_CONFIGURED;
    if (buf_len < q->slot_bytes)
        return IMU_ERR_INVALID_ARG;

    uint64_t capacity = (uint64_t)q->capacity;
    uint64_t tail = atomic_load_explicit(&q->tail, memory_order_relaxed);

    for (;;) {
        uint64_t head = atomic_load_explicit(&q->head, memory_order_acquire);
        if (tail >= head)
            break;

        /* Entries older than head - capacity were counted in dropped_oldest by
           the producer when it lapped them; skipping them is not a new drop. */
        uint64_t oldest = (head > capacity) ? (head - capacity) : 0;
        if (tail < oldest) {
            q->stale_skipped += oldest - tail;
            tail = oldest;
        }

        size_t idx = (size_t)(tail % capacity);
        imu_slot_t *slot = &q->slots[idx];
        uint_fast64_t expect = (uint_fast64_t)(tail + 1);

        if (atomic_load_explicit(&slot->token, memory_order_acquire) != expect) {
            q->stale_skipped++;
            tail++;
            continue;
        }

        uint64_t ts_ns = atomic_load_explicit(&slot->ts_ns, memory_order_relaxed);
        uint64_t seq = atomic_load_explicit(&slot->seq, memory_order_relaxed);
        uint32_t raw_len = atomic_load_explicit(&slot->raw_len, memory_order_relaxed);
        size_t copy_len = (size_t)atomic_load_explicit(&slot->copy_len, memory_order_relaxed);
        if (copy_len > q->slot_bytes)
            copy_len = q->slot_bytes;
        memcpy(buf, q->payload + idx * q->slot_bytes, copy_len);

        /* Keep the copy before the re-check so a producer lap is seen. */
        atomic_thread_fence(memory_order_acquire);
        if (atomic_load_explicit(&slot->token, memory_order_relaxed) != expect) {
            /* The producer lapped this slot while it was being copied. */
            q->torn++;
            tail++;
            continue;
        }

        rec_out->ts_ns = ts_ns;
        rec_out->seq = seq;
        rec_out->raw_len = raw_len;
        rec_out->copy_len = (uint32_t)copy_len;
        atomic_store_explicit(&q->tail, tail + 1, memory_order_release);
        q->popped++;
        return IMU_OK;
    }

    atomic_store_explicit(&q->tail, tail, memory_order_release);
    return IMU_ERR_EMPTY;
}
