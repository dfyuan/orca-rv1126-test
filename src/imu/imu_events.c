#include "imu_types.h"

#include <inttypes.h>
#include <stdio.h>

#include "../common/mono_clock.h"

/* IMU-02 event engine (thread side) + IMU-04 serialization.
 *
 * Placeholder event table (A-IMU-01): IMU_EVT_DATA_READY for every accepted
 * report and IMU_EVT_MOTION as the one example event. The motion rule is not
 * sourced (threshold = UNK-IMU-06), so it is injected as a caller classifier;
 * with no classifier installed IMU_EVT_MOTION never fires. */

/* ---------- Serialization (IMU-04) ---------- */

const char *imu_event_type_name(imu_event_type_t type)
{
    switch (type) {
    case IMU_EVT_DATA_READY:
        return "DATA_READY";
    case IMU_EVT_MOTION:
        return "MOTION";
    default:
        return COMMON_UNKNOWN_TAG;
    }
}

size_t imu_evt_format(const imu_evt_t *evt, char *buf, size_t buf_len)
{
    if (evt == NULL || buf == NULL || buf_len == 0)
        return 0;

    char ts[32];
    if (evt->ts_ns == MONO_CLOCK_NS_UNSET)
        snprintf(ts, sizeof(ts), "%s", COMMON_UNKNOWN_TAG);
    else
        snprintf(ts, sizeof(ts), "%" PRIu64, evt->ts_ns);

    int n = snprintf(buf, buf_len, "type=%s ts_ns=%s seq=%" PRIu64 " report_seq=%" PRIu64
                     " raw_len=%" PRIu32,
                     imu_event_type_name(evt->type), ts, evt->seq, evt->report_seq,
                     evt->raw_len);
    if (n < 0) {
        buf[0] = '\0';
        return 0;
    }
    if ((size_t)n >= buf_len)
        return buf_len - 1;
    return (size_t)n;
}

static void put_le64(uint8_t *dst, uint64_t value)
{
    for (unsigned i = 0; i < 8u; i++)
        dst[i] = (uint8_t)((value >> (8u * i)) & 0xFFu);
}

static void put_le32(uint8_t *dst, uint32_t value)
{
    for (unsigned i = 0; i < 4u; i++)
        dst[i] = (uint8_t)((value >> (8u * i)) & 0xFFu);
}

size_t imu_evt_encode(const imu_evt_t *evt, uint8_t *buf, size_t buf_len)
{
    if (evt == NULL || buf == NULL || buf_len < (size_t)IMU_EVT_WIRE_BYTES)
        return 0;
    if ((unsigned)evt->type < 1u || (unsigned)evt->type >= (unsigned)IMU_EVT_COUNT)
        return 0;

    buf[0] = (uint8_t)IMU_EVT_WIRE_VERSION;
    buf[1] = (uint8_t)evt->type;
    buf[2] = 0;
    buf[3] = 0;
    put_le64(&buf[4], evt->ts_ns);
    put_le64(&buf[12], evt->seq);
    put_le64(&buf[20], evt->report_seq);
    put_le32(&buf[28], evt->raw_len);
    return (size_t)IMU_EVT_WIRE_BYTES;
}

/* ---------- Event engine ---------- */

imu_status_t imu_evt_engine_init(imu_evt_engine_t *eng, imu_evt_sink_fn sink, void *sink_ctx,
                                 imu_motion_fn motion_fn, void *motion_ctx)
{
    if (eng == NULL)
        return IMU_ERR_INVALID_ARG;
    eng->sink = sink;
    eng->sink_ctx = sink_ctx;
    eng->motion_fn = motion_fn;
    eng->motion_ctx = motion_ctx;
    eng->next_seq = 0;
    eng->stats.reports = 0;
    eng->stats.data_ready = 0;
    eng->stats.motion = 0;
    return IMU_OK;
}

