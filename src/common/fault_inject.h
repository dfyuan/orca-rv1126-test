#ifndef FAULT_INJECT_H
#define FAULT_INJECT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common_types.h"

/* Fault-injection point registry (REQ-SYS-05, host-side logic only). Modules
 * register a named point once at init and call fault_inject_check() at the
 * decision they want to be able to fail; tests arm the point with the fault
 * code and number of upcoming checks that should fire. The registry is stored
 * in caller-provided slots, so no capacity default is embedded. */

/* Remaining counter value meaning "fire on every check until disarmed". */
#define FAULT_INJECT_ALWAYS UINT32_MAX

typedef struct {
    const char *name;   /* borrowed; must outlive the registry slot */
    fault_code_t code;  /* fault reported while armed */
    uint32_t remaining; /* finite remaining fires, or FAULT_INJECT_ALWAYS */
    uint32_t fired;     /* fires since the last fault_inject_arm() */
    bool armed;
} fault_inject_point_t;

typedef struct {
    fault_inject_point_t *slots;
    size_t capacity;
    size_t used;
} fault_inject_registry_t;

void fault_inject_registry_init(fault_inject_registry_t *reg,
                                fault_inject_point_t *slots, size_t capacity);

/* Lookup-or-create by name. Returns NULL when the registry is uninitialised,
 * the name is NULL, or all slots are used. */
fault_inject_point_t *fault_inject_register(fault_inject_registry_t *reg, const char *name);
fault_inject_point_t *fault_inject_find(fault_inject_registry_t *reg, const char *name);

/* Arms the point to fire `times` upcoming checks (FAULT_INJECT_ALWAYS = until
 * disarmed). `times` == 0 disarms. Resets the point's fired count. */
void fault_inject_arm(fault_inject_point_t *point, fault_code_t code, uint32_t times);
void fault_inject_disarm(fault_inject_point_t *point);

/* Called at the injection point. Returns true when it fires this check and
 * stores the armed fault code in *code_out (if non-NULL). */
bool fault_inject_check(fault_inject_point_t *point, fault_code_t *code_out);

#endif
