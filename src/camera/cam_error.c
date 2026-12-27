#include "cam_error.h"

#include "cam_profile.h"

#include <string.h>

const char *cam_status_name(cam_status_t status)
{
    static const char *const names[CAM_ERR_COUNT] = {
        [CAM_OK] = "OK",
        [CAM_ERR_INVALID_ARG] = "INVALID_ARG",
        [CAM_ERR_SCHEMA] = "SCHEMA",
        [CAM_ERR_ORDER] = "ORDER",
        [CAM_ERR_SOURCE] = "SOURCE",
        [CAM_ERR_UNKNOWN_OP] = "UNKNOWN_OP",
        [CAM_ERR_PROFILE_VERSION] = "PROFILE_VERSION",
        [CAM_ERR_HAL] = "HAL",
        [CAM_ERR_NOT_CONFIGURED] = "NOT_CONFIGURED",
        [CAM_ERR_FULL] = "FULL",
        [CAM_ERR_UNKNOWN_EVENT] = "UNKNOWN_EVENT",
    };
    if ((unsigned)status >= (unsigned)CAM_ERR_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[status];
}

const char *cam_source_kind_name(cam_source_kind_t kind)
{
    static const char *const names[CAM_SOURCE_KIND_COUNT] = {
        [CAM_SOURCE_KIND_UNMARKED] = "UNMARKED",
        [CAM_SOURCE_KIND_UNKNOWN_TAG] = "UNKNOWN",
        [CAM_SOURCE_KIND_UNK_TAG] = "UNK",
        [CAM_SOURCE_KIND_PROPOSED_TAG] = "PROPOSED",
        [CAM_SOURCE_KIND_BASELINE] = "BASELINE",
        [CAM_SOURCE_KIND_OTHER] = "OTHER",
    };
    if ((unsigned)kind >= (unsigned)CAM_SOURCE_KIND_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[kind];
}

bool cam_token_marks_unknown(const char *token)
{
    if (token == NULL || token[0] == '\0')
        return false;
    if (strcmp(token, COMMON_UNKNOWN_TAG) == 0)
        return true;
    return strncmp(token, "UNK-", 4) == 0 || strncmp(token, "P-", 2) == 0;
}

cam_source_kind_t cam_source_classify(const char *label)
{
    if (label == NULL || label[0] == '\0')
        return CAM_SOURCE_KIND_UNMARKED;
    if (strcmp(label, COMMON_UNKNOWN_TAG) == 0)
        return CAM_SOURCE_KIND_UNKNOWN_TAG;
    if (strncmp(label, "K:", 2) == 0)
        return CAM_SOURCE_KIND_BASELINE;
    if (strncmp(label, "UNK-", 4) == 0)
        return CAM_SOURCE_KIND_UNK_TAG;
    if (strncmp(label, "P-", 2) == 0)
        return CAM_SOURCE_KIND_PROPOSED_TAG;
    return CAM_SOURCE_KIND_OTHER;
}

const char *cam_step_op_name(cam_step_op_t op)
{
    switch (op) {
    case CAM_STEP_POWER_RAIL:
        return "power_rail";
    case CAM_STEP_CLOCK:
        return "clock";
    case CAM_STEP_RESET_RELEASE:
        return "reset_release";
    case CAM_STEP_I2C_INIT_WRITE:
        return "i2c_init_write";
    case CAM_STEP_STREAM_START:
        return "stream_start";
    case CAM_STEP_COUNT:
    default:
        return COMMON_UNKNOWN_TAG;
    }
}

static bool nonempty(const char *s)
{
    return s != NULL && s[0] != '\0';
}

bool cam_source_is_sourced(const char *source)
{
    cam_source_kind_t kind = cam_source_classify(source);
    return kind == CAM_SOURCE_KIND_BASELINE || kind == CAM_SOURCE_KIND_OTHER;
}

bool cam_source_metadata_ok(const char *value, const char *source)
{
    if (!nonempty(value) || !nonempty(source))
        return false;
    if (cam_token_marks_unknown(value))
        return true;
    return cam_source_is_sourced(source);
}

static cam_status_t validate_ns_value(const cam_ns_value_t *v)
{
    if (v == NULL)
        return CAM_ERR_SCHEMA;
    if (v->known) {
        if (v->ns == CAM_NS_VALUE_UNSET || v->unknown_ref != NULL)
            return CAM_ERR_SCHEMA;
        return CAM_OK;
    }
    if (v->ns != CAM_NS_VALUE_UNSET)
        return CAM_ERR_SCHEMA;
    return cam_token_marks_unknown(v->unknown_ref) ? CAM_OK : CAM_ERR_SCHEMA;
}

static cam_status_t validate_u32_value(const cam_u32_value_t *v)
{
    if (v == NULL)
        return CAM_ERR_SCHEMA;
    if (v->known) {
        if (v->value == CAM_U32_VALUE_UNSET || v->unknown_ref != NULL)
            return CAM_ERR_SCHEMA;
        return CAM_OK;
    }
    if (v->value != CAM_U32_VALUE_UNSET)
        return CAM_ERR_SCHEMA;
    return cam_token_marks_unknown(v->unknown_ref) ? CAM_OK : CAM_ERR_SCHEMA;
}

static cam_status_t validate_step(const cam_step_t *step)
{
    if (step == NULL)
        return CAM_ERR_SCHEMA;
    if ((unsigned)step->op >= (unsigned)CAM_STEP_COUNT)
        return CAM_ERR_UNKNOWN_OP;

    /* Empty string fields are only allowed as an explicit unknown marker. */
    if (!nonempty(step->target) || !nonempty(step->payload))
        return CAM_ERR_SCHEMA;
    if (!nonempty(step->source))
        return CAM_ERR_SOURCE;

    cam_status_t st = validate_ns_value(&step->delay);
    if (st != CAM_OK)
        return st;
    st = validate_ns_value(&step->timeout);
    if (st != CAM_OK)
        return st;
    st = validate_u32_value(&step->arg0);
    if (st != CAM_OK)
        return st;
    st = validate_u32_value(&step->arg1);
    if (st != CAM_OK)
        return st;

    bool has_known_numeric = step->delay.known || step->timeout.known ||
                             step->arg0.known || step->arg1.known;
    if (has_known_numeric && !cam_source_is_sourced(step->source))
        return CAM_ERR_SOURCE;
    return CAM_OK;
}

bool cam_profile_version_known(uint32_t version)
{
    return version != CAM_PROFILE_VERSION_UNSET;
}

cam_status_t cam_profile_validate(const cam_profile_t *profile)
{
    if (profile == NULL)
        return CAM_ERR_INVALID_ARG;

    if (!nonempty(profile->profile_id))
        return CAM_ERR_SCHEMA;
    if (!nonempty(profile->sensor) || !nonempty(profile->driver_tag))
        return CAM_ERR_SCHEMA;
    if (!nonempty(profile->sensor_source) || !nonempty(profile->driver_source) ||
        !nonempty(profile->profile_source))
        return CAM_ERR_SOURCE;
    if (!cam_source_metadata_ok(profile->sensor, profile->sensor_source) ||
        !cam_source_metadata_ok(profile->driver_tag, profile->driver_source))
        return CAM_ERR_SOURCE;

    if (profile->step_count == 0u || profile->steps == NULL)
        return CAM_ERR_SCHEMA;
    if (profile->param_count > 0u && profile->params == NULL)
        return CAM_ERR_SCHEMA;

    for (size_t i = 0; i < profile->param_count; ++i) {
        const cam_param_t *p = &profile->params[i];
        if (!nonempty(p->name) || !nonempty(p->value))
            return CAM_ERR_SCHEMA;
        if (!nonempty(p->source))
            return CAM_ERR_SOURCE;
        if (!cam_source_metadata_ok(p->value, p->source))
            return CAM_ERR_SOURCE;
    }

    for (size_t i = 0; i < profile->step_count; ++i) {
        cam_status_t st = validate_step(&profile->steps[i]);
        if (st != CAM_OK)
            return st;
    }
    return CAM_OK;
}
