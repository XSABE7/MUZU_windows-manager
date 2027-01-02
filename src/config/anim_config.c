// this for MUZU made in 2027-01-02 by peachyx86SABE7, Fix and verify by Antigravity and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "anim_config.h"
#include "str_util.h"

/* Declared here to keep anim_config.c free of <X11/Xlib.h> via config_rules.h. */
extern int config_resolve_muzu_dir(const char *xdg_config_home, const char *home,
                                   char *out, size_t len);

#define ANIM_RENDER_BUF_CAP 32768
#define ANIM_MAX_LINE_LEN   1024

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    int err;
} StrBuf;

static const AnimCurve BUILTIN_CURVES[] = {
    { "overshot",  0.05, 0.9,  0.1,  1.06 },
    { "easeOut",   0.05, 0.9,  0.1,  1.0  },
    { "easeIn",    0.3,  0.0,  0.8,  0.15 },
    { "slideOut",  0.32, 0.72, 0.0,  1.0  },
    { "fadeCurve", 0.2,  0.9,  0.2,  1.0  },
    { "snappy",    0.1,  1.0,  0.2,  1.0  },
    { "linear",    0.0,  0.0,  1.0,  1.0  }
};

static const char *const LEAF_NAMES[ANIM_LEAF_COUNT] = {
    "windows_in",
    "windows_out",
    "windows_move",
    "workspaces",
    "minimize",
    "shade",
    "fade"
};

static const char *const STYLES_WINDOWS_IN[]   = { "popin", "slide", "fade", "none", NULL };
static const char *const STYLES_WINDOWS_OUT[]  = { "popin", "slide", "fade", "none", NULL };
static const char *const STYLES_WINDOWS_MOVE[] = { "morph", "none", NULL };
static const char *const STYLES_WORKSPACES[]   = { "slide", "slidefade", "none", NULL };
static const char *const STYLES_MINIMIZE[]     = { "shrink", "slide", "fade", "none", NULL };
static const char *const STYLES_SHADE[]        = { "collapse", "fade", "none", NULL };
static const char *const STYLES_FADE[]         = { "fade", "none", NULL };

static const char *const *const LEAF_ALLOWED_STYLES[ANIM_LEAF_COUNT] = {
    STYLES_WINDOWS_IN,
    STYLES_WINDOWS_OUT,
    STYLES_WINDOWS_MOVE,
    STYLES_WORKSPACES,
    STYLES_MINIMIZE,
    STYLES_SHADE,
    STYLES_FADE
};

static void sb_init(StrBuf *sb, char *buf, size_t cap) {
    sb->buf = buf;
    sb->cap = cap;
    sb->len = 0;
    sb->err = (buf == NULL || cap == 0);
    if (!sb->err) {
        sb->buf[0] = '\0';
    }
}

static void sb_puts(StrBuf *sb, const char *s) {
    if (sb->err) return;
    size_t slen = strlen(s);
    if (slen >= sb->cap - sb->len) {
        sb->err = 1;
        return;
    }
    memcpy(sb->buf + sb->len, s, slen + 1);
    sb->len += slen;
}

static void sb_printf(StrBuf *sb, const char *fmt, ...) {
    if (sb->err) return;
    size_t rem = sb->cap - sb->len;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(sb->buf + sb->len, rem, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= rem) {
        sb->err = 1;
        return;
    }
    sb->len += (size_t)n;
}

static int has_control_chars(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if ((c < 0x20 && c != '\t') || c == 0x7f) {
            return 1;
        }
    }
    return 0;
}

