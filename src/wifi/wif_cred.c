#include "wif_cred.h"

/* Opaque credential store helpers (REQ-WIF-04). Deliberately free of any log
 * dependency: this translation unit has no way to emit blob bytes. */

common_status_t wif_cred_ops_valid(const wif_cred_ops_t *ops)
{
    if (ops == NULL || ops->load == NULL || ops->save == NULL || ops->erase == NULL)
        return COMMON_ERR_INVALID_ARG;
    return COMMON_OK;
}

void wif_cred_store_init(wif_cred_store_t *store, const wif_cred_ops_t *ops, void *ctx)
{
    if (store == NULL)
        return;
    store->ops = ops;
    store->ctx = ctx;
    store->load_ops = 0;
    store->save_ops = 0;
    store->erase_ops = 0;
}

common_status_t wif_cred_blob_check(const wif_cred_blob_t *blob)
{
    if (blob == NULL || blob->bytes == NULL || blob->cap == 0)
        return COMMON_ERR_INVALID_ARG;
    if (blob->len == 0 || blob->len > blob->cap)
        return COMMON_ERR_INVALID_ARG;
    return COMMON_OK;
}

common_status_t wif_cred_store_load(wif_cred_store_t *store, wif_cred_blob_t *out)
{
    if (store == NULL || wif_cred_ops_valid(store->ops) != COMMON_OK)
        return COMMON_ERR_NOT_CONFIGURED;
    if (out == NULL || out->bytes == NULL || out->cap == 0)
        return COMMON_ERR_INVALID_ARG;

    out->len = 0;
    store->load_ops++;
    common_status_t st = store->ops->load(store->ctx, out);
    if (st != COMMON_OK)
        return st;
    return wif_cred_blob_check(out);
}

common_status_t wif_cred_store_save(wif_cred_store_t *store, const wif_cred_blob_t *in)
{
    if (store == NULL || wif_cred_ops_valid(store->ops) != COMMON_OK)
        return COMMON_ERR_NOT_CONFIGURED;
    common_status_t check = wif_cred_blob_check(in);
    if (check != COMMON_OK)
        return check;

    store->save_ops++;
    return store->ops->save(store->ctx, in);
}

common_status_t wif_cred_store_erase(wif_cred_store_t *store)
{
    if (store == NULL || wif_cred_ops_valid(store->ops) != COMMON_OK)
        return COMMON_ERR_NOT_CONFIGURED;

    store->erase_ops++;
    return store->ops->erase(store->ctx);
}

void wif_cred_blob_wipe(wif_cred_blob_t *blob)
{
    if (blob == NULL)
        return;
    if (blob->bytes != NULL) {
        volatile uint8_t *p = blob->bytes;
        for (size_t i = 0; i < blob->cap; ++i)
            p[i] = 0;
    }
    blob->len = 0;
}

size_t wif_cred_canary_scan(const void *buf, size_t len, const uint8_t *canary,
                            size_t canary_len)
{
    if (buf == NULL || canary == NULL || canary_len == 0 || len < canary_len)
        return 0;

    const uint8_t *hay = buf;
    size_t hits = 0;
    for (size_t i = 0; i + canary_len <= len; ++i) {
        size_t j = 0;
        while (j < canary_len && hay[i + j] == canary[j])
            j++;
        if (j == canary_len)
            hits++;
    }
    return hits;
}
