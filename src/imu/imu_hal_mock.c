#include "imu_types.h"

/* Mock bus / interrupt source for the IMU slice (IMU-04). Everything is
 * caller-configured test data: chip id (UNK-04), report length (UNK-06) and
 * pacing (UNK-07). The mock never invents a chip id or a report layout, and its
 * payload bytes are a deterministic fill pattern, not a device encoding. */

static imu_status_t mock_read_id(void *ctx, uint16_t *id_out)
{
    imu_hal_mock_t *mock = ctx;
    if (mock == NULL || id_out == NULL)
        return IMU_ERR_INVALID_ARG;
    mock->read_calls++;
    if (mock->read_status != IMU_OK)
        return mock->read_status;
    *id_out = mock->chip_id;
    return IMU_OK;
}

static const imu_hal_ops_t k_mock_ops = { .read_id = mock_read_id };

const imu_hal_ops_t *imu_hal_mock_ops(void)
{
    return &k_mock_ops;
}

void imu_hal_mock_init(imu_hal_mock_t *mock, uint16_t chip_id)
{
    if (mock == NULL)
        return;
    mock->chip_id = chip_id;
    mock->read_status = IMU_OK;
    mock->read_calls = 0;
    mock->irq_fires = 0;
    mock->payload_fill = 0;
}

void imu_hal_mock_set_chip_id(imu_hal_mock_t *mock, uint16_t chip_id)
{
    if (mock == NULL)
        return;
    mock->chip_id = chip_id;
}

void imu_hal_mock_set_read_status(imu_hal_mock_t *mock, imu_status_t status)
{
    if (mock == NULL)
        return;
    mock->read_status = status;
}

imu_status_t imu_hal_mock_irq(imu_hal_mock_t *mock, imu_irq_ctx_t *irq, uint8_t *buf, size_t len)
{
    if (mock == NULL || irq == NULL || buf == NULL || len == 0)
        return IMU_ERR_INVALID_ARG;

    for (size_t i = 0; i < len; i++)
        buf[i] = (uint8_t)((mock->payload_fill + (uint32_t)i) & 0xFFu);
    mock->payload_fill++;
    mock->irq_fires++;
    return imu_irq_handler(irq, buf, len);
}

imu_status_t imu_hal_mock_irq_burst(imu_hal_mock_t *mock, imu_irq_ctx_t *irq, uint8_t *buf,
                                    size_t len, size_t count)
{
    if (mock == NULL || irq == NULL || buf == NULL || len == 0 || count == 0)
        return IMU_ERR_INVALID_ARG;

    imu_status_t st = IMU_OK;
    for (size_t i = 0; i < count; i++) {
        imu_status_t one = imu_hal_mock_irq(mock, irq, buf, len);
        if (one != IMU_OK && st == IMU_OK)
            st = one;
    }
    return st;
}
