#include "cam_profile.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* CSV -> C table generator (WP-S3-CAM-02, design.md §3.6).
 *
 * Pure C11, no external tool or dynamic allocation. Input schema (rows must be
 * grouped in this order; blank lines and '#' comments are ignored):
 *   profile,<id>,<version>,<sensor>,<sensor_source>,<driver_tag>,
 *           <driver_source>,<profile_source>
 *   param,<name>,<value>,<source>
 *   step,<op>,<target>,<payload>,<delay>,<timeout>,<arg0>,<arg1>,<source>
 *
 * Numeric cells are decimal digits or an explicit unknown token
 * (UNKNOWN / UNK-* / P-*). A unknown token is emitted as known=false with its
 * reference; no default number is ever synthesised. The emitted fragment
 * defines `const cam_profile_t <symbol>` plus its static step/param tables.
 * Field/line copying uses fixed buffers sized for generated source text; a
 * longer row returns CAM_ERR_FULL (not a hardware parameter).
 */

#define CAM_GEN_COLS 9u
#define CAM_GEN_FIELD_CAP 512u
#define CAM_GEN_SYMBOL_CAP 128u

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    bool overflow;
} gen_out_t;

static void out_append(gen_out_t *o, const char *s)
{
    if (o->overflow)
        return;
    size_t n = strlen(s);
    if (n >= o->cap - o->len) {
        o->overflow = true;
        return;
    }
    memcpy(o->buf + o->len, s, n);
    o->len += n;
    o->buf[o->len] = '\0';
}

static void out_appendf(gen_out_t *o, const char *fmt, ...)
{
    if (o->overflow)
        return;
    char tmp[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof(tmp)) {
        o->overflow = true;
        return;
    }
    out_append(o, tmp);
}

static void out_append_c_string(gen_out_t *o, const char *s)
{
    out_append(o, "\"");
    for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; ++p) {
        unsigned char c = *p;
        if (c == '\\' || c == '"') {
            char pair[2] = { (char)c, '\0' };
            out_append(o, "\\");
            out_append(o, pair);
        } else if (c == '\n') {
            out_append(o, "\\n");
        } else if (c == '\r') {
            out_append(o, "\\r");
        } else if (c == '\t') {
            out_append(o, "\\t");
        } else if (c < 0x20u || c >= 0x7fu) {
            out_appendf(o, "\\%03o", (unsigned)c);
        } else {
            char one[2] = { (char)c, '\0' };
            out_append(o, one);
        }
    }
    out_append(o, "\"");
}

static bool nonempty(const char *s)
{
    return s != NULL && s[0] != '\0';
}

static bool source_is_sourced(const char *source)
{
    cam_source_kind_t kind = cam_source_classify(source);
    return kind == CAM_SOURCE_KIND_BASELINE || kind == CAM_SOURCE_KIND_OTHER;
}

static bool metadata_source_ok(const char *value, const char *source)
{
    if (!nonempty(value) || !nonempty(source))
        return false;
    if (cam_token_marks_unknown(value))
        return true;
    return source_is_sourced(source);
}

static bool all_digits(const char *s)
{
    if (!nonempty(s))
        return false;
    for (const char *p = s; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9')
            return false;
    }
    return true;
}

static bool parse_u64_dec(const char *s, uint64_t *out)
{
    if (!all_digits(s) || out == NULL)
        return false;
    uint64_t v = 0;
    for (const char *p = s; *p != '\0'; ++p) {
        uint64_t d = (uint64_t)(*p - '0');
        if (v > (UINT64_MAX - d) / 10u)
            return false;
        v = v * 10u + d;
    }
    *out = v;
    return true;
}

typedef struct {
    bool known;
    uint64_t value;
    const char *unknown_ref;
} parsed_num_t;

static cam_status_t parse_num_token(const char *token, uint64_t max_value,
                                    parsed_num_t *out)
{
    if (!nonempty(token))
        return CAM_ERR_SCHEMA;
    if (cam_token_marks_unknown(token)) {
        out->known = false;
        out->value = 0u;
        out->unknown_ref = token;
        return CAM_OK;
    }
    uint64_t v = 0;
    if (!parse_u64_dec(token, &v) || v > max_value)
        return CAM_ERR_SCHEMA;
    out->known = true;
    out->value = v;
    out->unknown_ref = NULL;
    return CAM_OK;
}

/* Parses one CSV line into fixed field buffers. Supports double-quoted fields
 * with doubled quotes; rejects control characters inside a field. */
