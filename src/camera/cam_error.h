#ifndef CAM_ERROR_H
#define CAM_ERROR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"

/* CAM slice error codes and provenance labels (WP-S3-CAM-01, design.md §3.5).
 *
 * CAM-specific codes carry the meanings named in design.md §3.5:
 *   CAM_ERR_SCHEMA          missing field / empty value not marked UNKNOWN
 *   CAM_ERR_ORDER           step order violates the configured sequence model
 *   CAM_ERR_SOURCE          numeric value has no provenance label
 *   CAM_ERR_UNKNOWN_OP      step op outside cam_step_op_t
 *   CAM_ERR_PROFILE_VERSION profile version does not match the expected one
 *   CAM_ERR_HAL             HAL step failed after the configured retry budget
 * No hardware value, register, delay or retry count is defined in this file.
 */

typedef enum {
    CAM_OK = 0,
    CAM_ERR_INVALID_ARG,
    CAM_ERR_SCHEMA,
    CAM_ERR_ORDER,
    CAM_ERR_SOURCE,
    CAM_ERR_UNKNOWN_OP,
    CAM_ERR_PROFILE_VERSION,
    CAM_ERR_HAL,
    CAM_ERR_NOT_CONFIGURED,
    CAM_ERR_FULL,
    CAM_ERR_UNKNOWN_EVENT,
    CAM_ERR_COUNT
} cam_status_t;

/* Classification of the provenance label stored on profile/step fields.
 * Baseline references are K:path:line strings; UNK-* and P-* tags are
 * placeholders until the referenced item is closed (unknowns.md). */
typedef enum {
    CAM_SOURCE_KIND_UNMARKED = 0, /* NULL or empty string */
    CAM_SOURCE_KIND_UNKNOWN_TAG,  /* COMMON_UNKNOWN_TAG */
    CAM_SOURCE_KIND_UNK_TAG,      /* UNK-<MOD>-nn */
    CAM_SOURCE_KIND_PROPOSED_TAG, /* P-<MOD>-nn */
    CAM_SOURCE_KIND_BASELINE,     /* K:... (path:line) */
    CAM_SOURCE_KIND_OTHER,        /* non-empty external/source label */
    CAM_SOURCE_KIND_COUNT
} cam_source_kind_t;

const char *cam_status_name(cam_status_t status);
const char *cam_source_kind_name(cam_source_kind_t kind);
cam_source_kind_t cam_source_classify(const char *label);

/* True when a token explicitly marks an unsourced placeholder (UNKNOWN, UNK-*
 * or P-*). Empty/NULL is never a marker: schema validation treats an empty
 * field as an error until it is tagged UNKNOWN. */
bool cam_token_marks_unknown(const char *token);

/* Shared source rules used by both profile validation and CSV generation so
 * the two paths cannot drift:
 *   cam_source_is_sourced: label is K:<path>:<line> or another external source
 *                          (CAM_SOURCE_KIND_BASELINE/OTHER).
 *   cam_source_metadata_ok: non-empty value/source pair where an unknown value
 *                          token is always accepted, and a concrete value
 *                          requires a sourced label. */
bool cam_source_is_sourced(const char *label);
bool cam_source_metadata_ok(const char *value, const char *source);

#endif