static int is_valid_curve_name(const char *name) {
    if (!name || name[0] == '\0') return 0;
    size_t len = 0;
    for (const char *p = name; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;
        int ok = ((c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') ||
                  c == '_' || c == '-');
        if (!ok) return 0;
        if (++len >= ANIM_NAME_MAX) return 0;
    }
    return 1;
}

static int is_valid_curve_values(double x1, double y1, double x2, double y2) {
    return (x1 >= 0.0 && x1 <= 1.0 &&
            x2 >= 0.0 && x2 <= 1.0 &&
            y1 >= -2.0 && y1 <= 2.0 &&
            y2 >= -2.0 && y2 <= 2.0);
}

static int find_curve_index(const AnimConfig *cfg, const char *name) {
    if (!cfg || !name) return -1;
    int count = cfg->curve_count;
    if (count < 0) return -1;
    if (count > ANIM_MAX_CURVES) count = ANIM_MAX_CURVES;
    for (int i = 0; i < count; i++) {
        if (strcmp(cfg->curves[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int upsert_curve(AnimConfig *cfg, const char *name,
                        double x1, double y1, double x2, double y2) {
    if (!is_valid_curve_name(name) || !is_valid_curve_values(x1, y1, x2, y2)) {
        return 0;
    }
    int idx = find_curve_index(cfg, name);
    if (idx >= 0) {
        cfg->curves[idx].x1 = x1;
        cfg->curves[idx].y1 = y1;
        cfg->curves[idx].x2 = x2;
        cfg->curves[idx].y2 = y2;
        return 1;
    }
    if (cfg->curve_count >= ANIM_MAX_CURVES) {
        return 0;
    }
    AnimCurve *c = &cfg->curves[cfg->curve_count++];
    snprintf(c->name, sizeof(c->name), "%s", name);
    c->x1 = x1;
    c->y1 = y1;
    c->x2 = x2;
    c->y2 = y2;
    return 1;
}

static int parse_leaf(const char *name, AnimLeaf *out) {
    if (!name || !out) return 0;
    for (int i = 0; i < ANIM_LEAF_COUNT; i++) {
        if (strcmp(name, LEAF_NAMES[i]) == 0) {
            *out = (AnimLeaf)i;
            return 1;
        }
    }
    return 0;
}

static int is_valid_style(AnimLeaf leaf, const char *style) {
    if ((int)leaf < 0 || leaf >= ANIM_LEAF_COUNT || !style || style[0] == '\0') {
        return 0;
    }
    const char *const *allowed = LEAF_ALLOWED_STYLES[leaf];
    for (size_t i = 0; allowed[i] != NULL; i++) {
        if (strcmp(style, allowed[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static void set_rule(AnimConfig *cfg, AnimLeaf leaf, int enabled,
                     int duration_ms, const char *curve, const char *style) {
    AnimRule *r = &cfg->rules[leaf];
    r->leaf = leaf;
    r->enabled = enabled ? 1 : 0;
    r->duration_ms = duration_ms;
    snprintf(r->curve, sizeof(r->curve), "%s", curve);
    snprintf(r->style, sizeof(r->style), "%s", style);
}

void anim_config_init_preset(AnimConfig *cfg, AnimPreset preset) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));

    size_t n_builtin = sizeof(BUILTIN_CURVES) / sizeof(BUILTIN_CURVES[0]);
    for (size_t i = 0; i < n_builtin && cfg->curve_count < ANIM_MAX_CURVES; i++) {
        cfg->curves[cfg->curve_count++] = BUILTIN_CURVES[i];
    }

    if (preset < ANIM_PRESET_HYPRLAND || preset > ANIM_PRESET_OFF) {
        preset = ANIM_PRESET_HYPRLAND;
    }
    cfg->preset = preset;

    switch (preset) {
    case ANIM_PRESET_HYPRLAND:
        cfg->enabled = 1;
        set_rule(cfg, ANIM_LEAF_WINDOWS_IN,   1, 280, "overshot",  "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_OUT,  1, 180, "easeIn",    "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_MOVE, 1, 260, "easeOut",   "morph");
        set_rule(cfg, ANIM_LEAF_WORKSPACES,   1, 300, "easeOut",   "slide");
        set_rule(cfg, ANIM_LEAF_MINIMIZE,     1, 220, "easeIn",    "shrink");
        set_rule(cfg, ANIM_LEAF_SHADE,        1, 200, "easeOut",   "collapse");
        set_rule(cfg, ANIM_LEAF_FADE,         1, 180, "fadeCurve", "fade");
        break;
    case ANIM_PRESET_SUBTLE:
        cfg->enabled = 1;
        set_rule(cfg, ANIM_LEAF_WINDOWS_IN,   1, 180, "fadeCurve", "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_OUT,  1, 140, "fadeCurve", "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_MOVE, 1, 160, "fadeCurve", "morph");
        set_rule(cfg, ANIM_LEAF_WORKSPACES,   1, 180, "fadeCurve", "slidefade");
        set_rule(cfg, ANIM_LEAF_MINIMIZE,     1, 160, "fadeCurve", "fade");
        set_rule(cfg, ANIM_LEAF_SHADE,        1, 150, "fadeCurve", "collapse");
        set_rule(cfg, ANIM_LEAF_FADE,         1, 140, "fadeCurve", "fade");
        break;
    case ANIM_PRESET_SNAPPY:
        cfg->enabled = 1;
        set_rule(cfg, ANIM_LEAF_WINDOWS_IN,   1, 130, "snappy", "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_OUT,  1,  90, "snappy", "popin");
        set_rule(cfg, ANIM_LEAF_WINDOWS_MOVE, 1, 120, "snappy", "morph");
        set_rule(cfg, ANIM_LEAF_WORKSPACES,   1, 140, "snappy", "slide");
        set_rule(cfg, ANIM_LEAF_MINIMIZE,     1, 110, "snappy", "shrink");
        set_rule(cfg, ANIM_LEAF_SHADE,        1, 100, "snappy", "collapse");
        set_rule(cfg, ANIM_LEAF_FADE,         1,  90, "snappy", "fade");
        break;
    case ANIM_PRESET_OFF:
        cfg->enabled = 0;
        for (int i = 0; i < ANIM_LEAF_COUNT; i++) {
            set_rule(cfg, (AnimLeaf)i, 0, 0, "linear", "none");
        }
        break;
    }
}

int anim_config_parse_preset(const char *val, AnimPreset *out) {
    if (!val || !out) return 0;
    size_t len = strlen(val);
    if (len == 0 || has_control_chars(val, len)) return 0;

    if (strcasecmp(val, "hyprland") == 0) {
        *out = ANIM_PRESET_HYPRLAND;
        return 1;
    }
    if (strcasecmp(val, "subtle") == 0) {
        *out = ANIM_PRESET_SUBTLE;
        return 1;
    }
    if (strcasecmp(val, "snappy") == 0) {
        *out = ANIM_PRESET_SNAPPY;
        return 1;
    }
    if (strcasecmp(val, "off") == 0) {
        *out = ANIM_PRESET_OFF;
        return 1;
    }
    return 0;
}

static int parse_bool_strict(const char *val, int *out) {
    if (!val || !out || val[0] == '\0') return 0;
    if (strcmp(val, "0") == 0 || strcasecmp(val, "false") == 0 ||
        strcasecmp(val, "no") == 0 || strcasecmp(val, "off") == 0) {
        *out = 0;
        return 1;
    }
    if (strcmp(val, "1") == 0 || strcasecmp(val, "true") == 0 ||
        strcasecmp(val, "yes") == 0 || strcasecmp(val, "on") == 0) {
        *out = 1;
        return 1;
    }
    return 0;
}

/* Locale-independent strict decimal parser: [+-]?([0-9]+(\.[0-9]+)?|\.[0-9]+) */
static int parse_strict_double(const char *s, double *out) {
    if (!s || !out) return 0;
    size_t len = strlen(s);
    if (len == 0 || len > 32) return 0;

    const char *p = s;
    int neg = 0;
    if (*p == '+') {
        p++;
    } else if (*p == '-') {
        neg = 1;
        p++;
    }

    int digits = 0;
    double ipart = 0.0;
    while (*p >= '0' && *p <= '9') {
        digits++;
        if (ipart < 100.0) {
            ipart = ipart * 10.0 + (double)(*p - '0');
        }
        p++;
    }

    double fpart = 0.0;
    double scale = 0.1;
    if (*p == '.') {
        p++;
        int fdigits = 0;
        while (*p >= '0' && *p <= '9') {
            fdigits++;
            digits++;
            if (scale > 1e-12) {
                fpart += (double)(*p - '0') * scale;
                scale *= 0.1;
            }
            p++;
        }
        if (fdigits == 0) return 0;
    }

    if (*p != '\0' || digits == 0) return 0;

    double val = ipart + fpart;
    *out = neg ? -val : val;
    return 1;
}

static int parse_duration_ms(const char *s, int *out) {
    if (!s || !out || s[0] == '\0') return 0;
    size_t len = strlen(s);
    if (len > 9) return 0;
    long v = 0;
    for (size_t i = 0; i < len; i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
        v = v * 10 + (s[i] - '0');
    }
    if (v < 0 || v > 2000) return 0;
    *out = (int)v;
    return 1;
}

static int split_csv_exact(char *line, char *fields[5]) {
    int count = 0;
    char *cur = line;
    for (;;) {
        if (count >= 5) return 0;
        fields[count++] = cur;
        char *comma = strchr(cur, ',');
        if (!comma) break;
        *comma = '\0';
        cur = comma + 1;
    }
    if (count != 5) return 0;
    for (int i = 0; i < 5; i++) {
        fields[i] = str_trim_inplace(fields[i]);
    }
    return 1;
}

static int split_kv_line(char *line, size_t raw_len, char **out_key, char **out_val) {
    if (raw_len > ANIM_MAX_LINE_LEN) return 0;
    if (memchr(line, '\0', raw_len) != NULL) return 0;

    size_t len = raw_len;
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
    if (has_control_chars(line, len)) {
        fprintf(stderr, "muzuwm: anim_config: ignoring line with control characters\n");
        return 0;
    }

    char *entry = str_trim_inplace(line);
    if (entry[0] == '\0' || entry[0] == '#') return 0;

    char *eq = strchr(entry, '=');
    if (!eq) return 0;
    *eq = '\0';

    *out_key = str_trim_inplace(entry);
    *out_val = str_trim_inplace(eq + 1);
    return 1;
}

static void apply_bezier_line(AnimConfig *cfg, char *val) {
    char *f[5];
    if (!split_csv_exact(val, f)) {
        fprintf(stderr, "muzuwm: anim_config: invalid anim_bezier syntax\n");
        return;
    }
    double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
    if (!parse_strict_double(f[1], &x1) ||
        !parse_strict_double(f[2], &y1) ||
        !parse_strict_double(f[3], &x2) ||
        !parse_strict_double(f[4], &y2) ||
        !upsert_curve(cfg, f[0], x1, y1, x2, y2)) {
        fprintf(stderr, "muzuwm: anim_config: rejected invalid anim_bezier '%s'\n", f[0]);
    }
}

static int apply_rule_line(AnimConfig *cfg, char *val, int applied_rules) {
    if (applied_rules >= ANIM_MAX_RULES) {
        fprintf(stderr, "muzuwm: anim_config: ignoring anim_rule beyond limit (%d)\n",
                ANIM_MAX_RULES);
        return applied_rules;
    }
    char *f[5];
    if (!split_csv_exact(val, f)) {
        fprintf(stderr, "muzuwm: anim_config: invalid anim_rule syntax\n");
        return applied_rules;
    }
    AnimLeaf leaf;
    if (!parse_leaf(f[0], &leaf)) {
        fprintf(stderr, "muzuwm: anim_config: unknown animation leaf '%s'\n", f[0]);
        return applied_rules;
    }
    int enabled = 0;
    if (strcmp(f[1], "0") == 0) {
        enabled = 0;
    } else if (strcmp(f[1], "1") == 0) {
        enabled = 1;
    } else {
        fprintf(stderr, "muzuwm: anim_config: invalid enable flag for leaf '%s'\n", f[0]);
        return applied_rules;
    }
    int dur_ms = 0;
    if (!parse_duration_ms(f[2], &dur_ms)) {
        fprintf(stderr, "muzuwm: anim_config: invalid duration for leaf '%s'\n", f[0]);
        return applied_rules;
    }
    if (!is_valid_curve_name(f[3]) || find_curve_index(cfg, f[3]) < 0) {
        fprintf(stderr, "muzuwm: anim_config: unknown curve '%s' for leaf '%s'\n", f[3], f[0]);
        return applied_rules;
    }
    if (!is_valid_style(leaf, f[4])) {
        fprintf(stderr, "muzuwm: anim_config: invalid style '%s' for leaf '%s'\n", f[4], f[0]);
        return applied_rules;
    }
    set_rule(cfg, leaf, enabled, dur_ms, f[3], f[4]);
    return applied_rules + 1;
}

int anim_config_load_from_file(const char *settings_path, AnimConfig *out) {
    if (!settings_path || !out) return -1;
    anim_config_init_preset(out, ANIM_PRESET_HYPRLAND);

    FILE *f = fopen(settings_path, "rb");
    if (!f) return -1;

    char *line = NULL;
    size_t cap = 0;
    ssize_t nread;

    /* Pass 1: resolve animation_preset and enable_animations (last valid wins). */
    AnimPreset preset = ANIM_PRESET_HYPRLAND;
    int has_enabled = 0;
    int enabled_val = 1;
    while ((nread = getline(&line, &cap, f)) != -1) {
        char *key = NULL, *val = NULL;
        if (!split_kv_line(line, (size_t)nread, &key, &val)) continue;
        if (strcmp(key, "animation_preset") == 0) {
            AnimPreset p;
            if (anim_config_parse_preset(val, &p)) {
                preset = p;
            } else {
                fprintf(stderr, "muzuwm: anim_config: invalid animation_preset '%s'\n", val);
            }
        } else if (strcmp(key, "enable_animations") == 0) {
            int b = 0;
            if (parse_bool_strict(val, &b)) {
                has_enabled = 1;
                enabled_val = b;
            } else {
                fprintf(stderr, "muzuwm: anim_config: invalid enable_animations '%s'\n", val);
            }
        }
    }

    anim_config_init_preset(out, preset);
    if (has_enabled) {
        out->enabled = enabled_val;
    }

    /* Pass 2: apply anim_bezier definitions (allows overriding built-in curves). */
    if (fseek(f, 0, SEEK_SET) != 0) {
        free(line);
        fclose(f);
        return -1;
    }
    while ((nread = getline(&line, &cap, f)) != -1) {
        char *key = NULL, *val = NULL;
        if (!split_kv_line(line, (size_t)nread, &key, &val)) continue;
        if (strcmp(key, "anim_bezier") == 0) {
            apply_bezier_line(out, val);
        }
    }

    /* Pass 3: apply anim_rule overrides (capped at ANIM_MAX_RULES). */
    if (fseek(f, 0, SEEK_SET) != 0) {
        free(line);
        fclose(f);
        return -1;
    }
    int applied_rules = 0;
    while ((nread = getline(&line, &cap, f)) != -1) {
        char *key = NULL, *val = NULL;
        if (!split_kv_line(line, (size_t)nread, &key, &val)) continue;
        if (strcmp(key, "anim_rule") == 0) {
            applied_rules = apply_rule_line(out, val, applied_rules);
        }
    }

    int io_err = ferror(f);
    free(line);
    fclose(f);
    return io_err ? -1 : 0;
}

/* Locale-independent float formatter for values in [-2.0, 2.0]. */
static int format_bezier_coord(double v, char *buf, size_t cap) {
    if (!(v >= -2.0 && v <= 2.0) || cap < 8) return 0;
    int neg = (v < 0.0);
    double av = neg ? -v : v;
    long long scaled = (long long)(av * 10000.0 + 0.5);
    if (scaled == 0) neg = 0;
    long long ip = scaled / 10000;
    long long fp = scaled % 10000;
    int n = snprintf(buf, cap, "%s%lld.%04lld", neg ? "-" : "", ip, fp);
    if (n <= 0 || (size_t)n >= cap) return 0;
    size_t len = (size_t)n;
    char *dot = strchr(buf, '.');
    if (dot) {
        while (len > (size_t)(dot - buf) + 2 && buf[len - 1] == '0') {
            buf[--len] = '\0';
        }
    }
    return 1;
}

/* Locale-independent duration formatter for milliseconds in [0, 2000]. */
static int format_duration_sec(int ms, char *buf, size_t cap) {
    if (ms < 0 || ms > 2000 || cap < 8) return 0;
    int ip = ms / 1000;
    int fp = ms % 1000;
    int n = snprintf(buf, cap, "%d.%03d", ip, fp);
    if (n <= 0 || (size_t)n >= cap) return 0;
    size_t len = (size_t)n;
    char *dot = strchr(buf, '.');
    if (dot) {
        while (len > (size_t)(dot - buf) + 2 && buf[len - 1] == '0') {
            buf[--len] = '\0';
        }
    }
    return 1;
}

static int format_curve_expr(const AnimConfig *cfg, const char *name,
                             char *buf, size_t cap) {
    int idx = find_curve_index(cfg, name);
    if (idx < 0) return 0;
    const AnimCurve *c = &cfg->curves[idx];
    if (!is_valid_curve_name(c->name) ||
        !is_valid_curve_values(c->x1, c->y1, c->x2, c->y2)) {
        return 0;
    }
    if (strcmp(c->name, "linear") == 0 &&
        c->x1 == 0.0 && c->y1 == 0.0 && c->x2 == 1.0 && c->y2 == 1.0) {
        return snprintf(buf, cap, "linear") > 0;
    }
    char s1[16], s2[16], s3[16], s4[16];
    if (!format_bezier_coord(c->x1, s1, sizeof(s1)) ||
        !format_bezier_coord(c->y1, s2, sizeof(s2)) ||
        !format_bezier_coord(c->x2, s3, sizeof(s3)) ||
        !format_bezier_coord(c->y2, s4, sizeof(s4))) {
        return 0;
    }
    int n = snprintf(buf, cap, "cubic-bezier(%s, %s, %s, %s)", s1, s2, s3, s4);
    return (n > 0 && (size_t)n < cap);
}

static const char *resolve_companion_curve(const AnimConfig *cfg,
                                           const char *preferred,
                                           const char *fallback) {
    if (find_curve_index(cfg, preferred) >= 0) return preferred;
    return fallback;
}

static int scaled_dur_ms(int ms, int num, int den) {
    int v = (ms * num) / den;
    return (v < 1) ? 1 : v;
}

static int leaf_active(const AnimConfig *cfg, AnimLeaf leaf) {
    if (!cfg->enabled || cfg->preset == ANIM_PRESET_OFF) return 0;
    const AnimRule *r = &cfg->rules[leaf];
    return (r->enabled && r->duration_ms > 0 && strcmp(r->style, "none") != 0);
}

static void emit_anim_sep(StrBuf *sb, int *first) {
    if (!*first) {
        sb_puts(sb, ",\n");
    }
    *first = 0;
}

static int emit_windows_in(StrBuf *sb, const AnimConfig *cfg, int *first) {
    const AnimRule *r = &cfg->rules[ANIM_LEAF_WINDOWS_IN];
    char curve[128], fade_c[128], dur[16], fdur[16];
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, "fadeCurve", r->curve),
                           fade_c, sizeof(fade_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(scaled_dur_ms(r->duration_ms, 2, 3), fdur, sizeof(fdur))) {
        return -1;
    }

    emit_anim_sep(sb, first);
    if (strcmp(r->style, "popin") == 0) {
        const char *start_scale =
            (cfg->preset == ANIM_PRESET_SUBTLE) ? "0.94" :
            (cfg->preset == ANIM_PRESET_SNAPPY) ? "0.90" : "0.84";
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"open\", \"show\" ];\n"
            "                scale-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = 1.0;\n"
            "                };\n"
            "                scale-y = \"scale-x\";\n"
            "                offset-x = \"(1 - scale-x) / 2 * window-width\";\n"
            "                offset-y = \"(1 - scale-y) / 2 * window-height\";\n"
            "                shadow-scale-x = \"scale-x\";\n"
            "                shadow-scale-y = \"scale-y\";\n"
            "                shadow-offset-x = \"offset-x\";\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 0;\n"
            "                    end = \"window-raw-opacity\";\n"
            "                };\n"
            "            }",
            curve, dur, start_scale, fade_c, fdur);
    } else if (strcmp(r->style, "slide") == 0) {
        int slide_px =
            (cfg->preset == ANIM_PRESET_SUBTLE) ? 20 :
            (cfg->preset == ANIM_PRESET_SNAPPY) ? 28 : 42;
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"open\", \"show\" ];\n"
            "                offset-y = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %d;\n"
            "                    end = 0;\n"
            "                };\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 0;\n"
            "                    end = \"window-raw-opacity\";\n"
            "                };\n"
            "            }",
            curve, dur, slide_px, fade_c, fdur);
    } else if (strcmp(r->style, "fade") == 0) {
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"open\", \"show\" ];\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 0;\n"
            "                    end = \"window-raw-opacity\";\n"
            "                };\n"
            "            }",
            curve, dur);
    } else {
        return -1;
    }
    return 0;
}

static int emit_windows_out(StrBuf *sb, const AnimConfig *cfg, int *first) {
    const AnimRule *r = &cfg->rules[ANIM_LEAF_WINDOWS_OUT];
    char curve[128], fade_c[128], dur[16], fdur[16];
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, "linear", r->curve),
                           fade_c, sizeof(fade_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(scaled_dur_ms(r->duration_ms, 5, 6), fdur, sizeof(fdur))) {
        return -1;
    }

    emit_anim_sep(sb, first);
    if (strcmp(r->style, "popin") == 0) {
        const char *end_scale =
            (cfg->preset == ANIM_PRESET_SUBTLE) ? "0.95" :
            (cfg->preset == ANIM_PRESET_SNAPPY) ? "0.92" : "0.88";
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"close\", \"hide\" ];\n"
            "                scale-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 1.0;\n"
            "                    end = %s;\n"
            "                };\n"
            "                scale-y = \"scale-x\";\n"
            "                offset-x = \"(1 - scale-x) / 2 * window-width\";\n"
            "                offset-y = \"(1 - scale-y) / 2 * window-height\";\n"
            "                shadow-scale-x = \"scale-x\";\n"
            "                shadow-scale-y = \"scale-y\";\n"
            "                shadow-offset-x = \"offset-x\";\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = \"window-raw-opacity-before\";\n"
            "                    end = 0;\n"
            "                };\n"
            "            }",
            curve, dur, end_scale, fade_c, fdur);
    } else if (strcmp(r->style, "slide") == 0) {
        int slide_px =
            (cfg->preset == ANIM_PRESET_SUBTLE) ? 20 :
            (cfg->preset == ANIM_PRESET_SNAPPY) ? 28 : 42;
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"close\", \"hide\" ];\n"
            "                offset-y = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 0;\n"
            "                    end = %d;\n"
            "                };\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = \"window-raw-opacity-before\";\n"
            "                    end = 0;\n"
            "                };\n"
            "            }",
            curve, dur, slide_px, fade_c, fdur);
    } else if (strcmp(r->style, "fade") == 0) {
        sb_printf(sb,
            "            {\n"
            "                triggers = [ \"close\", \"hide\" ];\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = \"window-raw-opacity-before\";\n"
            "                    end = 0;\n"
            "                };\n"
            "            }",
            curve, dur);
    } else {
        return -1;
    }
    return 0;
}

static int emit_windows_move(StrBuf *sb, const AnimConfig *cfg, int *first) {
    const AnimRule *r = &cfg->rules[ANIM_LEAF_WINDOWS_MOVE];
    char curve[128], lin_c[128], dur[16], bdur[16];
    int blend_ms = scaled_dur_ms(r->duration_ms, 7, 10);
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, "linear", r->curve),
                           lin_c, sizeof(lin_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(blend_ms, bdur, sizeof(bdur))) {
        return -1;
    }

    if (strcmp(r->style, "morph") != 0) return -1;
    emit_anim_sep(sb, first);
    sb_printf(sb,
        "            {\n"
        "                triggers = [ \"geometry\" ];\n"
        "                scale-x = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = \"window-width-before / window-width\";\n"
        "                    end = 1;\n"
        "                };\n"
        "                scale-y = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = \"window-height-before / window-height\";\n"
        "                    end = 1;\n"
        "                };\n"
        "                offset-x = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = \"window-x-before - window-x\";\n"
        "                    end = 0;\n"
        "                };\n"
        "                offset-y = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = \"window-y-before - window-y\";\n"
        "                    end = 0;\n"
        "                };\n"
        "                shadow-scale-x = \"scale-x\";\n"
        "                shadow-scale-y = \"scale-y\";\n"
        "                shadow-offset-x = \"offset-x\";\n"
        "                shadow-offset-y = \"offset-y\";\n"
        "                saved-image-blend = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = 1;\n"
        "                    end = 0;\n"
        "                };\n"
        "            }",
        curve, dur, curve, dur, curve, dur, curve, dur, lin_c, bdur);
    return 0;
}

static int emit_fade(StrBuf *sb, const AnimConfig *cfg, int *first) {
    const AnimRule *r = &cfg->rules[ANIM_LEAF_FADE];
    char curve[128], dur[16];
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur))) {
        return -1;
    }

    if (strcmp(r->style, "fade") != 0) return -1;
    emit_anim_sep(sb, first);
    sb_printf(sb,
        "            {\n"
        "                triggers = [ \"increase-opacity\", \"decrease-opacity\" ];\n"
        "                opacity = {\n"
        "                    curve = \"%s\";\n"
        "                    duration = %s;\n"
        "                    start = \"window-raw-opacity-before\";\n"
        "                    end = \"window-raw-opacity\";\n"
        "                };\n"
        "            }",
        curve, dur);
    return 0;
}

