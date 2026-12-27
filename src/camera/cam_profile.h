#ifndef CAM_PROFILE_H
#define CAM_PROFILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../common/common_types.h"
#include "cam_error.h"

/* CAM profile data model (WP-S3-CAM-01, design.md §3, ADR-05, A-CAM-01).
 *
 * Provenance rules:
 *   - The reference sensor shape is the ov4689@36 example only:
 *       K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:837-864
 *     (clocks :840, supplies :846-848, pwdn-gpios :849, data-lanes :860);
 *     it is not a product selection (UNK-CAM-06, ADR-05).
 *   - No register address/value, lane count, clock frequency, delay, pulse,
 *     timeout, retry count, resolution, frame rate, bitrate, exposure or gain
 *     has a literal default here. Unsourced fields stay unknown and are tagged
 *     with an UNK-* reference (UNK-CAM-07/08/09).
 *   - A known numeric field must carry a non-placeholder provenance label on
 *     its step/row; format and ordering checks live in cam_error.c and
 *     cam_seq.c respectively.
 */

#define CAM_PROFILE_VERSION_UNSET UINT32_MAX
#define CAM_NS_VALUE_UNSET UINT64_MAX
#define CAM_U32_VALUE_UNSET UINT32_MAX

/* Step operations in the A-CAM-01 order model (design.md §3.3):
 * power rail -> clock -> reset/pwdn release -> I2C init writes -> stream start.
 * The order validator accepts a caller-supplied rule; this enum only names
 * the operations. No time or register value is encoded by the order. */
typedef enum {
    CAM_STEP_POWER_RAIL = 0,
    CAM_STEP_CLOCK,
    CAM_STEP_RESET_RELEASE,
    CAM_STEP_I2C_INIT_WRITE,
    CAM_STEP_STREAM_START,
    CAM_STEP_COUNT
} cam_step_op_t;

/* Numeric time field (delay after step / step timeout). Invariants:
 *   known  => ns != CAM_NS_VALUE_UNSET and unknown_ref == NULL
 *   !known => ns == CAM_NS_VALUE_UNSET and unknown_ref is an UNK-* or
 *             UNKNOWN/P-* tag (for example UNK-CAM-07)
 * A zero/absent value is never assumed. */
typedef struct {
    bool known;
    uint64_t ns;
    const char *unknown_ref;
} cam_ns_value_t;

/* Opaque 32-bit operand slot used for the init-write token pair. The slice
 * never interprets it as a sensor register address or value; the real HAL
 * adapter maps the tokens (UNK-CAM-08). Invariants:
 *   known  => value != CAM_U32_VALUE_UNSET and unknown_ref == NULL
 *   !known => value == CAM_U32_VALUE_UNSET and unknown_ref is an UNK-* or
 *             UNKNOWN/P-* tag. */
typedef struct {
    bool known;
    uint32_t value;
    const char *unknown_ref;
} cam_u32_value_t;

typedef struct {
    cam_step_op_t op;
    const char *target;  /* symbolic operand (rail/clock/line/token); required */
    const char *payload; /* opaque textual argument or UNKNOWN; required */
    cam_ns_value_t delay;   /* post-step delay; UNK-CAM-07 when unknown */
    cam_ns_value_t timeout; /* completion timeout; UNK-CAM-07 when unknown */
    cam_u32_value_t arg0;   /* opaque init token 0; UNK-CAM-08 when unknown */
    cam_u32_value_t arg1;   /* opaque init token 1; UNK-CAM-08 when unknown */
    const char *source;     /* provenance for any known numeric field */
} cam_step_t;

/* Profile-level metadata parameter (resolution/frame rate/bitrate/...).
 * These are CAM-02 performance placeholders, never defaults; empty values are
 * rejected until tagged UNKNOWN/UNK-*. */
typedef struct {
    const char *name;
    const char *value;
    const char *source;
} cam_param_t;

typedef struct {
    const char *profile_id;
    uint32_t version; /* compared by cam_profile_load(); UNSET for fallback */
    const char *sensor;
    const char *sensor_source;
    const char *driver_tag;
    const char *driver_source;
    const char *profile_source;
    const cam_step_t *steps;
    size_t step_count;
    const cam_param_t *params; /* optional metadata rows */
    size_t param_count;
} cam_profile_t;

/* Schema/source validation (WP-S3-CAM-01):
 *   CAM_OK                 all required fields present and provenance rules hold
 *   CAM_ERR_INVALID_ARG    profile is NULL
 *   CAM_ERR_UNKNOWN_OP     step op outside cam_step_op_t
 *   CAM_ERR_SCHEMA         missing/empty field or unknown numeric value that is
 *                          explicit UNKNOWN/UNK-* or P-* marker
 *   CAM_ERR_SOURCE         source label empty, or a known numeric value has a
 *                          placeholder/unknown source rather than a real label
 * Order is validated separately by cam_order_validate() (WP-S3-CAM-03). */
cam_status_t cam_profile_validate(const cam_profile_t *profile);

/* True when version is a concrete profile version (not CAM_PROFILE_VERSION_UNSET).
 * UNSET is only the built-in placeholder/fallback version (cam_load.c); CSV
 * profile rows and load candidates are rejected when the version is UNSET. */
bool cam_profile_version_known(uint32_t version);

const char *cam_step_op_name(cam_step_op_t op);

/* CSV -> C table generator (WP-S3-CAM-02, no external dependency).
 * Schema (comments start with '#', blank lines ignored):
 *   record,op,...
 *   profile,<id>,<version>,<sensor>,<sensor_source>,<driver_tag>,
 *           <driver_source>,<profile_source>
 *   param,<name>,<value>,<source>
 *   step,<op>,<target>,<payload>,<delay>,<timeout>,<arg0>,<arg1>,<source>
 * Numeric cells accept decimal digits or an unknown token (UNKNOWN, UNK-* or
 * P-* tokens).
 * The generator writes a compilable C source fragment (static tables plus one
 * cam_profile_t definition) into `out`. It rejects malformed CSV, missing
 * required fields, unknown ops and unknown numeric values without an unknown
 * token. Returns CAM_ERR_FULL when the output buffer is too small. */
cam_status_t cam_profile_gen_c(const char *csv, char *out, size_t out_cap,
                               size_t *out_len);

#endif
