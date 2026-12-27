#ifndef WIF_CRED_H
#define WIF_CRED_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "../common/fault_inject.h"

/* Credential storage interface (REQ-WIF-04, design.md §7.1 / §7.4).
 *
 * The credential is an opaque byte blob: nothing in this slice parses a
 * passphrase, and there is no default credential or built-in key anywhere in
 * this module. Blob capacity is caller-supplied (P-WIF-03 is a placeholder, not
 * an embedded size). No function here formats, logs or otherwise emits blob
 * bytes; the only text this module deals with is status codes.
 */

typedef struct {
    uint8_t *bytes; /* caller-owned storage; never printed */
    size_t len;     /* bytes in use */
    size_t cap;     /* storage size (P-WIF-03: caller config) */
} wif_cred_blob_t;

/* Backing store contract. Implementations must not log `in`/`out` bytes.
 * Failures are reported as COMMON_ERR_* (a backend/NACK failure is
 * COMMON_ERR_BLOCKED, see wif_types.h note) and never as stored plaintext. */
typedef struct {
    common_status_t (*load)(void *ctx, wif_cred_blob_t *out);
    common_status_t (*save)(void *ctx, const wif_cred_blob_t *in);
    common_status_t (*erase)(void *ctx);
} wif_cred_ops_t;

typedef struct {
    const wif_cred_ops_t *ops;
    void *ctx;
    uint64_t load_ops;
    uint64_t save_ops;
    uint64_t erase_ops;
} wif_cred_store_t;

common_status_t wif_cred_ops_valid(const wif_cred_ops_t *ops);
void wif_cred_store_init(wif_cred_store_t *store, const wif_cred_ops_t *ops, void *ctx);

/* Blob shape check: non-NULL bytes, len in [1, cap]. */
common_status_t wif_cred_blob_check(const wif_cred_blob_t *blob);

/* Thin wrappers that count operations. They add no policy of their own: the
 * store owner decides when a credential may be written or erased (design.md
 * §7.4: erase precedes returning to UNPROVISIONED). */
common_status_t wif_cred_store_load(wif_cred_store_t *store, wif_cred_blob_t *out);
common_status_t wif_cred_store_save(wif_cred_store_t *store, const wif_cred_blob_t *in);
common_status_t wif_cred_store_erase(wif_cred_store_t *store);

/* Overwrites the blob bytes in place (volatile stores, not elidable) and sets
 * len = 0; bytes/cap stay so the buffer can be reused. */
void wif_cred_blob_wipe(wif_cred_blob_t *blob);

/* secret_canary check (design.md §7.7, R-7): counts occurrences of caller-
 * supplied marker bytes in a buffer. Tests place the canary inside a blob and
 * prove that logs/dumps never contain it. Returns 0 for invalid arguments. */
size_t wif_cred_canary_scan(const void *buf, size_t len, const uint8_t *canary,
                            size_t canary_len);

/* ---------- Host mock store (wif_cred_mock.c, REQ-WIF-04 / UT-WIF-02) ---------- */

/* In-memory store for host tests: the blob lives only in caller-provided RAM,
 * never in a file. `canary` is a test marker (borrowed), scanned against every
 * buffer a test wants to prove clean via wif_cred_mock_scan(). */
typedef struct {
    uint8_t *storage;
    size_t cap;
    size_t len;
    bool present;
    const uint8_t *canary;
    size_t canary_len;
    fault_inject_point_t load_point;
    fault_inject_point_t save_point;
    fault_inject_point_t erase_point;
    uint64_t loads;
    uint64_t saves;
    uint64_t erases;
    wif_cred_ops_t ops;
} wif_cred_mock_t;

/* Returns COMMON_ERR_INVALID_ARG when mock is NULL or storage/cap is unusable. */
common_status_t wif_cred_mock_init(wif_cred_mock_t *mock, uint8_t *storage, size_t cap,
                                   const uint8_t *canary, size_t canary_len);
const wif_cred_ops_t *wif_cred_mock_ops(wif_cred_mock_t *mock);

/* Canary hits in an arbitrary buffer (e.g. rendered evt_log lines). */
size_t wif_cred_mock_scan(const wif_cred_mock_t *mock, const void *buf, size_t len);
bool wif_cred_mock_present(const wif_cred_mock_t *mock);

#endif
