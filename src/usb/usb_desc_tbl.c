#include "usb_types.h"

/* P-USB-03 descriptor table: device generic-combination placeholder
 * (P-USB-01, assumption A-USB-01). Every value slot is UNKNOWN because the PoC
 * has no sourced descriptor values (UNK-USB-04 endpoint/bandwidth budget,
 * UNK-USB-05 UVC/MSC descriptors and strings); the production identity fields
 * are OUT (USB-09/10). There are no interfaces or endpoints yet and no
 * endpoint budget. This is a structure template, not an enumeration target. */

#define DESC_UNKNOWN { USB_DESC_VAL_UNKNOWN, 0u }
#define DESC_OUT { USB_DESC_VAL_OUT, 0u }

static const usb_desc_set_t usb_desc_tbl_device_template = {
    .device =
        {
            .length = DESC_UNKNOWN,
            .type = DESC_UNKNOWN,
            .bcd_usb = DESC_UNKNOWN,
            .device_class = DESC_UNKNOWN,
            .device_subclass = DESC_UNKNOWN,
            .device_protocol = DESC_UNKNOWN,
            .max_packet_size0 = DESC_UNKNOWN,
            .id_vendor = DESC_OUT,
            .id_product = DESC_OUT,
            .bcd_device = DESC_UNKNOWN,
            .i_manufacturer = DESC_UNKNOWN,
            .i_product = DESC_UNKNOWN,
            .i_serial = DESC_OUT,
            .num_configurations = DESC_UNKNOWN,
        },
    .config =
        {
            .length = DESC_UNKNOWN,
            .type = DESC_UNKNOWN,
            .total_length = DESC_UNKNOWN,
            .num_interfaces = DESC_UNKNOWN,
            .config_value = DESC_UNKNOWN,
            .i_configuration = DESC_UNKNOWN,
            .attributes = DESC_UNKNOWN,
            .max_power = DESC_UNKNOWN,
        },
    .interfaces = NULL,
    .interface_count = 0,
    .endpoints = NULL,
    .endpoint_count = 0,
    .endpoint_budget = USB_ENDPOINT_BUDGET_UNSET,
};

const usb_desc_set_t *usb_desc_tbl_template(void)
{
    return &usb_desc_tbl_device_template;
}
