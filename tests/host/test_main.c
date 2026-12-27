#include "test_harness.h"

#include <stddef.h>
#include <stdio.h>

/* S4 host unit test runner: runs all 42 UT cases (trace.md) and prints one
 * PASS/FAIL line per UT id plus a final tally. Exit status is non-zero when
 * any UT fails. */

extern const ut_case_t sys_cases[];
extern const size_t sys_cases_count;
extern const ut_case_t led_cases[];
extern const size_t led_cases_count;
extern const ut_case_t audio_cases[];
extern const size_t audio_cases_count;
extern const ut_case_t imu_cases[];
extern const size_t imu_cases_count;
extern const ut_case_t wifi_cases[];
extern const size_t wifi_cases_count;
extern const ut_case_t usb_cases[];
extern const size_t usb_cases_count;
extern const ut_case_t battery_cases[];
extern const size_t battery_cases_count;
extern const ut_case_t camera_cases[];
extern const size_t camera_cases_count;

int main(void)
{
    int failed = 0;
    failed += tf_run_suite("SYS", sys_cases, sys_cases_count);
    failed += tf_run_suite("LED", led_cases, led_cases_count);
    failed += tf_run_suite("AUD", audio_cases, audio_cases_count);
    failed += tf_run_suite("IMU", imu_cases, imu_cases_count);
    failed += tf_run_suite("WIF", wifi_cases, wifi_cases_count);
    failed += tf_run_suite("USB", usb_cases, usb_cases_count);
    failed += tf_run_suite("BAT", battery_cases, battery_cases_count);
    failed += tf_run_suite("CAM", camera_cases, camera_cases_count);

    int total = tf_total_pass + tf_total_fail;
    printf("TOTAL: %d UTs, passed=%d failed=%d assertions=%ld\n", total, tf_total_pass,
           tf_total_fail, tf_total_asserts);
    if (total != 42) {
        printf("ERROR: expected 42 UT cases, ran %d\n", total);
        return 2;
    }
    return failed == 0 ? 0 : 1;
}
