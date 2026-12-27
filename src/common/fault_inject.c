#include "fault_inject.h"

#include <string.h>

void fault_inject_registry_init(fault_inject_registry_t *reg,
                                fault_inject_point_t *slots, size_t capacity)
{
    if (reg == NULL)
        return;
    memset(reg, 0, sizeof(*reg));
    if (slots == NULL || capacity == 0)
        return;
    memset(slots, 0, capacity * sizeof(*slots));
    reg->slots = slots;
    reg->capacity = capacity;
}

fault_inject_point_t *fault_inject_find(fault_inject_registry_t *reg, const char *name)
{
    if (reg == NULL || reg->slots == NULL || name == NULL)
        return NULL;
    for (size_t i = 0; i < reg->used; ++i) {
        if (reg->slots[i].name != NULL && strcmp(reg->slots[i].name, name) == 0)
            return &reg->slots[i];
    }
    return NULL;
}

fault_inject_point_t *fault_inject_register(fault_inject_registry_t *reg, const char *name)
{
    if (reg == NULL || reg->slots == NULL || name == NULL)
        return NULL;
    fault_inject_point_t *existing = fault_inject_find(reg, name);
    if (existing != NULL)
        return existing;
    if (reg->used >= reg->capacity)
        return NULL;
    fault_inject_point_t *slot = &reg->slots[reg->used++];
    memset(slot, 0, sizeof(*slot));
    slot->name = name;
    slot->code = FAULT_NONE;
    slot->armed = false;
    return slot;
}

void fault_inject_arm(fault_inject_point_t *point, fault_code_t code, uint32_t times)
{
    if (point == NULL)
        return;
    point->code = code;
    point->remaining = times;
    point->fired = 0;
    point->armed = times > 0;
}

void fault_inject_disarm(fault_inject_point_t *point)
{
    if (point == NULL)
        return;
    point->armed = false;
    point->remaining = 0;
}

bool fault_inject_check(fault_inject_point_t *point, fault_code_t *code_out)
{
    if (point == NULL || !point->armed)
        return false;
    if (point->remaining == FAULT_INJECT_ALWAYS) {
        point->fired++;
        if (code_out != NULL)
            *code_out = point->code;
        return true;
    }
    if (point->remaining == 0) {
        point->armed = false;
        return false;
    }
    point->remaining--;
    point->fired++;
    if (point->remaining == 0)
        point->armed = false;
    if (code_out != NULL)
        *code_out = point->code;
    return true;
}