static int emit_minimize_rule(StrBuf *sb, const AnimConfig *cfg, int is_restore) {
    const char *match = is_restore ? "_MUZU_ANIM_HINT = 'restore'" : "_MUZU_ANIM_HINT = 'minimize'";
    sb_printf(sb, "    {\n        match = \"%s\";\n", match);
    if (!leaf_active(cfg, ANIM_LEAF_MINIMIZE)) {
        sb_puts(sb, "        animations = ();\n    },\n");
        return 0;
    }

    const AnimRule *r = &cfg->rules[ANIM_LEAF_MINIMIZE];
    char curve[128], op_c[128], dur[16], op_dur[16];
    const char *op_name = is_restore ? "fadeCurve" : "linear";
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, op_name, r->curve),
                           op_c, sizeof(op_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(scaled_dur_ms(r->duration_ms, 4, 5), op_dur, sizeof(op_dur))) {
        return -1;
    }

    const char *triggers = is_restore ? "[ \"open\", \"show\" ]" : "[ \"close\", \"hide\" ]";
    const char *op_start = is_restore ? "0" : "\"window-raw-opacity-before\"";
    const char *op_end   = is_restore ? "\"window-raw-opacity\"" : "0";

    if (strcmp(r->style, "shrink") == 0) {
        const char *sc_small =
            (cfg->preset == ANIM_PRESET_SUBTLE) ? "0.88" :
            (cfg->preset == ANIM_PRESET_SNAPPY) ? "0.82" : "0.76";
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = %s;\n"
            "                scale-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "                scale-y = \"scale-x\";\n"
            "                offset-x = \"(1 - scale-x) / 2 * window-width\";\n"
            "                offset-y = \"(1 - scale-y) / 2 * window-height\";\n"
            "                shadow-scale-x = \"scale-x\";\n"
            "                shadow-scale-y = \"scale-y\";\n"
            "                shadow-offset-x = \"offset-x\";\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            triggers, curve, dur,
            is_restore ? sc_small : "1.0",
            is_restore ? "1.0" : sc_small,
            op_c, op_dur, op_start, op_end);
    } else if (strcmp(r->style, "slide") == 0) {
        int dy = (cfg->preset == ANIM_PRESET_SUBTLE) ? 120 :
                 (cfg->preset == ANIM_PRESET_SNAPPY) ? 180 : 260;
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = %s;\n"
            "                offset-y = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %d;\n"
            "                    end = %d;\n"
            "                };\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            triggers, curve, dur,
            is_restore ? dy : 0,
            is_restore ? 0 : dy,
            op_c, op_dur, op_start, op_end);
    } else if (strcmp(r->style, "fade") == 0) {
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = %s;\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            triggers, curve, dur, op_start, op_end);
    } else {
        return -1;
    }
    return 0;
}

