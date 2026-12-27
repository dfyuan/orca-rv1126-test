#ifndef WATCHDOG_POLICY_H
#define WATCHDOG_POLICY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common_types.h"
#include "fault_inject.h"

/* Watchdog policy placeholder (REQ-SYS-10, design.md §2.1, WP-S3-SYS-02).
 * The default policy is enabled (REQ-SYS-10). Timeout and self-recovery values
 * are unsourced (UNK-SYS-05), so a timeout enters only through caller
 * configuration and stays WATCHDOG_TIMEOUT_UNSET until then; this slice embeds
 * no literal timeout. */

#define WATCHDOG_TIMEOUT_UNSET UINT64_MAX
#define WATCHDOG_UNKNOWN_REF "UNK-SYS-05"

/* Fault-injection point name for the watchdog expiry hook (REQ-SYS-05). */
#define WATCHDOG_INJECT_TIMEOUT "watchdog.timeout"

typedef struct {
    bool enabled;        /* default true (REQ-SYS-10) */
    bool timeout_known;  /* false until UNK-SYS-05 is closed with a source */
    uint64_t timeout_ns; /* WATCHDOG_TIMEOUT_UNSET while unsourced */
    const char *unknown_ref; /* UNK id still gating the timeout, NULL once known */
} watchdog_policy_t;

/* Caller-supplied configuration; the timeout is an input, never a default. */
typedef struct {
    bool enabled;
    bool timeout_known;
    uint64_t timeout_ns;
} watchdog_config_t;

/* Resolution of one policy evaluation. */
typedef enum {
    WATCHDOG_ACTION_DISABLED = 0,   /* configured off: reject any arm request */
    WATCHDOG_ACTION_NOT_CONFIGURED, /* enabled but timeout unsourced: refuse to arm */
    WATCHDOG_ACTION_ARM,            /* enabled with a configured timeout */
    WATCHDOG_ACTION_COUNT
} watchdog_action_t;

/* Default policy: enabled, timeout unsourced (REQ-SYS-10 + UNK-SYS-05). */
watchdog_policy_t watchdog_policy_default(void);
const char *watchdog_action_name(watchdog_action_t action);

/* Replaces *p from caller configuration. Returns COMMON_ERR_INVALID_ARG when p
 * or cfg is NULL or cfg is inconsistent: a known timeout must be neither zero
 * nor WATCHDOG_TIMEOUT_UNSET, an unknown timeout must be WATCHDOG_TIMEOUT_UNSET.
 * On error *p is left unchanged. */
common_status_t watchdog_policy_configure(watchdog_policy_t *p, const watchdog_config_t *cfg);

/* Same consistency rules as watchdog_policy_configure(); COMMON_OK also for
 * the default policy. Fails with COMMON_ERR_INVALID_ARG on NULL. */
common_status_t watchdog_policy_validate(const watchdog_policy_t *p);

/* Resolves the policy decision into *action. Returns COMMON_ERR_INVALID_ARG for
 * NULL arguments or an inconsistent policy. */
common_status_t watchdog_policy_decide(const watchdog_policy_t *p, watchdog_action_t *action);

/* Fault-injection hook (REQ-SYS-05): registers the watchdog expiry point in the
 * shared registry so module UTs can arm it. Returns NULL when reg is
 * uninitialised or full. */
fault_inject_point_t *watchdog_policy_hook(fault_inject_registry_t *reg);

/* Expiry hook. Returns true only when the policy resolves to WATCHDOG_ACTION_ARM
 * and the injected point fired; *fault_out (optional) receives the armed fault
 * code. The self-recovery action behind the expiry stays a placeholder until
 * UNK-SYS-05 is closed. */
bool watchdog_policy_expired(const watchdog_policy_t *p, fault_inject_point_t *hook,
                             fault_code_t *fault_out);

#endif
