#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio/aud_ops.h"
#include "audio/aud_sm.h"
#include "audio/aud_types.h"
#include "battery/bat_types.h"
#include "camera/cam_error.h"
#include "camera/cam_log.h"
#include "camera/cam_profile.h"
#include "camera/cam_seq.h"
#include "common/common_types.h"
#include "common/evt_log.h"
#include "common/fault_inject.h"
#include "common/mono_clock.h"
#include "common/watchdog_policy.h"
#include "imu/imu_types.h"
#include "led/led_types.h"
#include "usb/usb_types.h"
#include "wifi/wif_cred.h"
#include "wifi/wif_ops.h"
#include "wifi/wif_types.h"

/* S5 host-side fault injection driver (docs/integration/plan.md W6, matrix.md
 * INT-HFI-01..08). Each case injects one fault through an existing host seam,
 * drives the module path, asserts the documented degraded/error outcome and
 * restores the seam. This file is NOT part of the 42-case S4 UT binary; the
 * Makefile keeps it on a separate `fault_inj` target. All numeric vectors are
 * test inputs, not product values. */

static int g_checks = 0;
static int g_fails = 0;

#define HFI_REQ(cond)                                                                  \
    do {                                                                               \
        g_checks++;                                                                    \
        if (!(cond)) {                                                                 \
            g_fails++;                                                                 \
            printf("  CHECK FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);             \
            return 1;                                                                  \
        }                                                                              \
    } while (0)

/* ---------- HFI-SYS: shared fault_inject registry + watchdog expiry hook ---------- */

static int hfi_sys(void)
{
    fault_inject_point_t slots[4];
    fault_inject_registry_t reg;
    fault_inject_registry_init(&reg, slots, 4);

    fault_inject_point_t *hook = watchdog_policy_hook(&reg);
    HFI_REQ(hook != NULL);
    HFI_REQ(strcmp(hook->name, WATCHDOG_INJECT_TIMEOUT) == 0);
    HFI_REQ(fault_inject_find(&reg, WATCHDOG_INJECT_TIMEOUT) == hook);

    watchdog_policy_t p = watchdog_policy_default();
    watchdog_config_t cfg = { .enabled = true, .timeout_known = true,
                              .timeout_ns = 7000u }; /* test vector */
    HFI_REQ(watchdog_policy_configure(&p, &cfg) == COMMON_OK);
    watchdog_action_t action = WATCHDOG_ACTION_COUNT;
    HFI_REQ(watchdog_policy_decide(&p, &action) == COMMON_OK);
    HFI_REQ(action == WATCHDOG_ACTION_ARM);

    fault_code_t fault = FAULT_NONE;
    HFI_REQ(watchdog_policy_expired(&p, hook, &fault) == false);
    printf("inject: point=%s code=%s times=1\n", WATCHDOG_INJECT_TIMEOUT,
           fault_code_name(FAULT_TIMEOUT));
    fault_inject_arm(hook, FAULT_TIMEOUT, 1u);
    HFI_REQ(watchdog_policy_expired(&p, hook, &fault) == true);
    HFI_REQ(fault == FAULT_TIMEOUT);
    HFI_REQ(hook->fired == 1u && hook->armed == false);
    printf("observe: expired=true code=%s fired=%u armed=%d\n", fault_code_name(fault),
           hook->fired, (int)hook->armed);
    HFI_REQ(watchdog_policy_expired(&p, hook, &fault) == false); /* one-shot spent */

    fault_inject_arm(hook, FAULT_INJECTED, FAULT_INJECT_ALWAYS);
    HFI_REQ(watchdog_policy_expired(&p, hook, &fault) == true && fault == FAULT_INJECTED);
    fault_inject_disarm(hook);
    printf("restore: disarm -> expired=%d armed=%d\n",
           (int)watchdog_policy_expired(&p, hook, &fault), (int)hook->armed);
    HFI_REQ(watchdog_policy_expired(&p, hook, &fault) == false);
    HFI_REQ(hook->armed == false);
    return 0;
}

/* ---------- HFI-LED: blocking sink fault via virtual-clock guard seam ---------- */

typedef struct {
    uint64_t value;
    uint64_t step;
} hfi_led_clock_t;

static uint64_t hfi_led_clock_fn(void *ctx)
{
    hfi_led_clock_t *c = ctx;
    return c->value;
}

typedef struct {
    hfi_led_clock_t *clk;
    uint64_t calls;
} hfi_led_sink_t;

static void hfi_led_sink_set(void *ctx, led_id_t id, led_out_t out)
{
    hfi_led_sink_t *s = ctx;
    (void)id;
    (void)out;
    s->calls++;
    s->clk->value += s->clk->step; /* test vector: virtual time leaks inside sink */
}

static const led_policy_entry_t k_hfi_led_policy_entries[] = {
    { LED_STATE_READY, "ready", LED_PRIO_READY, LED_PATTERN_ON },
    { LED_STATE_LOW_BATTERY, "low_battery", LED_PRIO_LOW_BATTERY, LED_PATTERN_BLINK },
};
static const led_policy_tbl_t k_hfi_led_policy = {
    k_hfi_led_policy_entries,
    sizeof(k_hfi_led_policy_entries) / sizeof(k_hfi_led_policy_entries[0]),
};

static const evt_log_line_t *hfi_last_log(const evt_log_t *log)
{
    size_t n = evt_log_count(log);
    return (n > 0u) ? evt_log_at(log, n - 1u) : NULL;
}

static int hfi_led(void)
{
    hfi_led_clock_t clk = { .value = 100u, .step = 7u }; /* test vector */
    mono_clock_set_source(hfi_led_clock_fn, &clk);
    hfi_led_sink_t sink = { .clk = &clk, .calls = 0 };
    const led_sink_ops_t ops = { .set = hfi_led_sink_set };
    led_sink_guard_t guard;
    memset(&guard, 0, sizeof(guard));
    led_sm_frame_t stack[4];
    evt_log_line_t log_store[16];
    evt_log_t log;
    evt_log_init(&log, log_store, 16);
    led_sm_t sm;
    HFI_REQ(led_sm_init(&sm, &ops, &sink, 0x21u, stack, 4u, &guard, &log) == COMMON_OK);
    HFI_REQ(led_policy_bind(&sm, &k_hfi_led_policy) == COMMON_OK);

    /* Fault: sink advances virtual time (LED-04 non-blocking contract). */
    led_evt_t ready = { LED_SRC_SYS, LED_STATE_READY, LED_LEVEL_ASSERT };
    printf("inject: seam=led_sink_guard virtual_step_ns=%llu\n",
           (unsigned long long)clk.step);
    HFI_REQ(led_sm_post(&sm, &ready) == COMMON_ERR_BLOCKED);
    HFI_REQ(guard.violations == 1u && guard.max_elapsed_ns == 7u);
    const evt_log_line_t *ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == LED_EVT_ID_SINK_BLOCKED &&
            ln->fault == FAULT_BLOCKED);
    printf("observe: status=BLOCKED violations=%llu fault=%s event=%s\n",
           (unsigned long long)guard.violations, fault_code_name(ln->fault),
           "SINK_BLOCKED");

    /* Restore: sink no longer consumes virtual time; next output applies. */
    clk.step = 0u;
    led_evt_t low = { LED_SRC_BAT, LED_STATE_LOW_BATTERY, LED_LEVEL_ASSERT };
    HFI_REQ(led_sm_post(&sm, &low) == COMMON_OK);
    const led_out_t *cur = led_sm_current_out(&sm);
    HFI_REQ(cur != NULL && cur->action == LED_ACTION_BLINK_PATTERN);
    HFI_REQ(guard.violations == 1u && sm.stats.sink_writes == 2u);
    printf("restore: step_ns=0 status=OK writes=%llu violations=%llu\n",
           (unsigned long long)sm.stats.sink_writes,
           (unsigned long long)guard.violations);
    mono_clock_clear_source();
    return 0;
}

/* ---------- HFI-AUD: injection registry point aud.open (NACK + recovery) ---------- */

static int hfi_aud(void)
{
    aud_hal_mock_t mock;
    aud_hal_mock_init(&mock);
    static const uint8_t params[1] = { 0x01 };
    fault_inject_point_t slots[8];
    fault_inject_registry_t reg;
    fault_inject_registry_init(&reg, slots, 8);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    aud_sm_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.ops = aud_hal_mock_ops();
    cfg.ops_ctx = &mock;
    cfg.codec_cfg.params = params;
    cfg.codec_cfg.params_size = sizeof(params);
    cfg.retry_limit = 1u; /* test vector: 1 + 1 attempts */
    cfg.log = &log;
    cfg.inject_reg = &reg;

    aud_sm_t sm;
    HFI_REQ(aud_sm_init(&sm, &cfg) == AUD_OK);
    fault_inject_point_t *open_point = fault_inject_find(&reg, AUD_INJECT_OPEN);
    HFI_REQ(open_point != NULL);

    /* Fault 1: single injected NACK is absorbed by the bounded retry. */
    printf("inject: point=%s code=%s times=1\n", AUD_INJECT_OPEN,
           fault_code_name(FAULT_HAL));
    fault_inject_arm(open_point, FAULT_HAL, 1u);
    HFI_REQ(aud_sm_open(&sm) == AUD_OK);
    aud_sm_stats_t st = aud_sm_stats(&sm);
    HFI_REQ(aud_sm_state(&sm) == AUD_STATE_READY);
    HFI_REQ(st.hal_failures == 1u && st.hal_retries == 1u &&
            mock.calls[AUD_HAL_OP_OPEN] == 1u);
    printf("observe: state=%s hal_failures=%llu hal_retries=%llu mock_open_calls=%u\n",
           aud_state_name(aud_sm_state(&sm)), (unsigned long long)st.hal_failures,
           (unsigned long long)st.hal_retries, mock.calls[AUD_HAL_OP_OPEN]);
    HFI_REQ(aud_sm_close(&sm) == AUD_OK);

    /* Fault 2: persistent injected NACK exhausts budget -> ERROR + muted. */
    fault_inject_registry_init(&reg, slots, 8);
    HFI_REQ(aud_sm_init(&sm, &cfg) == AUD_OK);
    open_point = fault_inject_find(&reg, AUD_INJECT_OPEN);
    HFI_REQ(open_point != NULL);
    fault_inject_arm(open_point, FAULT_HAL, FAULT_INJECT_ALWAYS);
    HFI_REQ(aud_sm_open(&sm) == AUD_ERR_HAL);
    st = aud_sm_stats(&sm);
    HFI_REQ(aud_sm_state(&sm) == AUD_STATE_ERROR);
    HFI_REQ(aud_sm_is_muted(&sm) == true && aud_sm_is_closed(&sm) == true);
    HFI_REQ(aud_sm_last_fault(&sm) == FAULT_HAL);
    HFI_REQ(st.hal_failures == 2u && st.hal_retries == 1u && st.error_entries == 1u);
    printf("observe: state=%s last_fault=%s muted=%d error_entries=%llu "
           "hal_failures=%llu hal_retries=%llu\n",
           aud_state_name(aud_sm_state(&sm)), fault_code_name(aud_sm_last_fault(&sm)),
           (int)aud_sm_is_muted(&sm), (unsigned long long)st.error_entries,
           (unsigned long long)st.hal_failures, (unsigned long long)st.hal_retries);

    /* Restore: disarm and issue a new open command. */
    fault_inject_disarm(open_point);
    HFI_REQ(aud_sm_open(&sm) == AUD_OK);
    HFI_REQ(aud_sm_state(&sm) == AUD_STATE_READY);
    HFI_REQ(aud_sm_last_fault(&sm) == FAULT_NONE);
    printf("restore: disarm -> state=%s last_fault=%s\n",
           aud_state_name(aud_sm_state(&sm)),
           fault_code_name(aud_sm_last_fault(&sm)));
    return 0;
}

/* ---------- HFI-IMU: wrong chip ID / bus error / bad report ---------- */

static int hfi_imu(void)
{
    const uint16_t want_id = 0x1234u; /* test vector chip id */
    const uint16_t bad_id = 0x9999u;  /* test vector wrong chip id */
    imu_hal_mock_t mock;
    imu_hal_mock_init(&mock, want_id);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);

    imu_device_t dev;
    imu_device_init(&dev, want_id);
    HFI_REQ(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_OK);
    HFI_REQ(dev.state == IMU_DEV_READY && atomic_load(&dev.gate.enabled) == true);

    /* Fault 1: ID mismatch disables the device and closes the gate. */
    printf("inject: seam=imu_hal_mock_set_chip_id id=0x%04x (expected 0x%04x)\n",
           (unsigned)bad_id, (unsigned)want_id);
    imu_hal_mock_set_chip_id(&mock, bad_id);
    HFI_REQ(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_ID);
    HFI_REQ(dev.state == IMU_DEV_DISABLED && atomic_load(&dev.gate.enabled) == false);
    HFI_REQ(dev.chip_id == bad_id && dev.stats.id_mismatch == 1u);
    const evt_log_line_t *ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_ID_MISMATCH);
    printf("observe: status=IMU_ERR_ID state=DISABLED gate=closed id_mismatch=%llu "
           "event=ID_MISMATCH\n",
           (unsigned long long)dev.stats.id_mismatch);

    /* Fault 2: bus read error -> ERROR state. */
    imu_hal_mock_set_chip_id(&mock, want_id);
    imu_hal_mock_set_read_status(&mock, IMU_ERR_BUS);
    HFI_REQ(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_ERR_BUS);
    HFI_REQ(dev.state == IMU_DEV_ERROR && atomic_load(&dev.gate.enabled) == false);
    HFI_REQ(dev.stats.bus_err == 1u);
    ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == (uint32_t)IMU_LOG_BUS_ERROR);

    /* Fault 3: bad-length report dropped and counted. */
    imu_report_cfg_t rcfg;
    memset(&rcfg, 0, sizeof(rcfg));
    rcfg.report_len = 6u; /* test vector */
    const uint8_t raw[6] = { 1, 2, 3, 4, 5, 6 };
    imu_report_t out;
    imu_parse_stats_t pstats;
    memset(&out, 0, sizeof(out));
    memset(&pstats, 0, sizeof(pstats));
    HFI_REQ(imu_report_parse(raw, 5u, 100u, 1u, &rcfg, &out, &pstats) == IMU_ERR_LEN);
    HFI_REQ(pstats.err_len == 1u && out.raw == NULL);
    printf("observe: bad_len(5!=6) status=IMU_ERR_LEN err_len=%llu\n",
           (unsigned long long)pstats.err_len);

    /* Restore: correct id, bus OK -> new probe recovers. */
    imu_hal_mock_set_chip_id(&mock, want_id);
    imu_hal_mock_set_read_status(&mock, IMU_OK);
    HFI_REQ(imu_probe(&dev, imu_hal_mock_ops(), &mock, &log) == IMU_OK);
    HFI_REQ(dev.state == IMU_DEV_READY && atomic_load(&dev.gate.enabled) == true);
    HFI_REQ(dev.stats.id_ok == 2u);
    printf("restore: id=0x%04x status=OK -> state=READY gate=open id_ok=%llu\n",
           (unsigned)want_id, (unsigned long long)dev.stats.id_ok);
    return 0;
}

