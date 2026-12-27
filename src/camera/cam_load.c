#include "cam_load.h"

#include "cam_seq.h"

#include <string.h>

/* Profile loader / built-in fallback / trace export (WP-S3-CAM-05,
 * design.md §3.1/§3.5, REQ-CAM-10/11).
 *
 * The built-in fallback is a placeholder-only profile: every numeric field is
 * UNSET and every value string is UNKNOWN/UNK-*. It exists so a load failure
 * has a deterministic, schema-valid object to point at; it is not a product
 * default and carries no sensor selection or timing value. */

static const cam_param_t s_default_params[] = {
    { .name = "resolution", .value = COMMON_UNKNOWN_TAG, .source = "UNK-CAM-09" },
    { .name = "frame_rate", .value = COMMON_UNKNOWN_TAG, .source = "UNK-CAM-09" },
    { .name = "bitrate", .value = COMMON_UNKNOWN_TAG, .source = "UNK-CAM-09" },
    { .name = "format", .value = COMMON_UNKNOWN_TAG, .source = "UNK-CAM-09" },
};

static const cam_step_t s_default_steps[] = {
    {
        .op = CAM_STEP_POWER_RAIL,
        .target = COMMON_UNKNOWN_TAG,
        .payload = COMMON_UNKNOWN_TAG,
        .delay = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .timeout = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .arg0 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .arg1 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .source = "UNK-CAM-06",
    },
    {
        .op = CAM_STEP_CLOCK,
        .target = COMMON_UNKNOWN_TAG,
        .payload = COMMON_UNKNOWN_TAG,
        .delay = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .timeout = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .arg0 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .arg1 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .source = "UNK-CAM-06",
    },
    {
        .op = CAM_STEP_RESET_RELEASE,
        .target = COMMON_UNKNOWN_TAG,
        .payload = COMMON_UNKNOWN_TAG,
        .delay = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .timeout = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .arg0 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .arg1 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .source = "UNK-CAM-06",
    },
    {
        .op = CAM_STEP_I2C_INIT_WRITE,
        .target = COMMON_UNKNOWN_TAG,
        .payload = COMMON_UNKNOWN_TAG,
        .delay = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .timeout = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .arg0 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .arg1 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .source = "UNK-CAM-06",
    },
    {
        .op = CAM_STEP_STREAM_START,
        .target = COMMON_UNKNOWN_TAG,
        .payload = COMMON_UNKNOWN_TAG,
        .delay = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .timeout = { .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = "UNK-CAM-07" },
        .arg0 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .arg1 = { .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = "UNK-CAM-08" },
        .source = "UNK-CAM-06",
    },
};

static const cam_profile_t s_default_profile = {
    .profile_id = "cam-default-placeholder",
    .version = CAM_PROFILE_VERSION_UNSET,
    .sensor = COMMON_UNKNOWN_TAG,
    .sensor_source = "UNK-CAM-06",
    .driver_tag = COMMON_UNKNOWN_TAG,
    .driver_source = "UNK-CAM-06",
    .profile_source = "UNK-CAM-06",
    .steps = s_default_steps,
    .step_count = sizeof(s_default_steps) / sizeof(s_default_steps[0]),
    .params = s_default_params,
    .param_count = sizeof(s_default_params) / sizeof(s_default_params[0]),
};

const cam_profile_t *cam_profile_default(void)
{
    return &s_default_profile;
}

static cam_status_t fallback(cam_load_result_t *out, cam_status_t cause)
{
    out->profile = &s_default_profile;
    out->fallback = true;
    out->cause = cause;
    return cause;
}

cam_status_t cam_profile_load(const cam_profile_t *candidate, uint32_t expected_version,
                              cam_load_result_t *out)
{
    if (out == NULL)
        return CAM_ERR_INVALID_ARG;
    if (candidate == NULL)
        return fallback(out, CAM_ERR_INVALID_ARG);
    if (expected_version == CAM_PROFILE_VERSION_UNSET)
        return fallback(out, CAM_ERR_NOT_CONFIGURED);

    cam_status_t st = cam_profile_validate(candidate);
    if (st != CAM_OK)
        return fallback(out, st);

    if (candidate->version != expected_version)
        return fallback(out, CAM_ERR_PROFILE_VERSION);

    st = cam_order_validate(NULL, candidate->steps, candidate->step_count, NULL);
    if (st != CAM_OK)
        return fallback(out, st);

    out->profile = candidate;
    out->fallback = false;
    out->cause = CAM_OK;
    return CAM_OK;
}

cam_status_t cam_trace_export(const cam_load_result_t *load, cam_trace_record_t *out)
{
    if (load == NULL || out == NULL)
        return CAM_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    if (load->profile == NULL)
        return CAM_ERR_NOT_CONFIGURED;

    const cam_profile_t *p = load->profile;
    out->profile_id = p->profile_id;
    out->version_known = p->version != CAM_PROFILE_VERSION_UNSET;
    out->version = p->version;
    out->sensor = p->sensor;
    out->sensor_source = p->sensor_source;
    out->driver_tag = p->driver_tag;
    out->driver_source = p->driver_source;
    out->profile_source = p->profile_source;
    out->steps = p->steps;
    out->step_count = p->step_count;
    out->params = p->params;
    out->param_count = p->param_count;
    out->fallback = load->fallback;
    out->cause = load->cause;
    return CAM_OK;
}
