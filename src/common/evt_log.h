#ifndef EVT_LOG_H
#define EVT_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common_types.h"
#include "mono_clock.h"

/* Structured event log (REQ-SYS-06): bounded ring of fixed-size lines plus a
 * text formatter. Storage medium/capacity is UNK-SYS-06, so the ring lives in
 * caller-provided memory sized at init; this file embeds no capacity default. */

typedef enum {
    EVT_MOD_COMMON = 0,
    EVT_MOD_LED,
    EVT_MOD_CAM,
    EVT_MOD_AUD,
    EVT_MOD_IMU,
    EVT_MOD_WIF,
    EVT_MOD_USB,
    EVT_MOD_BAT,
    EVT_MOD_COUNT
} evt_module_t;

typedef struct {
    uint64_t seq;      /* monotonic emit order, never reused */
    uint64_t ts_ns;    /* mono_clock_ns() at emit; MONO_CLOCK_NS_UNSET if none installed */
    evt_module_t module;
    uint32_t event_id; /* module-local step/decision id */
    fault_code_t fault;
    uint32_t arg0;
    uint32_t arg1;
} evt_log_line_t;

typedef struct {
    evt_log_line_t *storage;
    size_t capacity;
    size_t head;   /* next write slot */
    size_t count;  /* retained lines, <= capacity */
    uint64_t next_seq;
    uint64_t emitted;
    uint64_t dropped; /* oldest lines overwritten while the ring was full */
} evt_log_t;

void evt_log_init(evt_log_t *log, evt_log_line_t *storage, size_t capacity);

/* Appends one line. On a full ring the oldest line is overwritten (bounded, no
 * allocation) and counted in dropped. Returns false on invalid registry/module/
 * fault arguments, leaving the ring unchanged. */
bool evt_log_emit(evt_log_t *log, evt_module_t module, uint32_t event_id,
                  fault_code_t fault, uint32_t arg0, uint32_t arg1);

size_t evt_log_count(const evt_log_t *log);
/* index 0 = oldest retained line; NULL when out of range. */
const evt_log_line_t *evt_log_at(const evt_log_t *log, size_t index);
uint64_t evt_log_dropped(const evt_log_t *log);

/* Renders one line as key=value text. Returns the length written (excluding NUL),
 * 0 on invalid arguments. Output is always NUL-terminated when buf_len > 0. */
size_t evt_log_format(const evt_log_line_t *line, char *buf, size_t buf_len);
const char *evt_module_name(evt_module_t module);

#endif