static int emit_shade_rule(StrBuf *sb, const AnimConfig *cfg, int is_unshade) {
    const char *match = is_unshade ? "_MUZU_ANIM_HINT = 'unshade'" : "_MUZU_ANIM_HINT = 'shade'";
    sb_printf(sb, "    {\n        match = \"%s\";\n", match);
    if (!leaf_active(cfg, ANIM_LEAF_SHADE)) {
        sb_puts(sb, "        animations = ();\n    },\n");
        return 0;
    }

    const AnimRule *r = &cfg->rules[ANIM_LEAF_SHADE];
    char curve[128], lin_c[128], dur[16], bdur[16];
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, "linear", r->curve),
                           lin_c, sizeof(lin_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(scaled_dur_ms(r->duration_ms, 7, 10), bdur, sizeof(bdur))) {
        return -1;
    }

    if (strcmp(r->style, "collapse") == 0) {
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = [ \"geometry\" ];\n"
            "                scale-y = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = \"window-height-before / window-height\";\n"
            "                    end = 1;\n"
            "                };\n"
            "                shadow-scale-y = \"scale-y\";\n"
            "                saved-image-blend = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 1;\n"
            "                    end = 0;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            curve, dur, lin_c, bdur);
    } else if (strcmp(r->style, "fade") == 0) {
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = [ \"geometry\" ];\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = \"window-raw-opacity-before\";\n"
            "                    end = \"window-raw-opacity\";\n"
            "                };\n"
            "                saved-image-blend = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = 1;\n"
            "                    end = 0;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            curve, dur, lin_c, bdur);
    } else {
        return -1;
    }
    return 0;
}

static int emit_ws_rule(StrBuf *sb, const AnimConfig *cfg,
                        const char *hint, int is_in, int dir_sign) {
    sb_printf(sb, "    {\n        match = \"_MUZU_WS_SLIDE = '%s'\";\n", hint);
    if (!leaf_active(cfg, ANIM_LEAF_WORKSPACES)) {
        sb_puts(sb, "        animations = ();\n    },\n");
        return 0;
    }

    const AnimRule *r = &cfg->rules[ANIM_LEAF_WORKSPACES];
    char curve[128], op_c[128], dur[16], op_dur[16];
    const char *op_name = is_in ? "fadeCurve" : "linear";
    if (!format_curve_expr(cfg, r->curve, curve, sizeof(curve)) ||
        !format_curve_expr(cfg, resolve_companion_curve(cfg, op_name, r->curve),
                           op_c, sizeof(op_c)) ||
        !format_duration_sec(r->duration_ms, dur, sizeof(dur)) ||
        !format_duration_sec(scaled_dur_ms(r->duration_ms, 3, 4), op_dur, sizeof(op_dur))) {
        return -1;
    }

    const char *triggers = is_in ? "[ \"open\", \"show\" ]" : "[ \"close\", \"hide\" ]";
    const char *op_start = is_in ? "0" : "\"window-raw-opacity-before\"";
    const char *op_end   = is_in ? "\"window-raw-opacity\"" : "0";
    int dist = 0;

    if (strcmp(r->style, "slide") == 0) {
        dist = (cfg->preset == ANIM_PRESET_SUBTLE) ? 220 :
               (cfg->preset == ANIM_PRESET_SNAPPY) ? 360 : 520;
        int start_x = is_in ? (dir_sign * dist) : 0;
        int end_x   = is_in ? 0 : (dir_sign * dist);
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = %s;\n"
            "                offset-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %d;\n"
            "                    end = %d;\n"
            "                };\n"
            "                scale-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "                scale-y = \"scale-x\";\n"
            "                offset-y = \"(1 - scale-y) / 2 * window-height\";\n"
            "                shadow-scale-x = \"scale-x\";\n"
            "                shadow-scale-y = \"scale-y\";\n"
            "                shadow-offset-x = \"offset-x\";\n"
            "                shadow-offset-y = \"offset-y\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            triggers, curve, dur, start_x, end_x,
            curve, dur, is_in ? "0.94" : "1.0", is_in ? "1.0" : "0.94",
            op_c, op_dur, op_start, op_end);
    } else if (strcmp(r->style, "slidefade") == 0) {
        dist = (cfg->preset == ANIM_PRESET_SUBTLE) ? 140 :
               (cfg->preset == ANIM_PRESET_SNAPPY) ? 200 : 260;
        int start_x = is_in ? (dir_sign * dist) : 0;
        int end_x   = is_in ? 0 : (dir_sign * dist);
        sb_printf(sb,
            "        animations = (\n"
            "            {\n"
            "                triggers = %s;\n"
            "                offset-x = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %d;\n"
            "                    end = %d;\n"
            "                };\n"
            "                shadow-offset-x = \"offset-x\";\n"
            "                opacity = {\n"
            "                    curve = \"%s\";\n"
            "                    duration = %s;\n"
            "                    start = %s;\n"
            "                    end = %s;\n"
            "                };\n"
            "            }\n"
            "        );\n"
            "    },\n",
            triggers, curve, dur, start_x, end_x,
            op_c, op_dur, op_start, op_end);
    } else {
        return -1;
    }
    return 0;
}

