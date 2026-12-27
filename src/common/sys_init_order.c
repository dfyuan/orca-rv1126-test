#include "sys_init_order.h"

const sys_init_order_entry_t sys_init_order[] = {
    { SYS_INIT_POWER_RAIL, "power_rail", false, SYS_INIT_DELAY_UNSET,
      "UNK-SHR-05", "P-SHR-01" },
    { SYS_INIT_CLOCK, "clock", false, SYS_INIT_DELAY_UNSET,
      "UNK-SHR-08", "P-SHR-01" },
    { SYS_INIT_RESET_RELEASE, "reset_release", false, SYS_INIT_DELAY_UNSET,
      "UNK-SHR-05/UNK-CAM-07", "P-SHR-01" },
    { SYS_INIT_BUS, "bus", false, SYS_INIT_DELAY_UNSET,
      "UNK-SHR-07", "P-SHR-01" },
    { SYS_INIT_FUNCTION_LINK, "function_link", false, SYS_INIT_DELAY_UNSET,
      "UNK-SHR-05", "P-SHR-01" },
};

const size_t sys_init_order_count = sizeof(sys_init_order) / sizeof(sys_init_order[0]);

const sys_init_order_entry_t *sys_init_order_at(sys_init_stage_t stage)
{
    for (size_t i = 0; i < sys_init_order_count; ++i) {
        if (sys_init_order[i].stage == stage)
            return &sys_init_order[i];
    }
    return NULL;
}
