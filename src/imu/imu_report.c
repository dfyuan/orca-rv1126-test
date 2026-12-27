#include "imu_types.h"

/* IMU-01 report parsing: structural validation only.
 *
 * The payload layout, field scaling and any checksum of the selected IMU are
 * unsourced (UNK-IMU-04/06), so this file decodes no field value. It enforces
 * the caller-configured report length and runs the caller's optional field
 * validator; everything that fails is dropped and counted, never guessed at. */

imu_status_t imu_report_cfg_valid(const imu_report_cfg_t *cfg)
{
    if (cfg == NULL)
        return IMU_ERR_INVALID_ARG;
    if (cfg->report_len == 0)
        return IMU_ERR_NOT_CONFIGURED;
    return IMU_OK;
}

imu_status_t imu_report_parse(const uint8_t *raw, size_t len, uint64_t ts_ns, uint64_t seq,
                              const imu_report_cfg_t *cfg, imu_report_t *out,
                              imu_parse_stats_t *stats)
{
    if (raw == NULL || out == NULL)
        return IMU_ERR_INVALID_ARG;

    imu_status_t cfg_st = imu_report_cfg_valid(cfg);
    if (cfg_st != IMU_OK)
        return cfg_st;

    if (len != cfg->report_len) {
        if (stats != NULL)
            stats->err_len++;
        return IMU_ERR_LEN;
    }

    if (cfg->field_valid != NULL && !cfg->field_valid(cfg->field_valid_ctx, raw, len)) {
        if (stats != NULL)
            stats->err_field++;
        return IMU_ERR_FIELD;
    }

    out->ts_ns = ts_ns;
    out->seq = seq;
    out->raw = raw;
    out->raw_len = len;
    if (stats != NULL)
        stats->parsed_ok++;
    return IMU_OK;
}
