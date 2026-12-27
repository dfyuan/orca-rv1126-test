#include "wif_ops.h"

#include <string.h>

common_status_t wif_ops_valid(const wif_ops_t *ops)
{
    if (ops == NULL || ops->scan == NULL || ops->connect == NULL || ops->disconnect == NULL ||
        ops->get_status == NULL)
        return COMMON_ERR_INVALID_ARG;
    return COMMON_OK;
}

/* ---------- Mock ops ---------- */

static void point_reset(fault_inject_point_t *p, const char *name)
{
    memset(p, 0, sizeof(*p));
    p->name = name;
    p->code = FAULT_HAL;
    p->armed = false;
}

static common_status_t status_from_fault(fault_code_t code)
{
    switch (code) {
    case FAULT_NONE:
        return COMMON_OK;
    case FAULT_INVALID_ARG:
        return COMMON_ERR_INVALID_ARG;
    case FAULT_NOT_CONFIGURED:
        return COMMON_ERR_NOT_CONFIGURED;
    default:
        return COMMON_ERR_IO; /* backend/NACK failure (ADR-17, P-WIF-04) */
    }
}

static common_status_t mock_scan(void *ctx)
{
    wif_ops_mock_t *mock = ctx;
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    mock->scan_calls++;
    return COMMON_OK;
}

static common_status_t mock_connect(void *ctx, const wif_cred_blob_t *cred)
{
    wif_ops_mock_t *mock = ctx;
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    mock->connect_calls++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->connect_point, &code))
        return status_from_fault(code);

    common_status_t check = wif_cred_blob_check(cred);
    if (check != COMMON_OK)
        return check;

    mock->last_cred_len = cred->len; /* length only; content stays opaque */
    return COMMON_OK;
}

static common_status_t mock_disconnect(void *ctx)
{
    wif_ops_mock_t *mock = ctx;
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    mock->disconnect_calls++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->disconnect_point, &code))
        return status_from_fault(code);
    return COMMON_OK;
}

static common_status_t mock_get_status(void *ctx, wif_link_status_t *out)
{
    wif_ops_mock_t *mock = ctx;
    if (mock == NULL || out == NULL)
        return COMMON_ERR_INVALID_ARG;
    mock->status_calls++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->status_point, &code))
        return status_from_fault(code);

    *out = mock->status;
    return COMMON_OK;
}

common_status_t wif_ops_mock_init(wif_ops_mock_t *mock, wif_link_status_t status)
{
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(mock, 0, sizeof(*mock));
    point_reset(&mock->connect_point, "wif.ops.connect");
    point_reset(&mock->disconnect_point, "wif.ops.disconnect");
    point_reset(&mock->status_point, "wif.ops.status");
    mock->status = status;
    mock->ops.scan = mock_scan;
    mock->ops.connect = mock_connect;
    mock->ops.disconnect = mock_disconnect;
    mock->ops.get_status = mock_get_status;
    return COMMON_OK;
}

const wif_ops_t *wif_ops_mock_ops(wif_ops_mock_t *mock)
{
    if (mock == NULL)
        return NULL;
    return &mock->ops;
}