/* ---------- HFI-WIF: ops connect NACK + credential erase failure ---------- */

static const wif_backoff_cfg_t k_hfi_wif_backoff = {
    .initial_ns = 100u, .multiplier_num = 2u, .multiplier_den = 1u,
    .cap_ns = 1000u, .jitter_span_ns = 0u, .max_attempts = 3u,
};

static int hfi_wif(void)
{
    uint8_t cred_storage[32];
    wif_cred_mock_t cred_mock;
    wif_ops_mock_t ops_mock;
    wif_cred_store_t store;
    uint8_t load_bytes[32];
    wif_cred_blob_t load_buf = { load_bytes, 0u, sizeof(load_bytes) };
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);
    wif_sm_t sm;

    HFI_REQ(wif_cred_mock_init(&cred_mock, cred_storage, sizeof(cred_storage), NULL, 0) ==
            COMMON_OK);
    HFI_REQ(wif_ops_mock_init(&ops_mock, WIF_LINK_STATUS_UP) == COMMON_OK);
    wif_cred_store_init(&store, wif_cred_mock_ops(&cred_mock), &cred_mock);
    HFI_REQ(wif_sm_init(&sm, wif_ops_mock_ops(&ops_mock), &ops_mock, &store, &load_buf,
                       &k_hfi_wif_backoff, NULL, NULL, &log) == COMMON_OK);

    static const uint8_t cred[6] = { 0x41, 0x42, 0x43, 0x44, 0x45, 0x46 }; /* test vector */
    wif_cred_blob_t in = { (uint8_t *)cred, sizeof(cred), sizeof(cred) };
    HFI_REQ(wif_cred_store_save(&store, &in) == COMMON_OK);
    HFI_REQ(wif_cred_mock_present(&cred_mock));

    /* Fault 1: ops connect NACK (fault point wif.ops.connect) -> RECONNECTING. */
    printf("inject: point=%s code=%s times=1\n", "wif.ops.connect",
           fault_code_name(FAULT_HAL));
    fault_inject_arm(&ops_mock.connect_point, FAULT_HAL, 1u);
    HFI_REQ(wif_sm_start(&sm, 100u) == COMMON_OK);
    HFI_REQ(wif_sm_state(&sm) == WIF_STATE_RECONNECTING);
    HFI_REQ(sm.stats.connect_fail == 1u && sm.stats.reconnect == 1u);
    HFI_REQ(ops_mock.connect_calls == 1u);
    printf("observe: state=%s connect_fail=%llu reconnect=%llu connect_calls=%llu\n",
           wif_state_name(wif_sm_state(&sm)), (unsigned long long)sm.stats.connect_fail,
           (unsigned long long)sm.stats.reconnect,
           (unsigned long long)ops_mock.connect_calls);

    /* Restore link: tick at backoff deadline and report success. */
    HFI_REQ(wif_sm_tick(&sm, 200u) == COMMON_OK);
    HFI_REQ(wif_sm_state(&sm) == WIF_STATE_CONNECTING);
    HFI_REQ(wif_sm_connect_result(&sm, true, 200u) == COMMON_OK);
    HFI_REQ(wif_sm_state(&sm) == WIF_STATE_CONNECTED);
    printf("restore: connect -> state=%s connect_ok=%llu\n",
           wif_state_name(wif_sm_state(&sm)), (unsigned long long)sm.stats.connect_ok);

    /* Fault 2: credential erase NACK (fault point wif.cred.erase) -> FAILED. */
    printf("inject: point=%s code=%s times=1\n", "wif.cred.erase",
           fault_code_name(FAULT_HAL));
    fault_inject_arm(&cred_mock.erase_point, FAULT_HAL, 1u);
    HFI_REQ(wif_sm_factory_reset(&sm) == COMMON_ERR_IO);
    HFI_REQ(wif_sm_state(&sm) == WIF_STATE_FAILED);
    HFI_REQ(wif_sm_cred_invalid(&sm) == true && sm.stats.erase_failures == 1u);
    HFI_REQ(wif_cred_mock_present(&cred_mock) == true);
    printf("observe: status=IO state=%s cred_invalid=%d erase_failures=%llu "
           "blob_present=%d\n",
           wif_state_name(wif_sm_state(&sm)), (int)wif_sm_cred_invalid(&sm),
           (unsigned long long)sm.stats.erase_failures,
           (int)wif_cred_mock_present(&cred_mock));

    /* Restore: erase succeeds -> UNPROVISIONED, blob gone. */
    HFI_REQ(wif_sm_factory_reset(&sm) == COMMON_OK);
    HFI_REQ(wif_sm_state(&sm) == WIF_STATE_UNPROVISIONED);
    HFI_REQ(wif_cred_mock_present(&cred_mock) == false);
    printf("restore: erase -> state=%s blob_present=%d\n",
           wif_state_name(wif_sm_state(&sm)), (int)wif_cred_mock_present(&cred_mock));
    return 0;
}

