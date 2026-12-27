#include "test_harness.h"

#include <string.h>

#include "battery/bat_types.h"
#include "common/evt_log.h"
#include "usb/usb_types.h"

/* USB unit tests (UT-USB-01..04, trace.md §6).
 * Debounce windows, descriptor field numbers and type hints below are test
 * vectors only; they are not product descriptor values (UNK-USB-04/05/06). */

/* ---------- helpers ---------- */

typedef struct {
    usb_power_report_t last;
    uint64_t calls;
    common_status_t ret;
} usb_sink_mock_t;

static common_status_t usb_sink_fn(void *ctx, const usb_power_report_t *evt)
{
    usb_sink_mock_t *s = ctx;
    s->calls++;
    s->last = *evt;
    return s->ret;
}

typedef struct {
    usb_power_if_t port;
    usb_sink_mock_t sink;
    usb_power_sink_ops_t sink_ops;
} usb_power_fixture_t;

static void usb_power_fixture_init(usb_power_fixture_t *f)
{
    memset(f, 0, sizeof(*f));
    f->sink_ops.report = usb_sink_fn;
    TF_CHECK(usb_power_if_init(&f->port) == COMMON_OK);
    TF_CHECK(usb_power_if_bind(&f->port, &f->sink_ops, &f->sink) == COMMON_OK);
}

static usb_desc_set_t make_valid_desc_set(usb_interface_desc_t *iface,
                                          usb_endpoint_desc_t *eps)
{
    usb_desc_set_t s;
    memset(&s, 0, sizeof(s));
    memset(iface, 0, sizeof(*iface));
    memset(eps, 0, 2 * sizeof(*eps));
    /* All values below are structural test vectors, not product values. */
    s.device.length = usb_desc_field_sourced(18);
    s.device.type = usb_desc_field_sourced(1);
    s.device.bcd_usb = usb_desc_field_sourced(0x0200);
    s.device.device_class = usb_desc_field_sourced(0);
    s.device.device_subclass = usb_desc_field_sourced(0);
    s.device.device_protocol = usb_desc_field_sourced(0);
    s.device.max_packet_size0 = usb_desc_field_sourced(64);
    s.device.id_vendor = usb_desc_field_out();
    s.device.id_product = usb_desc_field_out();
    s.device.bcd_device = usb_desc_field_sourced(0x0100);
    s.device.i_manufacturer = usb_desc_field_sourced(0);
    s.device.i_product = usb_desc_field_sourced(0);
    s.device.i_serial = usb_desc_field_out();
    s.device.num_configurations = usb_desc_field_sourced(1);

    s.config.length = usb_desc_field_sourced(9);
    s.config.type = usb_desc_field_sourced(2);
    s.config.total_length = usb_desc_field_sourced(9 + 9 + 7 + 7);
    s.config.num_interfaces = usb_desc_field_sourced(1);
    s.config.config_value = usb_desc_field_sourced(1);
    s.config.i_configuration = usb_desc_field_sourced(0);
    s.config.attributes = usb_desc_field_sourced(0x80);
    s.config.max_power = usb_desc_field_sourced(50);

    iface->length = usb_desc_field_sourced(9);
    iface->type = usb_desc_field_sourced(4);
    iface->interface_number = usb_desc_field_sourced(0);
    iface->alternate_setting = usb_desc_field_sourced(0);
    iface->num_endpoints = usb_desc_field_sourced(2);
    iface->interface_class = usb_desc_field_sourced(14);
    iface->interface_subclass = usb_desc_field_sourced(1);
    iface->interface_protocol = usb_desc_field_sourced(0);
    iface->i_interface = usb_desc_field_sourced(0);

    const uint32_t addrs[2] = { 0x81u, 0x02u };
    for (size_t i = 0; i < 2; ++i) {
        eps[i].length = usb_desc_field_sourced(7);
        eps[i].type = usb_desc_field_sourced(5);
        eps[i].b_endpoint_address = usb_desc_field_sourced(addrs[i]);
        eps[i].bm_attributes = usb_desc_field_sourced(2);
        eps[i].w_max_packet_size = usb_desc_field_sourced(512);
        eps[i].b_interval = usb_desc_field_sourced(1);
    }
    s.interfaces = iface;
    s.interface_count = 1;
    s.endpoints = eps;
    s.endpoint_count = 2;
    s.endpoint_budget = 2;
    return s;
}