static cam_status_t parse_csv_line(const char *line, size_t len,
                                   char fields[CAM_GEN_COLS][CAM_GEN_FIELD_CAP],
                                   size_t *field_count)
{
    *field_count = 0u;
    size_t i = 0u;
    while (i < len && (line[i] == ' ' || line[i] == '\t'))
        ++i;
    if (i == len || line[i] == '#')
        return CAM_OK; /* blank or comment */

    for (;;) {
        if (*field_count >= CAM_GEN_COLS)
            return CAM_ERR_SCHEMA;
        char *dst = fields[*field_count];
        size_t d = 0u;
        while (i < len && (line[i] == ' ' || line[i] == '\t'))
            ++i;

        if (i < len && line[i] == '"') {
            ++i;
            bool closed = false;
            while (i < len) {
                char c = line[i];
                if (c == '"') {
                    if (i + 1u < len && line[i + 1u] == '"') {
                        if (d + 1u >= CAM_GEN_FIELD_CAP)
                            return CAM_ERR_FULL;
                        dst[d++] = '"';
                        i += 2u;
                        continue;
                    }
                    ++i;
                    closed = true;
                    break;
                }
                if (c == '\n' || c == '\r')
                    return CAM_ERR_SCHEMA;
                if (d + 1u >= CAM_GEN_FIELD_CAP)
                    return CAM_ERR_FULL;
                dst[d++] = c;
                ++i;
            }
            if (!closed)
                return CAM_ERR_SCHEMA;
            while (i < len && (line[i] == ' ' || line[i] == '\t'))
                ++i;
            if (i < len && line[i] != ',')
                return CAM_ERR_SCHEMA;
        } else {
            size_t start = i;
            while (i < len && line[i] != ',') {
                if (line[i] == '\n' || line[i] == '\r' || line[i] == '"')
                    return CAM_ERR_SCHEMA;
                ++i;
            }
            size_t end = i;
            while (end > start && (line[end - 1u] == ' ' || line[end - 1u] == '\t'))
                --end;
            if (end - start + 1u >= CAM_GEN_FIELD_CAP)
                return CAM_ERR_FULL;
            memcpy(dst, line + start, end - start);
            d = end - start;
        }

        dst[d] = '\0';
        (*field_count)++;

        if (i < len) {
            if (line[i] != ',')
                return CAM_ERR_SCHEMA;
            ++i;
            continue;
        }
        break;
    }
    return CAM_OK;
}

static bool parse_op(const char *name, cam_step_op_t *out)
{
    for (unsigned i = 0u; i < (unsigned)CAM_STEP_COUNT; ++i) {
        cam_step_op_t op = (cam_step_op_t)i;
        if (strcmp(name, cam_step_op_name(op)) == 0) {
            *out = op;
            return true;
        }
    }
    return false;
}

static void emit_unknown_or_known_ns(gen_out_t *o, const parsed_num_t *v)
{
    if (v->known) {
        out_appendf(o, "{ .known = true, .ns = UINT64_C(%" PRIu64 "), .unknown_ref = NULL }",
                    v->value);
    } else {
        out_append(o, "{ .known = false, .ns = CAM_NS_VALUE_UNSET, .unknown_ref = ");
        out_append_c_string(o, v->unknown_ref);
        out_append(o, " }");
    }
}

static void emit_unknown_or_known_u32(gen_out_t *o, const parsed_num_t *v)
{
    if (v->known) {
        out_appendf(o, "{ .known = true, .value = UINT32_C(%" PRIu64 "), .unknown_ref = NULL }",
                    v->value);
    } else {
        out_append(o, "{ .known = false, .value = CAM_U32_VALUE_UNSET, .unknown_ref = ");
        out_append_c_string(o, v->unknown_ref);
        out_append(o, " }");
    }
}

static const char *op_enum_name(cam_step_op_t op)
{
    switch (op) {
    case CAM_STEP_POWER_RAIL:
        return "CAM_STEP_POWER_RAIL";
    case CAM_STEP_CLOCK:
        return "CAM_STEP_CLOCK";
    case CAM_STEP_RESET_RELEASE:
        return "CAM_STEP_RESET_RELEASE";
    case CAM_STEP_I2C_INIT_WRITE:
        return "CAM_STEP_I2C_INIT_WRITE";
    case CAM_STEP_STREAM_START:
        return "CAM_STEP_STREAM_START";
    case CAM_STEP_COUNT:
    default:
        return "CAM_STEP_COUNT";
    }
}

static void emit_step(gen_out_t *o, cam_step_op_t op, const char *target,
                      const char *payload, const parsed_num_t *delay,
                      const parsed_num_t *timeout, const parsed_num_t *arg0,
                      const parsed_num_t *arg1, const char *source)
{
    out_appendf(o, "    { .op = %s, .target = ", op_enum_name(op));
    out_append_c_string(o, target);
    out_append(o, ", .payload = ");
    out_append_c_string(o, payload);
    out_append(o, ",\n      .delay = ");
    emit_unknown_or_known_ns(o, delay);
    out_append(o, ",\n      .timeout = ");
    emit_unknown_or_known_ns(o, timeout);
    out_append(o, ",\n      .arg0 = ");
    emit_unknown_or_known_u32(o, arg0);
    out_append(o, ",\n      .arg1 = ");
    emit_unknown_or_known_u32(o, arg1);
    out_append(o, ",\n      .source = ");
    out_append_c_string(o, source);
    out_append(o, " },\n");
}

