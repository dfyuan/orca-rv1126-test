#include "watchdog_policy.h"

/* Timeout consistency shared by configure/validate/decide: a known timeout must
 * be a real configured value, an unknown one must stay UNSET. */
static common_status_t timeout_fields_valid(bool timeout_known, uint64_t timeout_ns)
{
    if (timeout_known) {
        if (timeout_ns == 0 || timeout_ns == WATCHDOG_TIMEOUT_UNSET)
            return COMMON_ERR_INVALID_ARG;
    } else if (timeout_ns != WATCHDOG_TIMEOUT_UNSET) {
        return COMMON_ERR_INVALID_ARG;
    }
    return COMMON_OK;
}

watchdog_policy_t watchdog_policy_default(void)
{
    watchdog_policy_t policy = {
        .enabled = true,
        .timeout_known = false,
        .timeout_ns = WATCHDOG_TIMEOUT_UNSET,
        .unknown_ref = WATCHDOG_UNKNOWN_REF,
    };
    return policy;
}

const char *watchdog_action_name(watchdog_action_t action)
{
    static const char *const names[WATCHDOG_ACTION_COUNT] = {
        [WATCHDOG_ACTION_DISABLED] = "DISABLED",
        [WATCHDOG_ACTION_NOT_CONFIGURED] = "NOT_CONFIGURED",
        [WATCHDOG_ACTION_ARM] = "ARM",
    };
    if ((unsigned)action >= (unsigned)WATCHDOG_ACTION_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[action];
}

common_status_t watchdog_policy_configure(watchdog_policy_t *p, const watchdog_config_t *cfg)
{
    if (p == NULL || cfg == NULL)
        return COMMON_ERR_INVALID_ARG;
    common_status_t valid = timeout_fields_valid(cfg->timeout_known, cfg->timeout_ns);
    if (valid != COMMON_OK)
        return valid;
    p->enabled = cfg->enabled;
    p->timeout_known = cfg->timeout_known;
    p->timeout_ns = cfg->timeout_ns;
    p->unknown_ref = cfg->timeout_known ? NULL : WATCHDOG_UNKNOWN_REF;
    return COMMON_OK;
}

common_status_t watchdog_policy_validate(const watchdog_policy_t *p)
{
    if (p == NULL)
        return COMMON_ERR_INVALID_ARG;
    return timeout_fields_valid(p->timeout_known, p->timeout_ns);
}

common_status_t watchdog_policy_decide(const watchdog_policy_t *p, watchdog_action_t *action)
{
    if (p == NULL || action == NULL)
        return COMMON_ERR_INVALID_ARG;
    common_status_t valid = timeout_fields_valid(p->timeout_known, p->timeout_ns);
    if (valid != COMMON_OK)
        return valid;
    if (!p->enabled)
        *action = WATCHDOG_ACTION_DISABLED;
    else if (!p->timeout_known)
        *action = WATCHDOG_ACTION_NOT_CONFIGURED;
    else
        *action = WATCHDOG_ACTION_ARM;
    return COMMON_OK;
}

fault_inject_point_t *watchdog_policy_hook(fault_inject_registry_t *reg)
{
    return fault_inject_register(reg, WATCHDOG_INJECT_TIMEOUT);
}

bool watchdog_policy_expired(const watchdog_policy_t *p, fault_inject_point_t *hook,
                             fault_code_t *fault_out)
{
    watchdog_action_t action = WATCHDOG_ACTION_DISABLED;
    if (watchdog_policy_decide(p, &action) != COMMON_OK || action != WATCHDOG_ACTION_ARM)
        return false;
    return fault_inject_check(hook, fault_out);
}
