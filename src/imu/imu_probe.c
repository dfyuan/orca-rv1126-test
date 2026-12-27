#include "imu_types.h"

/* IMU-04 device self-check (IMU-07). Thread side only.
 *
 * The id comparison is the only device fact the slice can check; the expected
 * id is caller config (UNK-IMU-04) and IMU_CHIP_ID_UNKNOWN means it is not
 * configured yet, so no probe runs and nothing is forwarded. A mismatch
 * disables the device (state DISABLED, gate closed); recovery is a new probe.
 * The gate is the only object written here that the ISR reads. */

void imu_gate_set(imu_gate_t *gate, bool enabled)
{
    if (gate == NULL)
        return;
    atomic_store_explicit(&gate->enabled, enabled, memory_order_release);
}

imu_status_t imu_hal_ops_valid(const imu_hal_ops_t *ops)
{
    if (ops == NULL || ops->read_id == NULL)
        return IMU_ERR_NOT_CONFIGURED;
    return IMU_OK;
}

void imu_device_init(imu_device_t *dev, uint16_t expected_id)
{
    if (dev == NULL)
        return;
    dev->state = IMU_DEV_UNPROBED;
    dev->expected_id = expected_id;
    dev->chip_id = IMU_CHIP_ID_UNKNOWN;
    atomic_init(&dev->gate.enabled, false);
    dev->stats.id_check = 0;
    dev->stats.id_ok = 0;
    dev->stats.id_mismatch = 0;
    dev->stats.bus_err = 0;
}

imu_status_t imu_probe(imu_device_t *dev, const imu_hal_ops_t *ops, void *hal_ctx,
                       evt_log_t *log)
{
    if (dev == NULL)
        return IMU_ERR_INVALID_ARG;

    imu_status_t ops_st = imu_hal_ops_valid(ops);
    if (ops_st != IMU_OK)
        return ops_st;

    /* Closed while the check runs: nothing is forwarded until it passes. */
    imu_gate_set(&dev->gate, false);
    dev->chip_id = IMU_CHIP_ID_UNKNOWN;

    if (dev->expected_id == IMU_CHIP_ID_UNKNOWN) {
        dev->state = IMU_DEV_UNPROBED;
        if (log != NULL)
            (void)evt_log_emit(log, EVT_MOD_IMU, (uint32_t)IMU_LOG_ID_CHECK,
                               FAULT_NOT_CONFIGURED, 0, 0);
        return IMU_ERR_NOT_CONFIGURED;
    }

    dev->stats.id_check++;
    uint16_t id = IMU_CHIP_ID_UNKNOWN;
    imu_status_t st = ops->read_id(hal_ctx, &id);
    if (st != IMU_OK) {
        dev->stats.bus_err++;
        dev->state = IMU_DEV_ERROR;
        if (log != NULL)
            (void)evt_log_emit(log, EVT_MOD_IMU, (uint32_t)IMU_LOG_BUS_ERROR, FAULT_HAL,
                               (uint32_t)st, 0);
        return st;
    }

    if (id == IMU_CHIP_ID_UNKNOWN) {
        /* The bus returned the unknown sentinel: no usable WHOAMI. */
        dev->stats.bus_err++;
        dev->state = IMU_DEV_ERROR;
        if (log != NULL)
            (void)evt_log_emit(log, EVT_MOD_IMU, (uint32_t)IMU_LOG_BUS_ERROR,
                               FAULT_NOT_CONFIGURED, 0, 0);
        return IMU_ERR_NOT_CONFIGURED;
    }

    dev->chip_id = id;
    if (id != dev->expected_id) {
        dev->stats.id_mismatch++;
        dev->state = IMU_DEV_DISABLED;
        if (log != NULL)
            (void)evt_log_emit(log, EVT_MOD_IMU, (uint32_t)IMU_LOG_ID_MISMATCH, FAULT_HAL,
                               (uint32_t)id, (uint32_t)dev->expected_id);
        return IMU_ERR_ID;
    }

    dev->stats.id_ok++;
    dev->state = IMU_DEV_READY;
    imu_gate_set(&dev->gate, true);
    if (log != NULL)
        (void)evt_log_emit(log, EVT_MOD_IMU, (uint32_t)IMU_LOG_ID_CHECK, FAULT_NONE,
                           (uint32_t)id, (uint32_t)dev->expected_id);
    return IMU_OK;
}
