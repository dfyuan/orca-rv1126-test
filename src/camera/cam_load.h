#ifndef CAM_LOAD_H
#define CAM_LOAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "cam_profile.h"

/* Profile loading, fallback and traceability export
 * (WP-S3-CAM-05, design.md §3.1/§3.5, REQ-CAM-10/11).
 *
 * Loading validates schema/source labels, the A-CAM-01 order rule and the
 * expected version. Any failure selects the built-in placeholder profile and
 * reports the original error code; no default hardware value is invented.
 * The built-in profile is a schema-valid skeleton whose every numeric field is
 * UNKNOWN/UNK-* and whose version is CAM_PROFILE_VERSION_UNSET. */

typedef struct {
    const cam_profile_t *profile; /* candidate on success, built-in on fallback */
    bool fallback;                /* true when the built-in default was selected */
    cam_status_t cause;           /* CAM_OK on success, else original failure */
} cam_load_result_t;

const cam_profile_t *cam_profile_default(void);

/*   CAM_OK                    candidate passed validation and matched version
 *   CAM_ERR_NOT_CONFIGURED    expected_version == CAM_PROFILE_VERSION_UNSET
 *   CAM_ERR_PROFILE_VERSION   candidate version differs from expected version
 *   CAM_ERR_SCHEMA/SOURCE/UNKNOWN_OP/ORDER  validation failure from candidate
 *   CAM_ERR_INVALID_ARG       NULL candidate/out
 * `out` always points at the built-in default with fallback=true on failure. */
cam_status_t cam_profile_load(const cam_profile_t *candidate, uint32_t expected_version,
                              cam_load_result_t *out);

/* Traceability export (REQ-CAM-10): exposes profile/version/sensor/driver/
 * source labels plus step/param tables so initialization and parameter sets
 * are readable without guessing. All pointers are borrowed from the profile. */
typedef struct {
    const char *profile_id;
    bool version_known;
    uint32_t version;
    const char *sensor;
    const char *sensor_source;
    const char *driver_tag;
    const char *driver_source;
    const char *profile_source;
    const cam_step_t *steps;
    size_t step_count;
    const cam_param_t *params;
    size_t param_count;
    bool fallback;
    cam_status_t cause;
} cam_trace_record_t;

cam_status_t cam_trace_export(const cam_load_result_t *load, cam_trace_record_t *out);

#endif