/* ---------- UT-USB-01: VBUS debounce + one-way report to BAT ---------- */

static void test_ut_usb_01(void)
{
    usb_vbus_config_t cfg;
    TF_REQUIRE(usb_vbus_config_validate(NULL) == COMMON_ERR_INVALID_ARG);
    cfg = (usb_vbus_config_t){ .debounce_known = false,
                               .debounce_ns = USB_VBUS_DEBOUNCE_NS_UNSET };
    TF_REQUIRE(usb_vbus_config_validate(&cfg) == COMMON_OK);
    cfg.debounce_ns = 10u;
    TF_REQUIRE(usb_vbus_config_validate(&cfg) == COMMON_ERR_INVALID_ARG);
    cfg = (usb_vbus_config_t){ .debounce_known = true, .debounce_ns = 0u };
    TF_REQUIRE(usb_vbus_config_validate(&cfg) == COMMON_ERR_INVALID_ARG);
    cfg.debounce_ns = USB_VBUS_DEBOUNCE_NS_UNSET;
    TF_REQUIRE(usb_vbus_config_validate(&cfg) == COMMON_ERR_INVALID_ARG);
    cfg.debounce_ns = 50u; /* test vector debounce window */
    TF_REQUIRE(usb_vbus_config_validate(&cfg) == COMMON_OK);

    usb_power_fixture_t pf;
    usb_power_fixture_init(&pf);
    evt_log_line_t log_store[64];
    evt_log_t log;
    evt_log_init(&log, log_store, 64);
    usb_vbus_sm_t sm;
    TF_REQUIRE(usb_vbus_sm_init(NULL, &pf.port, &cfg, &log) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_vbus_sm_init(&sm, NULL, &cfg, &log) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_vbus_sm_init(&sm, &pf.port, NULL, &log) == COMMON_ERR_INVALID_ARG);
    usb_vbus_config_t bad_cfg = { .debounce_known = true, .debounce_ns = 0u };
    TF_REQUIRE(usb_vbus_sm_init(&sm, &pf.port, &bad_cfg, &log) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_vbus_sm_init(&sm, &pf.port, &cfg, &log) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DETACHED);
    TF_REQUIRE(!usb_vbus_sm_report_pending(&sm));

    /* Invalid events: UNSET timestamp, bad type hint. */
    usb_vbus_evt_t ev = { .present = true, .ts_ns = MONO_CLOCK_NS_UNSET,
                          .type_hint = USB_TYPE_HINT_UNKNOWN };
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_ERR_INVALID_ARG);
    ev.ts_ns = 100u;
    ev.type_hint = (usb_type_hint_t)USB_TYPE_HINT_COUNT;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(sm.stats.invalid_samples == 2u);
    TF_REQUIRE(usb_vbus_sm_post(NULL, &ev) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_vbus_sm_post(&sm, NULL) == COMMON_ERR_INVALID_ARG);

    /* Stable DETACHED sample is a no-op; stale timestamp rejected. */
    ev = (usb_vbus_evt_t){ .present = false, .ts_ns = 100u,
                           .type_hint = USB_TYPE_HINT_UNKNOWN };
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(sm.stats.samples == 1u && sm.stats.edges == 0u);
    ev.ts_ns = 50u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(sm.stats.stale_samples == 1u);
    ev.ts_ns = 200u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(sm.stats.edges == 0u && pf.sink.calls == 0u);

    /* Edge enters DEBOUNCE; bounce counted; return to stable cancels. */
    ev.present = true;
    ev.ts_ns = 300u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DEBOUNCE);
    TF_REQUIRE(sm.candidate_present == true && sm.candidate_since_ns == 300u);
    TF_REQUIRE(sm.stats.edges == 1u);
    const evt_log_line_t *ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln->event_id == USB_EVT_ID_DEBOUNCE_START && ln->arg0 == 1u);
    ev.ts_ns = 320u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(sm.stats.bounces == 1u && sm.window_bounces == 1u);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln->event_id == USB_EVT_ID_BOUNCE_DROPPED && ln->arg1 == 1u);
    ev.present = false;
    ev.ts_ns = 330u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DETACHED);
    TF_REQUIRE(sm.stats.debounce_cancels == 1u && pf.sink.calls == 0u);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln->event_id == USB_EVT_ID_DEBOUNCE_CANCEL);

    /* Clean attach: window elapses at the sample timestamp; report sent once. */
    ev.present = true;
    ev.ts_ns = 400u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DEBOUNCE);
    ev.ts_ns = 449u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DEBOUNCE);
    TF_REQUIRE(sm.stats.bounces == 2u);
    ev.ts_ns = 450u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_ATTACHED_REPORTED);
    TF_REQUIRE(sm.stats.attaches == 1u);
    TF_REQUIRE(pf.sink.calls == 1u);
    TF_REQUIRE(pf.sink.last.source == POWER_EVT_SRC_USB && pf.sink.last.present == true);
    TF_REQUIRE(sm.stats.reports_accepted == 1u && !usb_vbus_sm_report_pending(&sm));
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln->event_id == USB_EVT_ID_REPORT_ACCEPTED && ln->arg0 == 1u);

    /* Repeated present samples while attached do not re-report (idempotent). */
    ev.ts_ns = 500u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(pf.sink.calls == 1u && usb_vbus_sm_state(&sm) == USB_VBUS_STATE_ATTACHED_REPORTED);
    TF_REQUIRE(sm.stats.edges == 2u); /* two candidate edges so far */

    /* Tick with a stale timestamp is rejected and logged as STALE_SAMPLE. */
    TF_REQUIRE(usb_vbus_sm_tick(&sm, 450u) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(sm.stats.stale_samples == 2u);
    ln = evt_log_at(&log, evt_log_count(&log) - 1);
    TF_REQUIRE(ln->event_id == USB_EVT_ID_STALE_SAMPLE && ln->arg1 == 1u);
    TF_REQUIRE(usb_vbus_sm_tick(&sm, MONO_CLOCK_NS_UNSET) == COMMON_ERR_INVALID_ARG);

    /* Detach confirmed by tick; the report carries no type hint. */
    ev.present = false;
    ev.ts_ns = 600u;
    ev.type_hint = USB_TYPE_HINT_UNKNOWN;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DEBOUNCE);
    TF_REQUIRE(usb_vbus_sm_tick(&sm, 650u) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_DETACHED);
    TF_REQUIRE(sm.stats.detaches == 1u && pf.sink.calls == 2u);
    TF_REQUIRE(pf.sink.last.present == false &&
               pf.sink.last.type_hint == (uint32_t)USB_TYPE_HINT_UNKNOWN);
    TF_REQUIRE(usb_vbus_sm_tick(&sm, 700u) == COMMON_OK);
    TF_REQUIRE(pf.sink.calls == 2u);

    /* Failed report stays pending and is retried by tick; state already moved. */
    pf.sink.ret = COMMON_ERR_IO;
    ev.present = true;
    ev.ts_ns = 800u;
    TF_REQUIRE(usb_vbus_sm_post(&sm, &ev) == COMMON_OK);
    TF_REQUIRE(usb_vbus_sm_tick(&sm, 850u) == COMMON_ERR_IO);
    TF_REQUIRE(usb_vbus_sm_state(&sm) == USB_VBUS_STATE_ATTACHED_REPORTED);
    TF_REQUIRE(usb_vbus_sm_report_pending(&sm));
    TF_REQUIRE(sm.pending_present == true);
    TF_REQUIRE(sm.stats.reports_failed == 1u);
    TF_REQUIRE(pf.sink.calls == 3u);
    pf.sink.ret = COMMON_OK;
    TF_REQUIRE(usb_vbus_sm_tick(&sm, 900u) == COMMON_OK);
    TF_REQUIRE(!usb_vbus_sm_report_pending(&sm));
    TF_REQUIRE(pf.sink.calls == 4u && pf.sink.last.present == true);
    TF_REQUIRE(sm.stats.reports_accepted == 3u);

    /* Edge while debounce window is unconfigured: rejected, state unchanged. */
    usb_power_fixture_t pf2;
    usb_power_fixture_init(&pf2);
    usb_vbus_sm_t unconf;
    usb_vbus_config_t unconf_cfg = { .debounce_known = false,
                                     .debounce_ns = USB_VBUS_DEBOUNCE_NS_UNSET };
    TF_REQUIRE(usb_vbus_sm_init(&unconf, &pf2.port, &unconf_cfg, &log) == COMMON_OK);
    usb_vbus_evt_t unev = { .present = true, .ts_ns = 10u,
                            .type_hint = USB_TYPE_HINT_UNKNOWN };
    TF_REQUIRE(usb_vbus_sm_post(&unconf, &unev) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(usb_vbus_sm_state(&unconf) == USB_VBUS_STATE_DETACHED);
    TF_REQUIRE(unconf.stats.not_configured == 1u && pf2.sink.calls == 0u);

    TF_REQUIRE(strcmp(usb_vbus_state_name(USB_VBUS_STATE_DETACHED), "DETACHED") == 0);
    TF_REQUIRE(strcmp(usb_vbus_state_name(USB_VBUS_STATE_DEBOUNCE), "DEBOUNCE") == 0);
    TF_REQUIRE(strcmp(usb_vbus_state_name(USB_VBUS_STATE_ATTACHED_REPORTED),
                      "ATTACHED_REPORTED") == 0);
    TF_REQUIRE(strcmp(usb_vbus_state_name(USB_VBUS_STATE_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(usb_vbus_sm_state(NULL) == USB_VBUS_STATE_COUNT);
    TF_REQUIRE(!usb_vbus_sm_report_pending(NULL));
}

/* ---------- UT-USB-02: single-writer report port + BAT decision integration ---------- */

typedef struct {
    bat_evt_t items[8];
    size_t count;
} usb_bat_sub_rec_t;

static void usb_bat_sub(void *ctx, const bat_evt_t *evt)
{
    usb_bat_sub_rec_t *r = ctx;
    if (r->count < sizeof(r->items) / sizeof(r->items[0]))
        r->items[r->count++] = *evt;
}

static void test_ut_usb_02(void)
{
    usb_power_if_t port;
    TF_REQUIRE(usb_power_if_init(NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_power_if_init(&port) == COMMON_OK);
    TF_REQUIRE(!usb_power_if_is_bound(&port));

    usb_sink_mock_t sink;
    memset(&sink, 0, sizeof(sink));
    usb_power_sink_ops_t ops = { .report = usb_sink_fn };
    usb_power_sink_ops_t bad_ops = { .report = NULL };
    usb_power_report_t rep = { .source = POWER_EVT_SRC_USB, .present = true,
                               .type_hint = (uint32_t)USB_TYPE_HINT_UNKNOWN };

    TF_REQUIRE(usb_power_if_bind(NULL, &ops, &sink) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_power_if_bind(&port, NULL, &sink) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_power_if_bind(&port, &bad_ops, &sink) == COMMON_ERR_INVALID_ARG);

    /* Unbound report is counted and dropped (caller keeps it pending). */
    TF_REQUIRE(usb_power_if_report(&port, &rep) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(port.dropped_unbound == 1u);
    TF_REQUIRE(usb_power_if_report(NULL, &rep) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_power_if_report(&port, NULL) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(usb_power_if_report(&port, &rep) == COMMON_ERR_NOT_CONFIGURED);

    /* Single writer: same pair idempotent, any different second binding blocked. */
    TF_REQUIRE(usb_power_if_bind(&port, &ops, &sink) == COMMON_OK);
    TF_REQUIRE(usb_power_if_is_bound(&port));
    TF_REQUIRE(usb_power_if_bind(&port, &ops, &sink) == COMMON_OK);
    usb_sink_mock_t sink2;
    memset(&sink2, 0, sizeof(sink2));
    TF_REQUIRE(usb_power_if_bind(&port, &ops, &sink2) == COMMON_ERR_BLOCKED);
    TF_REQUIRE(port.rejected_rebinds == 1u);
    usb_power_sink_ops_t ops2 = { .report = usb_sink_fn };
    TF_REQUIRE(usb_power_if_bind(&port, &ops2, &sink) == COMMON_ERR_BLOCKED);
    TF_REQUIRE(port.rejected_rebinds == 2u);

    /* Payload validation and delivery counters. */
    usb_power_report_t bad = rep;
    bad.source = POWER_EVT_SRC_UNKNOWN;
    TF_REQUIRE(usb_power_if_report(&port, &bad) == COMMON_ERR_INVALID_ARG);
    bad = rep;
    bad.source = POWER_EVT_SRC_COUNT;
    TF_REQUIRE(usb_power_if_report(&port, &bad) == COMMON_ERR_INVALID_ARG);
    bad = rep;
    bad.type_hint = (uint32_t)USB_TYPE_HINT_COUNT;
    TF_REQUIRE(usb_power_if_report(&port, &bad) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(sink.calls == 0u && port.reports == 0u);

    TF_REQUIRE(usb_power_if_report(&port, &rep) == COMMON_OK);
    TF_REQUIRE(sink.calls == 1u && sink.last.source == POWER_EVT_SRC_USB &&
               sink.last.present == true &&
               sink.last.type_hint == (uint32_t)USB_TYPE_HINT_UNKNOWN);
    TF_REQUIRE(port.reports == 1u && port.accepted == 1u && port.rejected == 0u);
    sink.ret = COMMON_ERR_IO;
    TF_REQUIRE(usb_power_if_report(&port, &rep) == COMMON_ERR_IO);
    TF_REQUIRE(port.reports == 2u && port.accepted == 1u && port.rejected == 1u);
    sink.ret = COMMON_OK;
    TF_REQUIRE(!usb_power_if_is_bound(NULL));

    /* End-to-end: USB report -> bat_power_sink_ops -> bat_post_power_evt. */
    bat_charger_mock_t chg;
    bat_charger_mock_init(&chg);
    bat_charger_mock_set_status(&chg, true, false, false); /* present, charging */
    bat_evt_sub_t subs[2];
    bat_evt_pub_t pub;
    bat_evt_pub_init(&pub, subs, 2);
    usb_bat_sub_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    TF_REQUIRE(bat_evt_pub_subscribe(&pub, usb_bat_sub, &rec) == BAT_OK);
    evt_log_line_t bat_log_store[32];
    evt_log_t bat_log;
    evt_log_init(&bat_log, bat_log_store, 32);
    bat_chg_sm_t bat;
    bat_chg_cfg_t bcfg = { .debounce_samples = 0u }; /* first observation commits */
    TF_REQUIRE(bat_chg_sm_init(&bat, bat_charger_mock_ops(), &chg, &pub, &bat_log, &bcfg) ==
               BAT_OK);
    TF_REQUIRE(bat_chg_sm_poll(&bat) == BAT_OK);
    TF_REQUIRE(bat_chg_sm_current_state(&bat) == BAT_CHG_CHARGING);
    TF_REQUIRE(bat_chg_sm_current_power(&bat) == BAT_POWER_EXTERNAL);

    usb_power_if_t usb_to_bat;
    TF_REQUIRE(usb_power_if_init(&usb_to_bat) == COMMON_OK);
    TF_REQUIRE(usb_power_if_bind(&usb_to_bat, bat_power_sink_ops(), &bat) == COMMON_OK);
    usb_power_report_t usb_rep = { .source = POWER_EVT_SRC_USB, .present = true,
                                   .type_hint = 0u };
    TF_REQUIRE(usb_power_if_report(&usb_to_bat, &usb_rep) == COMMON_OK);
    TF_REQUIRE(bat.stats.power_events == 1u && bat.input_reported &&
               bat.input_present == true);
    TF_REQUIRE(bat_chg_sm_current_power(&bat) == BAT_POWER_EXTERNAL);
    uint64_t changes = bat.stats.power_changes;
    /* Repeating the same report is idempotent for the BAT decision. */
    TF_REQUIRE(usb_power_if_report(&usb_to_bat, &usb_rep) == COMMON_OK);
    TF_REQUIRE(bat.stats.power_events == 2u && bat.stats.power_changes == changes);

    /* Conflict (charger present, report absent) -> UNKNOWN + publish. */
    usb_rep.present = false;
    TF_REQUIRE(usb_power_if_report(&usb_to_bat, &usb_rep) == COMMON_OK);
    TF_REQUIRE(bat_chg_sm_current_power(&bat) == BAT_POWER_UNKNOWN);
    TF_REQUIRE(bat.stats.conflicting_inputs == 1u && bat.stats.power_changes == changes + 1u);
    TF_REQUIRE(rec.count >= 1u && rec.items[rec.count - 1u].kind == BAT_EVT_POWER_STATE &&
               rec.items[rec.count - 1u].code == (uint32_t)BAT_POWER_UNKNOWN);
    /* Agreement restores EXTERNAL. */
    usb_rep.present = true;
    TF_REQUIRE(usb_power_if_report(&usb_to_bat, &usb_rep) == COMMON_OK);
    TF_REQUIRE(bat_chg_sm_current_power(&bat) == BAT_POWER_EXTERNAL);
    TF_REQUIRE(rec.items[rec.count - 1u].code == (uint32_t)BAT_POWER_EXTERNAL);

    /* Adapter maps BAT result codes. */
    const power_evt_sink_ops_t *sink_ops = bat_power_sink_ops();
    power_evt_t pe = { .source = POWER_EVT_SRC_UNKNOWN, .present = true, .type_hint = 0u };
    TF_REQUIRE(sink_ops->report(&bat, &pe) == COMMON_ERR_UNKNOWN_EVENT);
    TF_REQUIRE(sink_ops->report(NULL, &usb_rep) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(sink_ops->report(&bat, NULL) == COMMON_ERR_INVALID_ARG);
}

/* ---------- UT-USB-03: descriptor structural validation ---------- */

static void test_ut_usb_03(void)
{
    usb_interface_desc_t iface;
    usb_endpoint_desc_t eps[2];
    usb_desc_set_t set = make_valid_desc_set(&iface, eps);
    usb_desc_result_t res;

    /* Baseline structure is complete and consistent. */
    TF_REQUIRE(usb_desc_validate(&set, &res) == COMMON_OK);
    TF_REQUIRE(res.err == USB_DESC_ERR_NONE && res.kind == USB_DESC_KIND_SET &&
               res.index == 0u);

    /* NULL / missing array shapes. */
    TF_REQUIRE(usb_desc_validate(NULL, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_NULL_ARG && res.kind == USB_DESC_KIND_SET);
    TF_REQUIRE(usb_desc_validate(NULL, NULL) == COMMON_ERR_INVALID_ARG);
    usb_desc_set_t s = set;
    s.interfaces = NULL;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_NULL_ARG);
    s = set;
    s.endpoints = NULL;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_NULL_ARG);

    /* Required fields: UNKNOWN -> NOT_CONFIGURED with attribution. */
    s = set;
    s.device.length = usb_desc_field_unknown();
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN && res.kind == USB_DESC_KIND_DEVICE);
    s = set;
    s.config.max_power = usb_desc_field_unknown();
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN &&
               res.kind == USB_DESC_KIND_CONFIGURATION);
    s = set;
    s.interfaces = &iface;
    usb_interface_desc_t iface_mut = iface;
    iface_mut.interface_class = usb_desc_field_unknown();
    s.interfaces = &iface_mut;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN &&
               res.kind == USB_DESC_KIND_INTERFACE && res.index == 0u);

    /* OUT (production identity) must stay OUT: a sourced value is out of scope. */
    s = set;
    s.device.id_vendor = usb_desc_field_sourced(0x1234u); /* test vector */
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_OUT_OF_SCOPE && res.kind == USB_DESC_KIND_DEVICE);
    s = set;
    s.device.i_serial = usb_desc_field_unknown();
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN && res.kind == USB_DESC_KIND_DEVICE);
    s = set;
    s.device.id_product = (usb_desc_field_t){ (usb_desc_val_state_t)USB_DESC_VAL_COUNT, 0u };
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_ENUM_RANGE && res.kind == USB_DESC_KIND_DEVICE);

    /* Consistency checks. */
    s = set;
    s.device.num_configurations = usb_desc_field_sourced(2);
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_COUNT_INCONSISTENT &&
               res.kind == USB_DESC_KIND_DEVICE);
    s = set;
    s.config.num_interfaces = usb_desc_field_sourced(2);
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_COUNT_INCONSISTENT &&
               res.kind == USB_DESC_KIND_CONFIGURATION);
    s = set;
    s.config.total_length = usb_desc_field_sourced(9 + 9 + 7 + 7 + 1);
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_LENGTH_INCONSISTENT &&
               res.kind == USB_DESC_KIND_CONFIGURATION);

    /* Duplicate endpoint address. */
    usb_endpoint_desc_t eps_dup[2];
    usb_desc_set_t dset = make_valid_desc_set(&iface, eps_dup);
    eps_dup[1].b_endpoint_address = eps_dup[0].b_endpoint_address;
    TF_REQUIRE(usb_desc_validate(&dset, &res) == COMMON_ERR_INVALID_ARG);
    TF_REQUIRE(res.err == USB_DESC_ERR_ENDPOINT_DUP &&
               res.kind == USB_DESC_KIND_ENDPOINT && res.index == 1u);

    /* Endpoint budget (UNK-USB-04): enforced only when caller supplies one. */
    s = set;
    s.endpoint_budget = 1u;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_FULL);
    TF_REQUIRE(res.err == USB_DESC_ERR_ENDPOINT_BUDGET && res.kind == USB_DESC_KIND_SET);
    s = set;
    s.endpoint_budget = 0u;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_ERR_FULL);
    s = set;
    s.endpoint_budget = 2u;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_OK);
    s = set;
    s.endpoint_budget = USB_ENDPOINT_BUDGET_UNSET;
    TF_REQUIRE(usb_desc_validate(&s, &res) == COMMON_OK);

    /* Optional result pointer. */
    TF_REQUIRE(usb_desc_validate(&set, NULL) == COMMON_OK);
}

