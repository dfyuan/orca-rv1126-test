#include "evt_log.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

void evt_log_init(evt_log_t *log, evt_log_line_t *storage, size_t capacity)
{
    if (log == NULL)
        return;
    memset(log, 0, sizeof(*log));
    if (storage == NULL || capacity == 0)
        return;
    log->storage = storage;
    log->capacity = capacity;
}

static bool log_usable(const evt_log_t *log)
{
    return log != NULL && log->storage != NULL && log->capacity > 0;
}

bool evt_log_emit(evt_log_t *log, evt_module_t module, uint32_t event_id,
                  fault_code_t fault, uint32_t arg0, uint32_t arg1)
{
    if (!log_usable(log))
        return false;
    if ((unsigned)module >= (unsigned)EVT_MOD_COUNT)
        return false;
    if ((unsigned)fault >= (unsigned)FAULT_COUNT)
        return false;

    evt_log_line_t *slot = &log->storage[log->head];
    slot->seq = log->next_seq++;
    slot->ts_ns = mono_clock_ns();
    slot->module = module;
    slot->event_id = event_id;
    slot->fault = fault;
    slot->arg0 = arg0;
    slot->arg1 = arg1;

    log->emitted++;
    log->head = (log->head + 1) % log->capacity;
    if (log->count < log->capacity) {
        log->count++;
    } else {
        /* Ring was full: the slot just written held the oldest line. */
        log->dropped++;
    }
    return true;
}

size_t evt_log_count(const evt_log_t *log)
{
    if (!log_usable(log))
        return 0;
    return log->count;
}

const evt_log_line_t *evt_log_at(const evt_log_t *log, size_t index)
{
    if (!log_usable(log) || index >= log->count)
        return NULL;
    size_t oldest = (log->head + log->capacity - log->count) % log->capacity;
    return &log->storage[(oldest + index) % log->capacity];
}

uint64_t evt_log_dropped(const evt_log_t *log)
{
    if (!log_usable(log))
        return 0;
    return log->dropped;
}

const char *evt_module_name(evt_module_t module)
{
    static const char *const names[EVT_MOD_COUNT] = {
        [EVT_MOD_COMMON] = "common", [EVT_MOD_LED] = "led", [EVT_MOD_CAM] = "cam",
        [EVT_MOD_AUD] = "aud",       [EVT_MOD_IMU] = "imu", [EVT_MOD_WIF] = "wif",
        [EVT_MOD_USB] = "usb",       [EVT_MOD_BAT] = "bat",
    };
    if ((unsigned)module >= (unsigned)EVT_MOD_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[module];
}

size_t evt_log_format(const evt_log_line_t *line, char *buf, size_t buf_len)
{
    if (line == NULL || buf == NULL || buf_len == 0)
        return 0;

    char ts[32];
    if (line->ts_ns == MONO_CLOCK_NS_UNSET)
        snprintf(ts, sizeof(ts), "%s", COMMON_UNKNOWN_TAG);
    else
        snprintf(ts, sizeof(ts), "%" PRIu64, line->ts_ns);

    int n = snprintf(buf, buf_len,
                     "seq=%" PRIu64 " ts_ns=%s mod=%s evt=%" PRIu32 " fault=%s a0=%" PRIu32 " a1=%" PRIu32,
                     line->seq, ts, evt_module_name(line->module), line->event_id,
                     fault_code_name(line->fault), line->arg0, line->arg1);
    if (n < 0) {
        buf[0] = '\0';
        return 0;
    }
    if ((size_t)n >= buf_len)
        return buf_len - 1;
    return (size_t)n;
}