/* ---------- HFI-USB: report delivery failure + debounce bounce/cancel ---------- */

typedef struct {
    uint64_t calls;
    uint64_t last_present;
    common_status_t ret;
} hfi_usb_sink_t;

static common_status_t hfi_usb_sink_fn(void *ctx, const usb_power_report_t *evt)
{
    hfi_usb_sink_t *s = ctx;
    s->calls++;
    s->last_present = (uint64_t)evt->present;
    return s->ret;
}

static int hfi_usb(void)
{
    usb_power_if_t port;
    hfi_usb_sink_t sink;
    memset(&sink, 0, sizeof(sink));
    usb_power_sink_ops_t sink_ops = { .report = hfi_usb_sink_fn };
    HFI_REQ(usb_power_if_init(&port) == COMMON_OK);
    HFI_REQ(usb_power_if_bind(&port, &sink_ops, &sink) == COMMON_OK);

    usb_vbus_config_t cfg = { .debounce_known = true, .debounce_ns = 50u }; /* test vector */
    usb_vbus_sm_t sm;
    HFI_REQ(usb_vbus_sm_init(&sm, &port, &cfg, NULL) == COMMON_OK);

    usb_vbus_evt_t ev = { .present = true, .ts_ns = 400u,
                          .type_hint = USB_TYPE_HINT_UNKNOWN };
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    ev.ts_ns = 450u;
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    HFI_REQ(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_ATTACHED_REPORTED);
    HFI_REQ(sink.calls == 1u && sink.last_present == 1u);

    /* Fault: sink rejects the detach report -> pending, retried later. */
    sink.ret = COMMON_ERR_IO;
    ev.present = false;
    ev.ts_ns = 600u;
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    printf("inject: seam=usb_power_sink report_ret=IO\n");
    HFI_REQ(usb_vbus_sm_tick(&sm, 650u) == COMMON_ERR_IO);
    HFI_REQ(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DETACHED);
    HFI_REQ(usb_vbus_sm_report_pending(&sm) == true);
    HFI_REQ(sm.stats.reports_failed == 1u && sm.pending_present == false);
    printf("observe: status=IO state=%s report_pending=%d reports_failed=%llu\n",
           usb_vbus_state_name(usb_vbus_sm_state(&sm)),
           (int)usb_vbus_sm_report_pending(&sm),
           (unsigned long long)sm.stats.reports_failed);

    /* Restore: sink accepts; tick delivers the pending report. */
    sink.ret = COMMON_OK;
    HFI_REQ(usb_vbus_sm_tick(&sm, 700u) == COMMON_OK);
    HFI_REQ(usb_vbus_sm_report_pending(&sm) == false);
    HFI_REQ(sink.calls == 3u && sink.last_present == 0u);
    HFI_REQ(sm.stats.reports_accepted == 2u);
    printf("restore: report_ret=OK report_pending=0 sink_calls=%llu accepted=%llu\n",
           (unsigned long long)sink.calls, (unsigned long long)sm.stats.reports_accepted);

    /* Fault injection 2: bounced attach is dropped, cancel keeps state stable. */
    ev.present = true;
    ev.ts_ns = 800u;
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    ev.ts_ns = 820u;
    printf("inject: seam=usb_vbus_sm_post bounce_sequence present_ts=800,820,830\n");
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    HFI_REQ(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DEBOUNCE);
    HFI_REQ(sm.stats.bounces == 1u);
    ev.present = false;
    ev.ts_ns = 830u;
    HFI_REQ(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    HFI_REQ(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DETACHED);
    HFI_REQ(sm.stats.debounce_cancels == 1u && sink.calls == 3u);
    printf("observe: bounces=%llu debounce_cancels=%llu state=%s\n",
           (unsigned long long)sm.stats.bounces,
           (unsigned long long)sm.stats.debounce_cancels,
           usb_vbus_state_name(usb_vbus_sm_state(&sm)));
    return 0;
}

/* ---------- HFI-BAT: illegal charger combo + charger read NACK ---------- */

static const char *hfi_chg_state_name(bat_chg_state_t st)
{
    switch (st) {
    case BAT_CHG_UNKNOWN: return "UNKNOWN";
    case BAT_CHG_NO_CHARGER: return "NO_CHARGER";
    case BAT_CHG_CHARGING: return "CHARGING";
    case BAT_CHG_CHARGE_DONE: return "CHARGE_DONE";
    case BAT_CHG_FAULT: return "FAULT";
    default: return "UNKNOWN_ENUM";
    }
}

static const char *hfi_power_state_name(bat_power_state_t st)
{
    switch (st) {
    case BAT_POWER_UNKNOWN: return "UNKNOWN";
    case BAT_POWER_ON_BATTERY: return "ON_BATTERY";
    case BAT_POWER_EXTERNAL: return "EXTERNAL";
    default: return "UNKNOWN_ENUM";
    }
}

static int hfi_bat(void)
{
    bat_charger_mock_t chg;
    bat_charger_mock_init(&chg);
    evt_log_line_t log_store[32];
    evt_log_t log;
    evt_log_init(&log, log_store, 32);
    bat_evt_sub_t subs[1];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 1);
    bat_chg_cfg_t cfg = { .debounce_samples = 0u }; /* test vector */
    bat_chg_sm_t sm;
    HFI_REQ(bat_chg_sm_init(&sm, bat_charger_mock_ops(), &chg, &pub, &log, &cfg) == BAT_OK);
    HFI_REQ(bat_chg_sm_poll(&sm) == BAT_OK);
    HFI_REQ(bat_chg_sm_current_state(&sm) == BAT_CHG_NO_CHARGER);

    /* Fault 1: illegal combination (absent + charging) -> FAULT + UNKNOWN. */
    bat_charger_mock_set_status(&chg, false, true, false);
    printf("inject: seam=bat_charger_mock_status present=0 charge_done=1 fault=0\n");
    HFI_REQ(bat_chg_sm_poll(&sm) == BAT_ERR_ILLEGAL_STATUS);
    HFI_REQ(sm.stats.illegal_status == 1u);
    HFI_REQ(bat_chg_sm_current_state(&sm) == BAT_CHG_FAULT);
    HFI_REQ(bat_chg_sm_current_power(&sm) == BAT_POWER_UNKNOWN);
    const evt_log_line_t *ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == (uint32_t)BAT_LOG_CHG_ILLEGAL &&
            ln->fault == FAULT_INVALID_ARG);
    printf("observe: status=ILLEGAL_STATUS state=%s power=%s illegal_status=%llu "
           "event=CHG_ILLEGAL fault=%s\n",
           hfi_chg_state_name(bat_chg_sm_current_state(&sm)),
           hfi_power_state_name(bat_chg_sm_current_power(&sm)),
           (unsigned long long)sm.stats.illegal_status, fault_code_name(ln->fault));

    /* Fault 2: charger HAL read NACK holds committed state, reports CHARGER. */
    bat_charger_mock_set_status(&chg, true, false, false);
    bat_charger_mock_set_nack(&chg, true);
    bat_chg_state_t before = bat_chg_sm_current_state(&sm);
    printf("inject: seam=bat_charger_mock_nack present=1\n");
    HFI_REQ(bat_chg_sm_poll(&sm) == BAT_ERR_CHARGER);
    HFI_REQ(bat_chg_sm_current_state(&sm) == before);
    HFI_REQ(sm.stats.read_faults == 1u);
    ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == (uint32_t)BAT_LOG_HAL_FAULT &&
            ln->fault == FAULT_HAL);
    printf("observe: status=CHARGER state_held=%s read_faults=%llu event=HAL_FAULT "
           "fault=%s\n",
           hfi_chg_state_name(bat_chg_sm_current_state(&sm)),
           (unsigned long long)sm.stats.read_faults, fault_code_name(ln->fault));

    /* Restore: clear NACK -> next poll commits CHARGING/EXTERNAL. */
    bat_charger_mock_set_nack(&chg, false);
    HFI_REQ(bat_chg_sm_poll(&sm) == BAT_OK);
    HFI_REQ(bat_chg_sm_current_state(&sm) == BAT_CHG_CHARGING);
    HFI_REQ(bat_chg_sm_current_power(&sm) == BAT_POWER_EXTERNAL);
    printf("restore: nack=0 -> state=%s power=%s\n",
           hfi_chg_state_name(bat_chg_sm_current_state(&sm)),
           hfi_power_state_name(bat_chg_sm_current_power(&sm)));
    return 0;
}

