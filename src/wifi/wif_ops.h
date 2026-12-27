#ifndef WIF_OPS_H
#define WIF_OPS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/fault_inject.h"
#include "wif_cred.h"

/* Radio driver abstraction (design.md §7.1, A-WIF-01: SDIO host + bcmdhd is
 * the baseline guess; the real module is UNK-WIF-05, so the slice never binds
 * to a specific driver beyond this vtable).
 *
 * `connect` receives the opaque credential blob as loaded from storage. The
 * implementation consumes the bytes and must not log or copy them out of this
 * call (REQ-WIF-04, R-7). Failures return a status; the result of the connect
 * attempt itself is reported asynchronously through wif_sm_connect_result(). */

typedef enum {
    WIF_LINK_STATUS_UNKNOWN = 0,
    WIF_LINK_STATUS_DOWN,
    WIF_LINK_STATUS_UP,
    WIF_LINK_STATUS_COUNT
} wif_link_status_t;

typedef struct {
    common_status_t (*scan)(void *ctx);
    common_status_t (*connect)(void *ctx, const wif_cred_blob_t *cred);
    common_status_t (*disconnect)(void *ctx);
    common_status_t (*get_status)(void *ctx, wif_link_status_t *out);
} wif_ops_t;

common_status_t wif_ops_valid(const wif_ops_t *ops);

/* ---------- Host mock ops (wif_ops_mock.c) ---------- */

typedef struct {
    uint64_t scan_calls;
    uint64_t connect_calls;
    uint64_t disconnect_calls;
    uint64_t status_calls;
    size_t last_cred_len; /* length only, never the bytes */
    fault_inject_point_t connect_point;
    fault_inject_point_t disconnect_point;
    fault_inject_point_t status_point;
    wif_link_status_t status;
    wif_ops_t ops;
} wif_ops_mock_t;

/* Records calls, never logs credential bytes. Fault points embedded:
 * wif.ops.connect / wif.ops.disconnect / wif.ops.status. */
common_status_t wif_ops_mock_init(wif_ops_mock_t *mock, wif_link_status_t status);
const wif_ops_t *wif_ops_mock_ops(wif_ops_mock_t *mock);

#endif