int anim_config_render_picom(const AnimConfig *cfg, char *out, size_t out_cap) {
    if (!cfg || !out || out_cap == 0) return -1;
    if (cfg->curve_count < 0 || cfg->curve_count > ANIM_MAX_CURVES) return -1;

    StrBuf sb;
    sb_init(&sb, out, out_cap);

    sb_puts(&sb,
        "# Auto-generated by MUZUwm (anim_config). Do not edit directly;\n"
        "# edit ~/.config/muzuwm/settings.conf or create ~/.config/muzuwm/picom.conf to override.\n"
        "\n"
        "backend = \"glx\";\n"
        "vsync = false;\n"
        "use-damage = false;\n"
        "\n"
        "detect-client-opacity = true;\n"
        "detect-transient = true;\n"
        "detect-client-leader = true;\n"
        "detect-rounded-corners = false;\n"
        "use-ewmh-active-win = true;\n"
        "\n"
        "corner-radius = 12;\n"
        "\n"
        "shadow = true;\n"
        "shadow-radius = 22;\n"
        "shadow-offset-x = -20;\n"
        "shadow-offset-y = -18;\n"
        "shadow-opacity = 0.42;\n"
        "crop-shadow-to-monitor = true;\n"
        "\n"
        "blur: {\n"
        "    method = \"dual_kawase\";\n"
        "    strength = 3;\n"
        "    background = true;\n"
        "    background-frame = false;\n"
        "    background-fixed = true;\n"
        "};\n"
        "\n"
        "fading = false;\n"
        "\n"
        "rules = (\n"
        "    # 1. Unfocused normal windows use inactive-opacity so fade triggers on focus changes\n"
        "    {\n"
        "        match = \"window_type = 'normal' && !focused && !fullscreen && class_g != 'mpv' && class_g != 'vlc' && class_g != 'firefox' && class_g != 'fluid-bar' && class_g != 'fluid-desktop' && class_g != 'fluid-notify'\";\n"
        "        inactive-opacity = 0.94;\n"
        "    },\n"
        "\n"
        "    # 2. Normal/dialog app window animations\n"
        "    {\n"
        "        match = \"(window_type = 'normal' || window_type = 'dialog') && class_g != 'fluid-bar' && class_g != 'fluid-desktop' && class_g != 'fluid-notify'\";\n");

    int has_normal = leaf_active(cfg, ANIM_LEAF_WINDOWS_IN) ||
                     leaf_active(cfg, ANIM_LEAF_WINDOWS_OUT) ||
                     leaf_active(cfg, ANIM_LEAF_WINDOWS_MOVE) ||
                     leaf_active(cfg, ANIM_LEAF_FADE);
    if (!has_normal) {
        sb_puts(&sb, "        animations = ();\n    },\n\n");
    } else {
        sb_puts(&sb, "        animations = (\n");
        int first = 1;
        if (leaf_active(cfg, ANIM_LEAF_WINDOWS_IN) && emit_windows_in(&sb, cfg, &first) != 0) return -1;
        if (leaf_active(cfg, ANIM_LEAF_WINDOWS_OUT) && emit_windows_out(&sb, cfg, &first) != 0) return -1;
        if (leaf_active(cfg, ANIM_LEAF_WINDOWS_MOVE) && emit_windows_move(&sb, cfg, &first) != 0) return -1;
        if (leaf_active(cfg, ANIM_LEAF_FADE) && emit_fade(&sb, cfg, &first) != 0) return -1;
        sb_puts(&sb, "\n        );\n    },\n\n");
    }

    /* 3. _MUZU_ANIM_HINT rules (minimize, restore, shade, unshade) */
    sb_puts(&sb, "    # 3. WM hint animations (_MUZU_ANIM_HINT)\n");
    if (emit_minimize_rule(&sb, cfg, 0) != 0) return -1;
    if (emit_minimize_rule(&sb, cfg, 1) != 0) return -1;
    if (emit_shade_rule(&sb, cfg, 0) != 0) return -1;
    if (emit_shade_rule(&sb, cfg, 1) != 0) return -1;
    sb_puts(&sb, "\n");

    /* 4. _MUZU_WS_SLIDE rules (ordered after _MUZU_ANIM_HINT so workspace switches win) */
    sb_puts(&sb, "    # 4. Horizontal workspace slides (_MUZU_WS_SLIDE)\n");
    if (emit_ws_rule(&sb, cfg, "slide_out_left",  0, -1) != 0) return -1;
    if (emit_ws_rule(&sb, cfg, "slide_out_right", 0,  1) != 0) return -1;
    if (emit_ws_rule(&sb, cfg, "slide_in_right",  1,  1) != 0) return -1;
    if (emit_ws_rule(&sb, cfg, "slide_in_left",   1, -1) != 0) return -1;
    sb_puts(&sb, "\n");

    /* 5. Crisp exclusions */
    sb_puts(&sb,
        "    # 5. Crisp exclusions for desktop, dock, menus, tooltips, notifications, and dnd\n"
        "    {\n"
        "        match = \"class_g = 'fluid-notify' || window_type = 'notification'\";\n"
        "        animations = ();\n"
        "    },\n"
        "    {\n"
        "        match = \"window_type = 'popup_menu' || window_type = 'dropdown_menu' || window_type = 'menu' || window_type = 'tooltip' || window_type = 'combo'\";\n"
        "        animations = ();\n"
        "        corner-radius = 8;\n"
        "        blur-background = false;\n"
        "    },\n"
        "    {\n"
        "        match = \"window_type = 'dnd' || (override_redirect && window_type = 'unknown')\";\n"
        "        animations = ();\n"
        "        corner-radius = 0;\n"
        "        blur-background = false;\n"
        "        shadow = false;\n"
        "    },\n"
        "    {\n"
        "        match = \"window_type = 'desktop' || class_g = 'fluid-desktop'\";\n"
        "        animations = ();\n"
        "        corner-radius = 0;\n"
        "        blur-background = false;\n"
        "        shadow = false;\n"
        "    },\n"
        "    {\n"
        "        match = \"window_type = 'dock' || class_g = 'fluid-bar'\";\n"
        "        animations = ();\n"
        "        corner-radius = 0;\n"
        "        shadow = false;\n"
        "    },\n"
        "    {\n"
        "        match = \"_GTK_FRAME_EXTENTS@\";\n"
        "        shadow = false;\n"
        "        blur-background = false;\n"
        "    },\n"
        "\n"
        "    # 6. Fullscreen clears animations and chrome last so it always wins\n"
        "    {\n"
        "        match = \"fullscreen\";\n"
        "        corner-radius = 0;\n"
        "        shadow = false;\n"
        "        blur-background = false;\n"
        "        animations = ();\n"
        "    }\n"
        ");\n");

    return sb.err ? -1 : 0;
}

