#include "cam_seq.h"

/* Order validator and finite retry policy (WP-S3-CAM-03, design.md §3.3/§3.5,
 * A-CAM-01, P-CAM-03).
 *
 * The order model is operation-only and configurable through cam_order_rule_t;
 * the built-in rule is the proposed A-CAM-01 sequence. No time value, retry
 * count or hardware value is embedded in this file. */

static const cam_order_entry_t s_default_order[] = {
    { .op = CAM_STEP_POWER_RAIL, .repeatable = true, .required = true },
    { .op = CAM_STEP_CLOCK, .repeatable = true, .required = true },
    { .op = CAM_STEP_RESET_RELEASE, .repeatable = true, .required = true },
    { .op = CAM_STEP_I2C_INIT_WRITE, .repeatable = true, .required = true },
    { .op = CAM_STEP_STREAM_START, .repeatable = false, .required = true },
};

static const cam_order_rule_t s_default_rule = {
    .entries = s_default_order,
    .entry_count = sizeof(s_default_order) / sizeof(s_default_order[0]),
};

const cam_order_rule_t *cam_order_default_rule(void)
{
    return &s_default_rule;
}

static cam_status_t order_error(cam_order_report_t *report, size_t index,
                                cam_step_op_t observed, cam_step_op_t expected,
                                bool missing_required)
{
    if (report != NULL) {
        report->index = index;
        report->observed = observed;
        report->expected = expected;
        report->missing_required = missing_required;
    }
    return CAM_ERR_ORDER;
}

static bool rule_well_formed(const cam_order_rule_t *rule)
{
    if (rule->entries == NULL || rule->entry_count == 0u ||
        rule->entry_count > (size_t)CAM_STEP_COUNT)
        return false;
    for (size_t i = 0u; i < rule->entry_count; ++i) {
        cam_step_op_t op = rule->entries[i].op;
        if ((unsigned)op >= (unsigned)CAM_STEP_COUNT)
            return false;
        for (size_t j = 0u; j < i; ++j) {
            if (rule->entries[j].op == op)
                return false;
        }
    }
    return true;
}

static bool rule_rank(const cam_order_rule_t *rule, cam_step_op_t op, size_t *rank)
{
    for (size_t i = 0u; i < rule->entry_count; ++i) {
        if (rule->entries[i].op == op) {
            *rank = i;
            return true;
        }
    }
    return false;
}

cam_status_t cam_order_validate(const cam_order_rule_t *rule, const cam_step_t *steps,
                                size_t step_count, cam_order_report_t *report)
{
    if (report != NULL) {
        report->index = 0u;
        report->observed = CAM_STEP_COUNT;
        report->expected = CAM_STEP_COUNT;
        report->missing_required = false;
    }
    if (steps == NULL && step_count > 0u)
        return CAM_ERR_INVALID_ARG;

    const cam_order_rule_t *r = (rule != NULL) ? rule : &s_default_rule;
    if (!rule_well_formed(r))
        return CAM_ERR_INVALID_ARG;

    if (step_count == 0u) {
        for (size_t i = 0u; i < r->entry_count; ++i) {
            if (r->entries[i].required)
                return order_error(report, 0u, CAM_STEP_COUNT,
                                   r->entries[i].op, true);
        }
        return CAM_OK;
    }

    bool seen[CAM_STEP_COUNT] = { false };
    bool have_last = false;
    size_t last_rank = 0u;

    for (size_t i = 0u; i < step_count; ++i) {
        cam_step_op_t op = steps[i].op;
        if ((unsigned)op >= (unsigned)CAM_STEP_COUNT)
            return CAM_ERR_UNKNOWN_OP;

        size_t rank = 0u;
        if (!rule_rank(r, op, &rank)) {
            /* Op exists in the enum but this configured model excludes it. */
            cam_step_op_t expected = have_last ? r->entries[last_rank].op : CAM_STEP_COUNT;
            return order_error(report, i, op, expected, false);
        }

        if (have_last) {
            if (rank < last_rank)
                return order_error(report, i, op, r->entries[last_rank].op, false);
            if (rank == last_rank && !r->entries[rank].repeatable)
                return order_error(report, i, op, op, false);
        }

        if (!have_last || rank > last_rank) {
            size_t first = have_last ? last_rank + 1u : 0u;
            for (size_t k = first; k < rank; ++k) {
                if (r->entries[k].required && !seen[r->entries[k].op])
                    return order_error(report, i, op, r->entries[k].op, true);
            }
        }

        seen[op] = true;
        last_rank = rank;
        have_last = true;
    }

    if (have_last) {
        for (size_t k = last_rank + 1u; k < r->entry_count; ++k) {
            if (r->entries[k].required && !seen[r->entries[k].op])
                return order_error(report, step_count, CAM_STEP_COUNT,
                                   r->entries[k].op, true);
        }
    }
    return CAM_OK;
}

cam_status_t cam_retry_policy_valid(const cam_retry_policy_t *policy)
{
    if (policy == NULL || !policy->configured)
        return CAM_ERR_NOT_CONFIGURED;
    if (policy->max_retries == CAM_RETRY_UNSET)
        return CAM_ERR_INVALID_ARG;
    return CAM_OK;
}

const char *cam_hal_result_name(cam_hal_result_t result)
{
    switch (result) {
    case CAM_HAL_OK:
        return "OK";
    case CAM_HAL_FAIL:
        return "FAIL";
    case CAM_HAL_TIMEOUT:
        return "TIMEOUT";
    case CAM_HAL_UNSUPPORTED:
        return "UNSUPPORTED";
    case CAM_HAL_RESULT_COUNT:
    default:
        return COMMON_UNKNOWN_TAG;
    }
}