imu_status_t imu_evt_engine_on_report(imu_evt_engine_t *eng, const imu_report_t *rep)
{
    if (eng == NULL || rep == NULL || rep->raw == NULL)
        return IMU_ERR_INVALID_ARG;

    uint64_t raw_len = (uint64_t)rep->raw_len;
    imu_evt_t evt;
    evt.ts_ns = rep->ts_ns;
    evt.report_seq = rep->seq;
    evt.raw_len = (raw_len > UINT32_MAX) ? UINT32_MAX : (uint32_t)raw_len;

    evt.type = IMU_EVT_DATA_READY;
    evt.seq = eng->next_seq++;
    eng->stats.reports++;
    eng->stats.data_ready++;
    if (eng->sink != NULL)
        eng->sink(eng->sink_ctx, &evt);

    if (eng->motion_fn != NULL && eng->motion_fn(eng->motion_ctx, rep->raw, rep->raw_len)) {
        evt.type = IMU_EVT_MOTION;
        evt.seq = eng->next_seq++;
        eng->stats.motion++;
        if (eng->sink != NULL)
            eng->sink(eng->sink_ctx, &evt);
    }
    return IMU_OK;
}

/* ---------- Thread-side consumer ---------- */

imu_status_t imu_consumer_init(imu_consumer_t *c, imu_queue_t *queue,
                               const imu_report_cfg_t *report_cfg, imu_evt_engine_t *engine,
                               uint8_t *scratch, size_t scratch_len, evt_log_t *log)
{
    if (c == NULL || queue == NULL || engine == NULL)
        return IMU_ERR_INVALID_ARG;

    imu_status_t cfg_st = imu_report_cfg_valid(report_cfg);
    if (cfg_st != IMU_OK)
        return cfg_st;

    if (queue->slots == NULL || queue->payload == NULL || queue->capacity == 0 ||
        queue->slot_bytes == 0)
        return IMU_ERR_NOT_CONFIGURED;
    if (report_cfg->report_len > queue->slot_bytes)
        return IMU_ERR_INVALID_ARG;
    if (scratch == NULL || scratch_len < queue->slot_bytes)
        return IMU_ERR_INVALID_ARG;

    c->queue = queue;
    c->report_cfg = *report_cfg;
    c->engine = engine;
    c->log = log;
    c->scratch = scratch;
    c->scratch_len = scratch_len;
    c->overflow_seen = atomic_load_explicit(&queue->dropped_oldest, memory_order_relaxed);
    c->stats.records = 0;
    c->stats.parse.parsed_ok = 0;
    c->stats.parse.err_len = 0;
    c->stats.parse.err_field = 0;
    return IMU_OK;
}

imu_status_t imu_process(imu_consumer_t *c)
{
    if (c == NULL || c->queue == NULL || c->engine == NULL || c->scratch == NULL)
        return IMU_ERR_INVALID_ARG;

    /* Overflow is counted by the producer; surface the delta here so it is
       observable on the thread side even when the queue is already empty. */
    uint64_t dropped = atomic_load_explicit(&c->queue->dropped_oldest, memory_order_relaxed);
    if (dropped != c->overflow_seen) {
        uint64_t delta = dropped - c->overflow_seen;
        c->overflow_seen = dropped;
        if (c->log != NULL)
            (void)evt_log_emit(c->log, EVT_MOD_IMU, (uint32_t)IMU_LOG_QUEUE_OVERFLOW,
                               FAULT_OVERFLOW,
                               (delta > UINT32_MAX) ? UINT32_MAX : (uint32_t)delta,
                               (dropped > UINT32_MAX) ? UINT32_MAX : (uint32_t)dropped);
    }

    imu_q_rec_t rec;
    imu_status_t st = imu_queue_pop(c->queue, &rec, c->scratch, c->scratch_len);
    if (st != IMU_OK)
        return st;

    c->stats.records++;

    /* The stored bytes are copy_len; raw_len is the length the top half was
       handed. Compare raw_len so a report longer than the slot is rejected as a
       length error instead of being read from a truncated buffer. */
    imu_report_t rep;
    st = imu_report_parse(c->scratch, (size_t)rec.raw_len, rec.ts_ns, rec.seq, &c->report_cfg,
                          &rep, &c->stats.parse);
    if (st != IMU_OK) {
        if (c->log != NULL && (st == IMU_ERR_LEN || st == IMU_ERR_FIELD))
            (void)evt_log_emit(c->log, EVT_MOD_IMU,
                               (st == IMU_ERR_LEN) ? (uint32_t)IMU_LOG_PARSE_DROP_LEN
                                                   : (uint32_t)IMU_LOG_PARSE_DROP_FIELD,
                               FAULT_HAL, rec.raw_len, 0);
        return st;
    }

    return imu_evt_engine_on_report(c->engine, &rep);
}