/* ---------- UT-USB-04: descriptor template / budget placeholder / names ---------- */

static void test_ut_usb_04(void)
{
    /* Field constructors. */
    usb_desc_field_t f = usb_desc_field_unknown();
    TF_REQUIRE(f.state == USB_DESC_VAL_UNKNOWN && f.value == 0u);
    f = usb_desc_field_sourced(42u); /* test vector */
    TF_REQUIRE(f.state == USB_DESC_VAL_SOURCED && f.value == 42u);
    f = usb_desc_field_out();
    TF_REQUIRE(f.state == USB_DESC_VAL_OUT && f.value == 0u);

    /* Template is structure-only: required fields UNKNOWN, OUT identity OUT. */
    const usb_desc_set_t *tpl = usb_desc_tbl_template();
    TF_REQUIRE(tpl != NULL);
    TF_REQUIRE(tpl->device.length.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.type.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.bcd_usb.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.device_class.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.device_subclass.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.device_protocol.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.max_packet_size0.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.bcd_device.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.i_manufacturer.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.i_product.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.num_configurations.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->device.id_vendor.state == USB_DESC_VAL_OUT);
    TF_REQUIRE(tpl->device.id_product.state == USB_DESC_VAL_OUT);
    TF_REQUIRE(tpl->device.i_serial.state == USB_DESC_VAL_OUT);
    TF_REQUIRE(tpl->config.length.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->config.max_power.state == USB_DESC_VAL_UNKNOWN);
    TF_REQUIRE(tpl->interfaces == NULL && tpl->interface_count == 0u);
    TF_REQUIRE(tpl->endpoints == NULL && tpl->endpoint_count == 0u);
    TF_REQUIRE(tpl->endpoint_budget == USB_ENDPOINT_BUDGET_UNSET);

    /* Template alone is incomplete (no sourced value guessed). */
    usb_desc_result_t res;
    TF_REQUIRE(usb_desc_validate(tpl, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN && res.kind == USB_DESC_KIND_DEVICE &&
               res.index == 0u);

    /* Template-shaped set with sourced fields (no interfaces/endpoints) is valid. */
    usb_desc_set_t minimal;
    memset(&minimal, 0, sizeof(minimal));
    minimal.device = tpl->device;
    minimal.device.length = usb_desc_field_sourced(18);
    minimal.device.type = usb_desc_field_sourced(1);
    minimal.device.bcd_usb = usb_desc_field_sourced(0x0200);
    minimal.device.device_class = usb_desc_field_sourced(0);
    minimal.device.device_subclass = usb_desc_field_sourced(0);
    minimal.device.device_protocol = usb_desc_field_sourced(0);
    minimal.device.max_packet_size0 = usb_desc_field_sourced(64);
    minimal.device.bcd_device = usb_desc_field_sourced(0x0100);
    minimal.device.i_manufacturer = usb_desc_field_sourced(0);
    minimal.device.i_product = usb_desc_field_sourced(0);
    minimal.device.num_configurations = usb_desc_field_sourced(1);
    minimal.config.length = usb_desc_field_sourced(9);
    minimal.config.type = usb_desc_field_sourced(2);
    minimal.config.total_length = usb_desc_field_sourced(9);
    minimal.config.num_interfaces = usb_desc_field_sourced(0);
    minimal.config.config_value = usb_desc_field_sourced(1);
    minimal.config.i_configuration = usb_desc_field_sourced(0);
    minimal.config.attributes = usb_desc_field_sourced(0x80);
    minimal.config.max_power = usb_desc_field_sourced(50);
    minimal.endpoint_budget = USB_ENDPOINT_BUDGET_UNSET;
    TF_REQUIRE(usb_desc_validate(&minimal, &res) == COMMON_OK);
    /* Budget placeholder UNSET is not enforced (no assumed ceiling). */
    usb_interface_desc_t iface;
    usb_endpoint_desc_t eps[2];
    usb_desc_set_t full = make_valid_desc_set(&iface, eps);
    full.endpoint_budget = USB_ENDPOINT_BUDGET_UNSET;
    TF_REQUIRE(usb_desc_validate(&full, &res) == COMMON_OK);
    full.endpoint_budget = 1u;
    TF_REQUIRE(usb_desc_validate(&full, &res) == COMMON_ERR_FULL);
    TF_REQUIRE(res.err == USB_DESC_ERR_ENDPOINT_BUDGET);

    /* Endpoint field attribution at index 1. */
    usb_endpoint_desc_t eps_mut[2];
    usb_interface_desc_t iface_mut;
    usb_desc_set_t set_mut = make_valid_desc_set(&iface_mut, eps_mut);
    eps_mut[1].b_interval = usb_desc_field_unknown();
    TF_REQUIRE(usb_desc_validate(&set_mut, &res) == COMMON_ERR_NOT_CONFIGURED);
    TF_REQUIRE(res.err == USB_DESC_ERR_FIELD_UNKNOWN &&
               res.kind == USB_DESC_KIND_ENDPOINT && res.index == 1u);

    /* Name tables. */
    TF_REQUIRE(strcmp(usb_desc_err_name(USB_DESC_ERR_NONE), "none") == 0);
    TF_REQUIRE(strcmp(usb_desc_err_name(USB_DESC_ERR_FIELD_UNKNOWN), "field_unknown") == 0);
    TF_REQUIRE(strcmp(usb_desc_err_name(USB_DESC_ERR_OUT_OF_SCOPE), "out_of_scope") == 0);
    TF_REQUIRE(strcmp(usb_desc_err_name(USB_DESC_ERR_ENDPOINT_BUDGET), "endpoint_budget") == 0);
    TF_REQUIRE(strcmp(usb_desc_err_name(USB_DESC_ERR_COUNT), COMMON_UNKNOWN_TAG) == 0);
    TF_REQUIRE(strcmp(usb_desc_kind_name(USB_DESC_KIND_DEVICE), "device") == 0);
    TF_REQUIRE(strcmp(usb_desc_kind_name(USB_DESC_KIND_SET), "set") == 0);
    TF_REQUIRE(strcmp(usb_desc_kind_name(USB_DESC_KIND_COUNT), COMMON_UNKNOWN_TAG) == 0);
}

const ut_case_t usb_cases[] = {
    UT_CASE("UT-USB-01", test_ut_usb_01),
    UT_CASE("UT-USB-02", test_ut_usb_02),
    UT_CASE("UT-USB-03", test_ut_usb_03),
    UT_CASE("UT-USB-04", test_ut_usb_04),
};

const size_t usb_cases_count = sizeof(usb_cases) / sizeof(usb_cases[0]);
