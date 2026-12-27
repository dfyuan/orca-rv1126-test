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
 * discards it (torn). No entry leaves the queue half-written. */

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
        slots[i].ts_ns = 0;
        slots[i].seq = 0;
        slots[i].raw_len = 0;
        slots[i].copy_len = 0;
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
       so reclaiming it is the DROP_OLDEST policy. */
    if (used >= (uint64_t)q->capacity)
        (void)atomic_fetch_add_explicit(&q->dropped_oldest, 1, memory_order_relaxed);

    size_t idx = (size_t)(head % (uint64_t)q->capacity);
    imu_slot_t *slot = &q->slots[idx];
    size_t copy_len = (raw_len < q->slot_bytes) ? raw_len : q->slot_bytes;
    uint64_t raw_len64 = (uint64_t)raw_len;
    uint64_t copy_len64 = (uint64_t)copy_len;

    atomic_store_explicit(&slot->token, 0, memory_order_relaxed);
    memcpy(q->payload + idx * q->slot_bytes, raw, copy_len);
    slot->ts_ns = ts_ns;
    slot->seq = head;
    slot->raw_len = (raw_len64 > UINT32_MAX) ? UINT32_MAX : (uint32_t)raw_len64;
    slot->copy_len = (copy_len64 > UINT32_MAX) ? UINT32_MAX : (uint32_t)copy_len64;
    atomic_store_explicit(&slot->token, (uint_fast64_t)(head + 1), memory_order_release);
    atomic_store_explicit(&q->head, head + 1, memory_order_release);

    (void)atomic_fetch_add_explicit(&q->pushed, 1, memory_order_relaxed);
    if (used + 1 > q->high_water)
        q->high_water = used + 1;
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

        uint64_t ts_ns = slot->ts_ns;
        uint64_t seq = slot->seq;
        uint32_t raw_len = slot->raw_len;
        size_t copy_len = (size_t)slot->copy_len;
        if (copy_len > q->slot_bytes)
            copy_len = q->slot_bytes;
        memcpy(buf, q->payload + idx * q->slot_bytes, copy_len);

        if (atomic_load_explicit(&slot->token, memory_order_acquire) != expect) {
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
