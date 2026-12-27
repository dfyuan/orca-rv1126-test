#include "cam_seq.h"

#include "../common/mono_clock.h"

#include <string.h>

/* Mock CAM HAL (WP-S3-CAM-04, design.md §3.7).
 *
 * Records every HAL call in caller-provided bounded history and returns either
 * the default result (CAM_HAL_OK) or the first matching injected result. Fault
 * injection covers HAL failure and timeout simulation via CAM_HAL_TIMEOUT;
 * there is no timing value or register access here. */

static cam_hal_result_t mock_step(void *ctx, size_t step_index, const cam_step_t *step)
{
    cam_hal_mock_t *mock = (cam_hal_mock_t *)ctx;
    if (mock == NULL || step == NULL)
        return CAM_HAL_FAIL;

    mock->calls++;
    cam_hal_result_t result = mock->default_result;
    for (size_t i = 0u; i < mock->fault_count; ++i) {
        cam_hal_mock_fault_t *fault = &mock->faults[i];
        if (fault->remaining == 0u)
            continue;
        if (!fault->any_step && fault->step_index != step_index)
            continue;
        result = fault->result;
        if (fault->remaining != CAM_HAL_MOCK_FOREVER)
            fault->remaining--;
        break;
    }

    if (mock->history != NULL && mock->history_cap > 0u) {
        cam_hal_mock_record_t *rec = &mock->history[mock->history_head];
        rec->index = step_index;
        rec->op = step->op;
        rec->target = step->target;
        rec->payload = step->payload;
        rec->source = step->source;
        rec->result = result;
        rec->sim_ts_ns = mono_clock_ns();

        mock->history_head = (mock->history_head + 1u) % mock->history_cap;
        if (mock->history_count < mock->history_cap)
            mock->history_count++;
        else
            mock->dropped++;
    } else {
        mock->dropped++;
    }
    return result;
}

static const cam_hal_ops_t s_mock_ops = { .step = mock_step };

const cam_hal_ops_t *cam_hal_mock_ops(void)
{
    return &s_mock_ops;
}

cam_status_t cam_hal_mock_init(cam_hal_mock_t *mock, cam_hal_mock_record_t *history,
                               size_t history_cap, cam_hal_mock_fault_t *faults,
                               size_t fault_cap)
{
    if (mock == NULL)
        return CAM_ERR_INVALID_ARG;
    if ((history_cap > 0u && history == NULL) || (fault_cap > 0u && faults == NULL))
        return CAM_ERR_INVALID_ARG;

    memset(mock, 0, sizeof(*mock));
    mock->history = history;
    mock->history_cap = history_cap;
    mock->faults = faults;
    mock->fault_cap = fault_cap;
    mock->default_result = CAM_HAL_OK;
    return CAM_OK;
}

cam_status_t cam_hal_mock_inject(cam_hal_mock_t *mock, size_t step_index, bool any_step,
                                 cam_hal_result_t result, uint32_t times)
{
    if (mock == NULL || (unsigned)result >= (unsigned)CAM_HAL_RESULT_COUNT || times == 0u)
        return CAM_ERR_INVALID_ARG;
    if (mock->faults == NULL || mock->fault_count >= mock->fault_cap)
        return CAM_ERR_FULL;

    cam_hal_mock_fault_t *fault = &mock->faults[mock->fault_count++];
    fault->step_index = any_step ? 0u : step_index;
    fault->any_step = any_step;
    fault->result = result;
    fault->remaining = times;
    return CAM_OK;
}

void cam_hal_mock_clear_injections(cam_hal_mock_t *mock)
{
    if (mock != NULL)
        mock->fault_count = 0u;
}

size_t cam_hal_mock_history_count(const cam_hal_mock_t *mock)
{
    return (mock != NULL) ? mock->history_count : 0u;
}

const cam_hal_mock_record_t *cam_hal_mock_history_at(const cam_hal_mock_t *mock,
                                                     size_t index)
{
    if (mock == NULL || mock->history == NULL || mock->history_cap == 0u ||
        index >= mock->history_count)
        return NULL;
    size_t oldest = (mock->history_head + mock->history_cap - mock->history_count) %
                    mock->history_cap;
    return &mock->history[(oldest + index) % mock->history_cap];
}

uint64_t cam_hal_mock_dropped(const cam_hal_mock_t *mock)
{
    return (mock != NULL) ? mock->dropped : 0u;
}

uint64_t cam_hal_mock_calls(const cam_hal_mock_t *mock)
{
    return (mock != NULL) ? mock->calls : 0u;
}
