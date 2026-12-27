#include "led_types.h"

/* P-LED-01 placeholder semantic table (REQ-LED-01 is A*, proposed).
 * Priority follows the A-10 baseline:
 *   low battery > error > charging > recording > provisioning > connected > standby
 * Power-on has no A-10 rank and sits below standby as the boot default.
 * Every pattern stays LED_PATTERN_UNKNOWN until UNK-LED-04 is closed, so every
 * state currently resolves to the safe OFF action. */
const led_policy_entry_t led_policy_table[] = {
    { LED_STATE_POWER_ON, "power_on", LED_PRIO_POWER_ON, LED_PATTERN_UNKNOWN },
    { LED_STATE_READY, "ready", LED_PRIO_READY, LED_PATTERN_UNKNOWN },
    { LED_STATE_CONNECTED, "connected", LED_PRIO_CONNECTED, LED_PATTERN_UNKNOWN },
    { LED_STATE_PROVISIONING, "provisioning", LED_PRIO_PROVISIONING, LED_PATTERN_UNKNOWN },
    { LED_STATE_RECORDING, "recording", LED_PRIO_RECORDING, LED_PATTERN_UNKNOWN },
    { LED_STATE_CHARGING, "charging", LED_PRIO_CHARGING, LED_PATTERN_UNKNOWN },
    { LED_STATE_ERROR, "error", LED_PRIO_ERROR, LED_PATTERN_UNKNOWN },
    { LED_STATE_LOW_BATTERY, "low_battery", LED_PRIO_LOW_BATTERY, LED_PATTERN_UNKNOWN },
};

const size_t led_policy_table_count = sizeof(led_policy_table) / sizeof(led_policy_table[0]);

const led_policy_entry_t *led_policy_for_state(led_state_t state)
{
    for (size_t i = 0; i < led_policy_table_count; ++i) {
        if (led_policy_table[i].state == state)
            return &led_policy_table[i];
    }
    return NULL;
}

/* P-LED-04: default action placeholder is all-off (safe default). */
led_out_t led_policy_default_out(void)
{
    led_out_t out = { LED_ACTION_OFF, LED_PATTERN_UNKNOWN };
    return out;
}

led_out_t led_policy_out_for_state(led_state_t state)
{
    const led_policy_entry_t *entry = led_policy_for_state(state);
    if (entry == NULL)
        return led_policy_default_out();

    led_out_t out = { LED_ACTION_BLINK_PATTERN, entry->pattern };
    switch (entry->pattern) {
    case LED_PATTERN_ON:
        out.action = LED_ACTION_ON;
        out.pattern = LED_PATTERN_UNKNOWN; /* pattern id only applies to BLINK_PATTERN */
        return out;
    case LED_PATTERN_BLINK:
    case LED_PATTERN_BREATHE:
        return out;
    case LED_PATTERN_UNKNOWN:
    case LED_PATTERN_COUNT:
    default:
        /* Unsourced pattern definition: output the safe OFF action. */
        return led_policy_default_out();
    }
}
