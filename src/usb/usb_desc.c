#include "usb_types.h"

/* Descriptor structure template + pure structural validator (WP-S3-USB-02,
 * P-USB-03). Every value is a symbolic slot; the validator never invents a
 * length, class, VID/PID, string or current value and never allocates. */

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

usb_desc_field_t usb_desc_field_unknown(void)
{
    usb_desc_field_t f = { USB_DESC_VAL_UNKNOWN, 0u };
    return f;
}

usb_desc_field_t usb_desc_field_sourced(uint32_t value)
{
    usb_desc_field_t f = { USB_DESC_VAL_SOURCED, value };
    return f;
}

usb_desc_field_t usb_desc_field_out(void)
{
    usb_desc_field_t f = { USB_DESC_VAL_OUT, 0u };
    return f;
}

const char *usb_desc_err_name(usb_desc_err_t err)
{
    static const char *const names[USB_DESC_ERR_COUNT] = {
        [USB_DESC_ERR_NONE] = "none",
        [USB_DESC_ERR_NULL_ARG] = "null_arg",
        [USB_DESC_ERR_FIELD_UNKNOWN] = "field_unknown",
        [USB_DESC_ERR_OUT_OF_SCOPE] = "out_of_scope",
        [USB_DESC_ERR_ENUM_RANGE] = "enum_range",
        [USB_DESC_ERR_LENGTH_INCONSISTENT] = "length_inconsistent",
        [USB_DESC_ERR_COUNT_INCONSISTENT] = "count_inconsistent",
        [USB_DESC_ERR_ENDPOINT_DUP] = "endpoint_dup",
        [USB_DESC_ERR_ENDPOINT_BUDGET] = "endpoint_budget",
    };
    if ((unsigned)err >= (unsigned)USB_DESC_ERR_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[err];
}

const char *usb_desc_kind_name(usb_desc_kind_t kind)
{
    static const char *const names[USB_DESC_KIND_COUNT] = {
        [USB_DESC_KIND_DEVICE] = "device",
        [USB_DESC_KIND_CONFIGURATION] = "configuration",
        [USB_DESC_KIND_INTERFACE] = "interface",
        [USB_DESC_KIND_ENDPOINT] = "endpoint",
        [USB_DESC_KIND_SET] = "set",
    };
    if ((unsigned)kind >= (unsigned)USB_DESC_KIND_COUNT)
        return COMMON_UNKNOWN_TAG;
    return names[kind];
}

static common_status_t fail(usb_desc_result_t *result, usb_desc_err_t err, usb_desc_kind_t kind,
                            size_t index)
{
    if (result != NULL) {
        result->err = err;
        result->kind = kind;
        result->index = index;
    }
    switch (err) {
    case USB_DESC_ERR_FIELD_UNKNOWN:
        return COMMON_ERR_NOT_CONFIGURED;
    case USB_DESC_ERR_ENDPOINT_BUDGET:
        return COMMON_ERR_FULL;
    default:
        return COMMON_ERR_INVALID_ARG;
    }
}

static common_status_t check_required(const usb_desc_field_t *const *fields, size_t count,
                                      usb_desc_kind_t kind, size_t index, usb_desc_result_t *result)
{
    for (size_t i = 0; i < count; ++i) {
        const usb_desc_field_t *f = fields[i];
        if ((unsigned)f->state >= (unsigned)USB_DESC_VAL_COUNT)
            return fail(result, USB_DESC_ERR_ENUM_RANGE, kind, index);
        if (f->state == USB_DESC_VAL_UNKNOWN)
            return fail(result, USB_DESC_ERR_FIELD_UNKNOWN, kind, index);
        if (f->state == USB_DESC_VAL_OUT)
            return fail(result, USB_DESC_ERR_OUT_OF_SCOPE, kind, index);
    }
    return COMMON_OK;
}

/* OUT fields (production identity) must stay OUT: an UNKNOWN here is still
 * incomplete, a SOURCED value means someone put an identity into the PoC. */
static common_status_t check_out(const usb_desc_field_t *f, usb_desc_kind_t kind, size_t index,
                                 usb_desc_result_t *result)
{
    if ((unsigned)f->state >= (unsigned)USB_DESC_VAL_COUNT)
        return fail(result, USB_DESC_ERR_ENUM_RANGE, kind, index);
    if (f->state == USB_DESC_VAL_SOURCED)
        return fail(result, USB_DESC_ERR_OUT_OF_SCOPE, kind, index);
    if (f->state != USB_DESC_VAL_OUT)
        return fail(result, USB_DESC_ERR_FIELD_UNKNOWN, kind, index);
    return COMMON_OK;
}

common_status_t usb_desc_validate(const usb_desc_set_t *set, usb_desc_result_t *result)
{
    if (result != NULL) {
        result->err = USB_DESC_ERR_NONE;
        result->kind = USB_DESC_KIND_SET;
        result->index = 0;
    }
    if (set == NULL)
        return fail(result, USB_DESC_ERR_NULL_ARG, USB_DESC_KIND_SET, 0);
    if ((set->interface_count > 0 && set->interfaces == NULL) ||
        (set->endpoint_count > 0 && set->endpoints == NULL))
        return fail(result, USB_DESC_ERR_NULL_ARG, USB_DESC_KIND_SET, 0);

    const usb_desc_field_t *const dev_req[] = {
        &set->device.length,          &set->device.type,
        &set->device.bcd_usb,         &set->device.device_class,
        &set->device.device_subclass, &set->device.device_protocol,
        &set->device.max_packet_size0, &set->device.bcd_device,
        &set->device.i_manufacturer,  &set->device.i_product,
        &set->device.num_configurations,
    };
    common_status_t st = check_required(dev_req, ARRAY_LEN(dev_req), USB_DESC_KIND_DEVICE, 0,
                                        result);
    if (st != COMMON_OK)
        return st;
    st = check_out(&set->device.id_vendor, USB_DESC_KIND_DEVICE, 0, result);
    if (st != COMMON_OK)
        return st;
    st = check_out(&set->device.id_product, USB_DESC_KIND_DEVICE, 0, result);
    if (st != COMMON_OK)
        return st;
    st = check_out(&set->device.i_serial, USB_DESC_KIND_DEVICE, 0, result);
    if (st != COMMON_OK)
        return st;

    const usb_desc_field_t *const cfg_req[] = {
        &set->config.length,         &set->config.type,
        &set->config.total_length,   &set->config.num_interfaces,
        &set->config.config_value,   &set->config.i_configuration,
        &set->config.attributes,     &set->config.max_power,
    };
    st = check_required(cfg_req, ARRAY_LEN(cfg_req), USB_DESC_KIND_CONFIGURATION, 0, result);
    if (st != COMMON_OK)
        return st;

    for (size_t i = 0; i < set->interface_count; ++i) {
        const usb_desc_field_t *const if_req[] = {
            &set->interfaces[i].length,           &set->interfaces[i].type,
            &set->interfaces[i].interface_number, &set->interfaces[i].alternate_setting,
            &set->interfaces[i].num_endpoints,    &set->interfaces[i].interface_class,
            &set->interfaces[i].interface_subclass, &set->interfaces[i].interface_protocol,
            &set->interfaces[i].i_interface,
        };
        st = check_required(if_req, ARRAY_LEN(if_req), USB_DESC_KIND_INTERFACE, i, result);
        if (st != COMMON_OK)
            return st;
    }

    for (size_t i = 0; i < set->endpoint_count; ++i) {
        const usb_desc_field_t *const ep_req[] = {
            &set->endpoints[i].length,
            &set->endpoints[i].type,
            &set->endpoints[i].b_endpoint_address,
            &set->endpoints[i].bm_attributes,
            &set->endpoints[i].w_max_packet_size,
            &set->endpoints[i].b_interval,
        };
        st = check_required(ep_req, ARRAY_LEN(ep_req), USB_DESC_KIND_ENDPOINT, i, result);
        if (st != COMMON_OK)
            return st;
    }

    /* UNK-USB-04: the budget is checked only once the caller supplies one. */
    if (set->endpoint_budget != USB_ENDPOINT_BUDGET_UNSET &&
        (uint64_t)set->endpoint_count > (uint64_t)set->endpoint_budget)
        return fail(result, USB_DESC_ERR_ENDPOINT_BUDGET, USB_DESC_KIND_SET, 0);

    /* The template carries exactly one configuration (P-USB-01). */
    if (set->device.num_configurations.value != 1u)
        return fail(result, USB_DESC_ERR_COUNT_INCONSISTENT, USB_DESC_KIND_DEVICE, 0);
    if ((uint64_t)set->config.num_interfaces.value != (uint64_t)set->interface_count)
        return fail(result, USB_DESC_ERR_COUNT_INCONSISTENT, USB_DESC_KIND_CONFIGURATION, 0);

    uint64_t span = (uint64_t)set->config.length.value;
    for (size_t i = 0; i < set->interface_count; ++i)
        span += (uint64_t)set->interfaces[i].length.value;
    for (size_t i = 0; i < set->endpoint_count; ++i)
        span += (uint64_t)set->endpoints[i].length.value;
    if (span != (uint64_t)set->config.total_length.value)
        return fail(result, USB_DESC_ERR_LENGTH_INCONSISTENT, USB_DESC_KIND_CONFIGURATION, 0);

    for (size_t i = 0; i + 1 < set->endpoint_count; ++i) {
        for (size_t j = i + 1; j < set->endpoint_count; ++j) {
            if (set->endpoints[i].b_endpoint_address.value ==
                set->endpoints[j].b_endpoint_address.value)
                return fail(result, USB_DESC_ERR_ENDPOINT_DUP, USB_DESC_KIND_ENDPOINT, j);
        }
    }
    return COMMON_OK;
}