/* ---------- HFI-CAM: HAL fault injection (retry recovery + budget abort) ---------- */

static cam_step_t hfi_cam_unknown_step(cam_step_op_t op)
{
    cam_step_t s;
    memset(&s, 0, sizeof(s));
    s.op = op;
    s.target = "UNKNOWN";
    s.payload = "UNKNOWN";
    s.delay = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, "UNK-CAM-07" };
    s.timeout = (cam_ns_value_t){ false, CAM_NS_VALUE_UNSET, "UNK-CAM-07" };
    s.arg0 = (cam_u32_value_t){ false, CAM_U32_VALUE_UNSET, "UNK-CAM-08" };
    s.arg1 = (cam_u32_value_t){ false, CAM_U32_VALUE_UNSET, "UNK-CAM-08" };
    s.source = "UNK-CAM-06";
    return s;
}

static int hfi_cam(void)
{
    cam_step_t steps[CAM_STEP_COUNT];
    for (unsigned i = 0; i < (unsigned)CAM_STEP_COUNT; ++i)
        steps[i] = hfi_cam_unknown_step((cam_step_op_t)i);
    cam_param_t param = { "resolution", COMMON_UNKNOWN_TAG, "UNK-CAM-09" };
    cam_profile_t prof;
    memset(&prof, 0, sizeof(prof));
    prof.profile_id = "hfi_cam_profile";
    prof.version = 1u;
    prof.sensor = COMMON_UNKNOWN_TAG;
    prof.sensor_source = "UNK-CAM-06";
    prof.driver_tag = COMMON_UNKNOWN_TAG;
    prof.driver_source = "UNK-CAM-06";
    prof.profile_source = "UNK-CAM-06";
    prof.steps = steps;
    prof.step_count = CAM_STEP_COUNT;
    prof.params = &param;
    prof.param_count = 1u;
    HFI_REQ(cam_profile_validate(&prof) == CAM_OK);

    cam_hal_mock_record_t hist[32];
    cam_hal_mock_fault_t faults[8];
    cam_hal_mock_t mock;
    HFI_REQ(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK);
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);
    cam_retry_policy_t pol = { .configured = true, .max_retries = 2u }; /* test vector */
    cam_seq_runner_t runner;
    HFI_REQ(cam_seq_runner_init(&runner, cam_hal_mock_ops(), &mock, &pol, &log) == CAM_OK);

    /* Fault 1: two HAL failures on step 2 are recovered by the retry budget. */
    HFI_REQ(cam_hal_mock_inject(&mock, 2u, false, CAM_HAL_FAIL, 2u) == CAM_OK);
    printf("inject: seam=cam_hal_mock_inject step=2 result=FAIL times=2\n");
    HFI_REQ(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    HFI_REQ(runner.stats.steps_ok == 5u && runner.stats.retries == 2u &&
            runner.stats.hal_calls == 7u && runner.stats.completed == true);
    printf("observe: status=OK steps_ok=%llu retries=%llu hal_calls=%llu completed=%d\n",
           (unsigned long long)runner.stats.steps_ok,
           (unsigned long long)runner.stats.retries,
           (unsigned long long)runner.stats.hal_calls, (int)runner.stats.completed);

    /* Fault 2: persistent failure exhausts budget -> CAM_ERR_HAL, run aborted. */
    HFI_REQ(cam_hal_mock_init(&mock, hist, 32, faults, 8) == CAM_OK); /* fresh history */
    HFI_REQ(cam_hal_mock_inject(&mock, 2u, false, CAM_HAL_FAIL, 3u) == CAM_OK);
    printf("inject: seam=cam_hal_mock_inject step=2 result=FAIL times=3 (budget=2)\n");
    HFI_REQ(cam_seq_run(&runner, &prof, NULL) == CAM_ERR_HAL);
    HFI_REQ(runner.stats.steps_fail == 1u && runner.stats.retries == 2u &&
            runner.stats.hal_calls == 5u && runner.stats.completed == false &&
            runner.stats.current_index == 2u);
    for (size_t i = 0; i < cam_hal_mock_history_count(&mock); ++i) {
        const cam_hal_mock_record_t *r = cam_hal_mock_history_at(&mock, i);
        HFI_REQ(r != NULL && r->index != 3u && r->index != 4u);
    }
    const evt_log_line_t *ln = hfi_last_log(&log);
    HFI_REQ(ln != NULL && ln->event_id == (uint32_t)CAM_LOG_STEP_FAIL &&
            ln->fault == FAULT_HAL && ln->arg0 == 2u);
    printf("observe: status=HAL steps_ok=%llu steps_fail=%llu retries=%llu "
           "hal_calls=%llu current_index=%zu event=STEP_FAIL fault=%s\n",
           (unsigned long long)runner.stats.steps_ok,
           (unsigned long long)runner.stats.steps_fail,
           (unsigned long long)runner.stats.retries,
           (unsigned long long)runner.stats.hal_calls, runner.stats.current_index,
           fault_code_name(ln->fault));

    /* Restore: clear injections; rerun completes all steps. */
    cam_hal_mock_clear_injections(&mock);
    HFI_REQ(cam_seq_run(&runner, &prof, NULL) == CAM_OK);
    HFI_REQ(runner.stats.steps_ok == 5u && runner.stats.retries == 0u &&
            runner.stats.completed == true);
    printf("restore: clear injections -> status=OK steps_ok=%llu hal_calls=%llu\n",
           (unsigned long long)runner.stats.steps_ok,
           (unsigned long long)runner.stats.hal_calls);
    return 0;
}