static int ensure_dir_recursive(const char *dir) {
    struct stat st;
    if (stat(dir, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 0 : -1;
    }

    char buf[1024];
    int n = snprintf(buf, sizeof(buf), "%s", dir);
    if (n <= 0 || (size_t)n >= sizeof(buf)) return -1;

    size_t len = (size_t)n;
    while (len > 1 && buf[len - 1] == '/') {
        buf[--len] = '\0';
    }

    for (size_t i = 1; i < len; i++) {
        if (buf[i] == '/') {
            buf[i] = '\0';
            if (mkdir(buf, 0700) != 0 && errno != EEXIST) {
                return -1;
            }
            buf[i] = '/';
        }
    }

    if (mkdir(buf, 0700) != 0) {
        if (errno != EEXIST) return -1;
        if (stat(buf, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    }
    return 0;
}

static int file_matches_content(const char *path, const char *content, size_t len) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;

    struct stat st;
    if (fstat(fileno(f), &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_size < 0 || (size_t)st.st_size != len) {
        fclose(f);
        return 0;
    }

    char chunk[4096];
    size_t off = 0;
    while (off < len) {
        size_t want = len - off;
        if (want > sizeof(chunk)) want = sizeof(chunk);
        size_t got = fread(chunk, 1, want, f);
        if (got != want || memcmp(chunk, content + off, want) != 0) {
            fclose(f);
            return 0;
        }
        off += got;
    }
    fclose(f);
    return 1;
}

static int write_file_atomic_0600(const char *dir, const char *target_path,
                                  const char *content, size_t len) {
    char tmp_path[1024];
    int n = snprintf(tmp_path, sizeof(tmp_path), "%s/.picom.generated.conf.tmp.XXXXXX", dir);
    if (n <= 0 || (size_t)n >= sizeof(tmp_path)) return -1;

    int fd = mkstemp(tmp_path);
    if (fd < 0) return -1;

    if (fchmod(fd, 0600) != 0) {
        close(fd);
        unlink(tmp_path);
        return -1;
    }

    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, content + off, len - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            close(fd);
            unlink(tmp_path);
            return -1;
        }
        off += (size_t)w;
    }

    if (close(fd) != 0) {
        unlink(tmp_path);
        return -1;
    }

    if (rename(tmp_path, target_path) != 0) {
        unlink(tmp_path);
        return -1;
    }
    return 0;
}

int anim_config_sync_picom_dir(const char *config_dir) {
    if (!config_dir || config_dir[0] == '\0') return -1;

    char user_picom[1024];
    char settings_path[1024];
    char gen_path[1024];
    int n;

    n = snprintf(user_picom, sizeof(user_picom), "%s/picom.conf", config_dir);
    if (n <= 0 || (size_t)n >= sizeof(user_picom)) return -1;
    if (access(user_picom, F_OK) == 0) {
        return 0;
    }

    n = snprintf(settings_path, sizeof(settings_path), "%s/settings.conf", config_dir);
    if (n <= 0 || (size_t)n >= sizeof(settings_path)) return -1;
    n = snprintf(gen_path, sizeof(gen_path), "%s/picom.generated.conf", config_dir);
    if (n <= 0 || (size_t)n >= sizeof(gen_path)) return -1;

    AnimConfig cfg;
    if (access(settings_path, F_OK) == 0) {
        if (anim_config_load_from_file(settings_path, &cfg) != 0) {
            return -1;
        }
    } else if (errno == ENOENT) {
        anim_config_init_preset(&cfg, ANIM_PRESET_HYPRLAND);
    } else {
        return -1;
    }

    char rendered[ANIM_RENDER_BUF_CAP];
    if (anim_config_render_picom(&cfg, rendered, sizeof(rendered)) != 0) {
        return -1;
    }
    size_t rlen = strlen(rendered);

    if (file_matches_content(gen_path, rendered, rlen)) {
        return 0;
    }

    if (ensure_dir_recursive(config_dir) != 0) {
        return -1;
    }
    if (write_file_atomic_0600(config_dir, gen_path, rendered, rlen) != 0) {
        return -1;
    }
    return 1;
}

int anim_config_sync_picom(void) {
    char dir[512];
    if (!config_resolve_muzu_dir(getenv("XDG_CONFIG_HOME"), getenv("HOME"),
                                 dir, sizeof(dir))) {
        return -1;
    }
    return anim_config_sync_picom_dir(dir);
}
