#include "wif_cred.h"

#include <string.h>

/* Host mock credential store (REQ-WIF-04). Blob lives only in caller RAM.
 * Fault points are embedded (tests arm them directly):
 *   wif.cred.load / wif.cred.save / wif.cred.erase */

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

static common_status_t mock_load(void *ctx, wif_cred_blob_t *out)
{
    wif_cred_mock_t *mock = ctx;
    if (mock == NULL || out == NULL || out->bytes == NULL || out->cap == 0)
        return COMMON_ERR_INVALID_ARG;
    mock->loads++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->load_point, &code))
        return status_from_fault(code);
    if (!mock->present || mock->len > out->cap)
        return COMMON_ERR_NOT_FOUND;

    memcpy(out->bytes, mock->storage, mock->len);
    out->len = mock->len;
    return COMMON_OK;
}

static common_status_t mock_save(void *ctx, const wif_cred_blob_t *in)
{
    wif_cred_mock_t *mock = ctx;
    if (mock == NULL || in == NULL || in->bytes == NULL || in->len == 0 || in->len > in->cap)
        return COMMON_ERR_INVALID_ARG;
    mock->saves++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->save_point, &code))
        return status_from_fault(code);
    if (in->len > mock->cap)
        return COMMON_ERR_FULL;

    memcpy(mock->storage, in->bytes, in->len);
    mock->len = in->len;
    mock->present = true;
    return COMMON_OK;
}

static common_status_t mock_erase(void *ctx)
{
    wif_cred_mock_t *mock = ctx;
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    mock->erases++;

    fault_code_t code = FAULT_NONE;
    if (fault_inject_check(&mock->erase_point, &code))
        return status_from_fault(code);

    volatile uint8_t *p = mock->storage;
    for (size_t i = 0; i < mock->cap; ++i)
        p[i] = 0;
    mock->len = 0;
    mock->present = false;
    return COMMON_OK;
}

common_status_t wif_cred_mock_init(wif_cred_mock_t *mock, uint8_t *storage, size_t cap,
                                   const uint8_t *canary, size_t canary_len)
{
    if (mock == NULL)
        return COMMON_ERR_INVALID_ARG;
    memset(mock, 0, sizeof(*mock));
    if (storage == NULL || cap == 0)
        return COMMON_ERR_INVALID_ARG;

    mock->storage = storage;
    mock->cap = cap;
    mock->canary = canary;
    mock->canary_len = (canary != NULL) ? canary_len : 0;
    point_reset(&mock->load_point, "wif.cred.load");
    point_reset(&mock->save_point, "wif.cred.save");
    point_reset(&mock->erase_point, "wif.cred.erase");
    mock->ops.load = mock_load;
    mock->ops.save = mock_save;
    mock->ops.erase = mock_erase;
    return COMMON_OK;
}

const wif_cred_ops_t *wif_cred_mock_ops(wif_cred_mock_t *mock)
{
    if (mock == NULL)
        return NULL;
    return &mock->ops;
}

size_t wif_cred_mock_scan(const wif_cred_mock_t *mock, const void *buf, size_t len)
{
    if (mock == NULL || mock->canary == NULL || mock->canary_len == 0)
        return 0;
    return wif_cred_canary_scan(buf, len, mock->canary, mock->canary_len);
}

bool wif_cred_mock_present(const wif_cred_mock_t *mock)
{
    return (mock != NULL) && mock->present;
}