/* ---------- runner ---------- */

typedef struct {
    const char *id;
    const char *mod;
    int (*fn)(void);
} hfi_case_t;

int main(int argc, char **argv)
{
    const hfi_case_t cases[] = {
        { "INT-HFI-01", "SYS", hfi_sys },
        { "INT-HFI-02", "LED", hfi_led },
        { "INT-HFI-03", "CAM", hfi_cam },
        { "INT-HFI-04", "AUD", hfi_aud },
        { "INT-HFI-05", "IMU", hfi_imu },
        { "INT-HFI-06", "WIF", hfi_wif },
        { "INT-HFI-07", "USB", hfi_usb },
        { "INT-HFI-08", "BAT", hfi_bat },
    };
    const size_t n = sizeof(cases) / sizeof(cases[0]);
    const char *filter = (argc > 1) ? argv[1] : NULL;
    int matched = 0;
    int passed = 0;
    int failed = 0;

    printf("S5 host fault-injection driver (plan W6 / matrix INT-HFI-01..08)\n");
    if (filter != NULL)
        printf("filter: module=%s\n", filter);
    for (size_t i = 0; i < n; ++i) {
        if (filter != NULL && strcmp(filter, cases[i].mod) != 0)
            continue;
        matched++;
        int before_checks = g_checks;
        int before_fails = g_fails;
        printf("=== %s HFI-%s ===\n", cases[i].id, cases[i].mod);
        int rc = cases[i].fn();
        int checks = g_checks - before_checks;
        int fails = g_fails - before_fails;
        if (rc == 0 && fails == 0) {
            passed++;
            printf("HFI-%s PASS (%d checks)\n", cases[i].mod, checks);
        } else {
            failed++;
            printf("HFI-%s FAIL (%d failed checks of %d)\n", cases[i].mod, fails, checks);
        }
    }
    printf("TOTAL: %d modules, passed=%d failed=%d checks=%d\n", matched, passed, failed,
           g_checks);
    if (matched == 0) {
        printf("ERROR: no module matched filter %s\n", (filter != NULL) ? filter : "");
        return 2;
    }
    return failed == 0 ? 0 : 1;
}