static void sanitize_symbol(const char *id, char *symbol, size_t cap)
{
    static const char prefix[] = "cam_profile_";
    size_t n = 0u;
    for (size_t i = 0u; prefix[i] != '\0' && n + 1u < cap; ++i)
        symbol[n++] = prefix[i];
    for (const char *p = id; *p != '\0' && n + 1u < cap; ++p) {
        unsigned char c = (unsigned char)*p;
        bool ident = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                     (c >= '0' && c <= '9') || c == '_';
        symbol[n++] = ident ? (char)c : '_';
    }
    if (n == 0u && cap > 0u)
        symbol[n++] = 'p';
    symbol[n] = '\0';
}

cam_status_t cam_profile_gen_c(const char *csv, char *out, size_t out_cap,
                               size_t *out_len)
{
    if (out_len != NULL)
        *out_len = 0u;
    if (csv == NULL || out == NULL || out_cap == 0u)
        return CAM_ERR_INVALID_ARG;
    out[0] = '\0';

    gen_out_t o = { .buf = out, .cap = out_cap, .len = 0u, .overflow = false };
    char fields[CAM_GEN_COLS][CAM_GEN_FIELD_CAP];
    char meta_id[CAM_GEN_FIELD_CAP];
    char meta_sensor[CAM_GEN_FIELD_CAP];
    char meta_sensor_source[CAM_GEN_FIELD_CAP];
    char meta_driver[CAM_GEN_FIELD_CAP];
    char meta_driver_source[CAM_GEN_FIELD_CAP];
    char meta_profile_source[CAM_GEN_FIELD_CAP];
    char symbol[CAM_GEN_SYMBOL_CAP];
    uint32_t meta_version = 0u;
    size_t param_count = 0u;
    size_t step_count = 0u;

    typedef enum {
        GEN_STATE_START = 0,
        GEN_STATE_PROFILE,
        GEN_STATE_PARAM,
        GEN_STATE_STEP
    } gen_state_t;
    gen_state_t state = GEN_STATE_START;
    bool meta_seen = false;
    bool params_started = false;
    bool params_closed = false;
    bool steps_started = false;

    size_t pos = 0u;
    size_t csv_len = strlen(csv);
    while (pos < csv_len) {
        size_t line_start = pos;
        while (pos < csv_len && csv[pos] != '\n' && csv[pos] != '\r')
            ++pos;
        size_t line_len = pos - line_start;
        if (pos < csv_len && csv[pos] == '\r')
            ++pos;
        if (pos < csv_len && csv[pos] == '\n')
            ++pos;

        size_t nfields = 0u;
        cam_status_t st = parse_csv_line(csv + line_start, line_len, fields, &nfields);
        if (st != CAM_OK)
            return st;
        if (nfields == 0u)
            continue; /* comment or blank */

        if (state == GEN_STATE_START && strcmp(fields[0], "record") == 0) {
            /* Optional column header; columns are documented above. */
            continue;
        }

        if (strcmp(fields[0], "profile") == 0) {
            if (meta_seen || state != GEN_STATE_START || nfields != 8u)
                return CAM_ERR_SCHEMA;
            if (!nonempty(fields[1]) || !nonempty(fields[3]) || !nonempty(fields[4]) ||
                !nonempty(fields[5]) || !nonempty(fields[6]) || !nonempty(fields[7]))
                return CAM_ERR_SCHEMA;
            if (!metadata_source_ok(fields[3], fields[4]) ||
                !metadata_source_ok(fields[5], fields[6]) || !nonempty(fields[7]))
                return CAM_ERR_SOURCE;
            uint64_t ver = 0u;
            if (!parse_u64_dec(fields[2], &ver) || ver > UINT32_MAX ||
                ver == (uint64_t)CAM_PROFILE_VERSION_UNSET)
                return CAM_ERR_SCHEMA;
            meta_version = (uint32_t)ver;
            memcpy(meta_id, fields[1], strlen(fields[1]) + 1u);
            memcpy(meta_sensor, fields[3], strlen(fields[3]) + 1u);
            memcpy(meta_sensor_source, fields[4], strlen(fields[4]) + 1u);
            memcpy(meta_driver, fields[5], strlen(fields[5]) + 1u);
            memcpy(meta_driver_source, fields[6], strlen(fields[6]) + 1u);
            memcpy(meta_profile_source, fields[7], strlen(fields[7]) + 1u);
            meta_seen = true;
            state = GEN_STATE_PROFILE;
            sanitize_symbol(meta_id, symbol, sizeof(symbol));
            out_append(&o, "/* Generated by cam_profile_gen.c from CSV. Do not edit. */\n");
            out_append(&o, "#include <stddef.h>\n#include \"cam_profile.h\"\n\n");
            continue;
        }

        if (strcmp(fields[0], "param") == 0) {
            if (!meta_seen || state == GEN_STATE_STEP || nfields != 4u)
                return CAM_ERR_SCHEMA;
            if (!nonempty(fields[1]) || !nonempty(fields[2]) || !nonempty(fields[3]))
                return CAM_ERR_SCHEMA;
            if (!metadata_source_ok(fields[2], fields[3]))
                return CAM_ERR_SOURCE;
            if (!params_started) {
                out_appendf(&o, "static const cam_param_t %s_params[] = {\n", symbol);
                params_started = true;
            }
            out_append(&o, "    { .name = ");
            out_append_c_string(&o, fields[1]);
            out_append(&o, ", .value = ");
            out_append_c_string(&o, fields[2]);
            out_append(&o, ", .source = ");
            out_append_c_string(&o, fields[3]);
            out_append(&o, " },\n");
            param_count++;
            state = GEN_STATE_PARAM;
            continue;
        }

        if (strcmp(fields[0], "step") == 0) {
            if (!meta_seen || nfields != 9u)
                return CAM_ERR_SCHEMA;
            cam_step_op_t op = CAM_STEP_COUNT;
            if (!parse_op(fields[1], &op))
                return CAM_ERR_UNKNOWN_OP;
            if (!nonempty(fields[2]) || !nonempty(fields[3]))
                return CAM_ERR_SCHEMA;
            if (!nonempty(fields[8]))
                return CAM_ERR_SOURCE;
            parsed_num_t delay;
            parsed_num_t timeout;
            parsed_num_t arg0;
            parsed_num_t arg1;
            st = parse_num_token(fields[4], UINT64_MAX, &delay);
            if (st != CAM_OK)
                return st;
            st = parse_num_token(fields[5], UINT64_MAX, &timeout);
            if (st != CAM_OK)
                return st;
            st = parse_num_token(fields[6], UINT32_MAX, &arg0);
            if (st != CAM_OK)
                return st;
            st = parse_num_token(fields[7], UINT32_MAX, &arg1);
            if (st != CAM_OK)
                return st;
            if ((delay.known || timeout.known || arg0.known || arg1.known) &&
                !source_is_sourced(fields[8]))
                return CAM_ERR_SOURCE;

            if (params_started && !params_closed) {
                out_append(&o, "};\n\n");
                params_closed = true;
            }
            if (!steps_started) {
                out_appendf(&o, "static const cam_step_t %s_steps[] = {\n", symbol);
                steps_started = true;
            }
            emit_step(&o, op, fields[2], fields[3], &delay, &timeout, &arg0, &arg1,
                      fields[8]);
            step_count++;
            state = GEN_STATE_STEP;
            continue;
        }

        return CAM_ERR_SCHEMA;
    }

    if (!meta_seen || step_count == 0u)
        return CAM_ERR_SCHEMA;

    if (params_started && !params_closed) {
        out_append(&o, "};\n\n");
        params_closed = true;
    }
    if (steps_started)
        out_append(&o, "};\n\n");

    out_appendf(&o, "const cam_profile_t %s = {\n", symbol);
    out_append(&o, "    .profile_id = ");
    out_append_c_string(&o, meta_id);
    out_appendf(&o, ",\n    .version = UINT32_C(%" PRIu32 "),\n", meta_version);
    out_append(&o, "    .sensor = ");
    out_append_c_string(&o, meta_sensor);
    out_append(&o, ",\n    .sensor_source = ");
    out_append_c_string(&o, meta_sensor_source);
    out_append(&o, ",\n    .driver_tag = ");
    out_append_c_string(&o, meta_driver);
    out_append(&o, ",\n    .driver_source = ");
    out_append_c_string(&o, meta_driver_source);
    out_append(&o, ",\n    .profile_source = ");
    out_append_c_string(&o, meta_profile_source);
    out_appendf(&o, ",\n    .steps = %s_steps,\n    .step_count = (size_t)%zu,\n",
                symbol, step_count);
    if (param_count > 0u) {
        out_appendf(&o, "    .params = %s_params,\n    .param_count = (size_t)%zu,\n",
                    symbol, param_count);
    } else {
        out_append(&o, "    .params = NULL,\n    .param_count = (size_t)0,\n");
    }
    out_append(&o, "};\n");

    if (o.overflow) {
        out[out_cap - 1u] = '\0';
        return CAM_ERR_FULL;
    }
    if (out_len != NULL)
        *out_len = o.len;
    return CAM_OK;
}
