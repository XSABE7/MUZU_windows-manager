// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include "beb4u.h"
#include "text_render.h"
#include "theme.h"

#define BEB4U_SYS_CONF_PATH "/etc/muzuwm/b4u.conf"

static int ascii_tolower(int ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return ch + ('a' - 'A');
    }
    return ch;
}

static int ascii_strcasecmp(const char *a, const char *b) {
    if (!a || !b) {
        return (a == b) ? 0 : (a ? 1 : -1);
    }
    while (*a && *b) {
        int ca = ascii_tolower((unsigned char)*a);
        int cb = ascii_tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return ascii_tolower((unsigned char)*a) - ascii_tolower((unsigned char)*b);
}

static char *trim_inplace(char *s) {
    if (!s) return NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static void discard_rest_of_line(FILE *f, const char *buf) {
    if (!f || !buf || strchr(buf, '\n') != NULL || feof(f) || ferror(f)) return;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {}
}

/* Strip trailing `# ...` inline comment while preserving a leading `#RRGGBB` value. */
static char *strip_inline_comment_and_quotes(char *val) {
    if (!val || val[0] == '\0') return val;

    if (val[0] == '"' || val[0] == '\'') {
        char quote = val[0];
        char *end = strchr(val + 1, quote);
        if (end) {
            *end = '\0';
            return trim_inplace(val + 1);
        }
    }

    for (size_t i = 0; val[i] != '\0'; i++) {
        if (val[i] == '#' && i > 0) {
            val[i] = '\0';
            break;
        }
    }
    return trim_inplace(val);
}

static int is_valid_hex_color(const char *s) {
    if (!s || s[0] != '#' || strlen(s) != 7) return 0;
    for (int i = 1; i < 7; i++) {
        if (!isxdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

static unsigned long parse_hex_rgb24(const char *s, unsigned long fallback) {
    if (!is_valid_hex_color(s)) return fallback;
    char *endptr = NULL;
    unsigned long rgb = strtoul(s + 1, &endptr, 16);
    if (!endptr || *endptr != '\0') return fallback;
    return rgb & 0xffffffUL;
}

static int parse_bool_int(const char *val, int *out) {
    if (!val || val[0] == '\0') return 0;
    if (ascii_strcasecmp(val, "1") == 0 ||
        ascii_strcasecmp(val, "true") == 0 ||
        ascii_strcasecmp(val, "yes") == 0 ||
        ascii_strcasecmp(val, "on") == 0) {
        *out = 1;
        return 1;
    }
    if (ascii_strcasecmp(val, "0") == 0 ||
        ascii_strcasecmp(val, "false") == 0 ||
        ascii_strcasecmp(val, "no") == 0 ||
        ascii_strcasecmp(val, "off") == 0) {
        *out = 0;
        return 1;
    }
    char *endptr = NULL;
    long v = strtol(val, &endptr, 10);
    if (endptr != val && *endptr == '\0') {
        *out = (v != 0) ? 1 : 0;
        return 1;
    }
    return 0;
}

static const char *resolve_home_dir(void) {
    const char *home = getenv("HOME");
    if (home && home[0] == '/') return home;
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_dir && pw->pw_dir[0] == '/') return pw->pw_dir;
    return NULL;
}

void beb4u_init_defaults(Beb4uConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->enabled_border = 0;
    cfg->width = 1;
    cfg->resize_border = 0;
    snprintf(cfg->focus_color, sizeof(cfg->focus_color), "#4a4a4a");
    snprintf(cfg->unfocus_color, sizeof(cfg->unfocus_color), "#b8b8b8");
    cfg->windowdeco = BEB4U_DECO_NONE;
    cfg->focus_pixel = 0x4a4a4aUL;
    cfg->unfocus_pixel = 0xb8b8b8UL;
}

int beb4u_load_file(Beb4uConfig *cfg, const char *path) {
    if (!cfg) return 0;
    beb4u_init_defaults(cfg);
    if (!path || path[0] == '\0') return 0;

    FILE *f = fopen(path, "r");
    if (!f) return 0;

    char line[512];
    while (fgets(line, sizeof(line), f) != NULL) {
        discard_rest_of_line(f, line);
        char *p = trim_inplace(line);
        if (!p || p[0] == '\0' || p[0] == '#' || p[0] == ';') {
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq) continue;

        *eq = '\0';
        char *key = trim_inplace(p);
        char *val = trim_inplace(eq + 1);
        val = strip_inline_comment_and_quotes(val);
        if (!key || key[0] == '\0' || !val || val[0] == '\0') {
            continue;
        }

        if (ascii_strcasecmp(key, "enabled_border") == 0) {
            int b = 0;
            if (parse_bool_int(val, &b)) {
                cfg->enabled_border = b;
            }
        } else if (ascii_strcasecmp(key, "width") == 0) {
            char *endptr = NULL;
            long w = strtol(val, &endptr, 10);
            if (endptr != val && *endptr == '\0') {
                if (w < 0) w = 0;
                if (w > 16) w = 16;
                cfg->width = (int)w;
            }
        } else if (ascii_strcasecmp(key, "resize_border") == 0) {
            char *endptr = NULL;
            long rb = strtol(val, &endptr, 10);
            if (endptr != val && *endptr == '\0') {
                if (rb < 0) rb = 0;
                if (rb > 16) rb = 16;
                cfg->resize_border = (int)rb;
            }
        } else if (ascii_strcasecmp(key, "focus_color") == 0) {
            if (is_valid_hex_color(val)) {
                snprintf(cfg->focus_color, sizeof(cfg->focus_color), "%s", val);
            }
        } else if (ascii_strcasecmp(key, "unfocus_color") == 0) {
            if (is_valid_hex_color(val)) {
                snprintf(cfg->unfocus_color, sizeof(cfg->unfocus_color), "%s", val);
            }
        } else if (ascii_strcasecmp(key, "windowdeco") == 0) {
            if (ascii_strcasecmp(val, "none") == 0) {
                cfg->windowdeco = BEB4U_DECO_NONE;
            } else if (ascii_strcasecmp(val, "windows") == 0) {
                cfg->windowdeco = BEB4U_DECO_WINDOWS;
            } else if (ascii_strcasecmp(val, "mac") == 0) {
                cfg->windowdeco = BEB4U_DECO_MAC;
            } else {
                char *endptr = NULL;
                long d = strtol(val, &endptr, 10);
                if (endptr != val && *endptr == '\0' && d >= 0 && d <= 2) {
                    cfg->windowdeco = (Beb4uDecoStyle)d;
                }
            }
        }
    }

    fclose(f);
    return 1;
}

void beb4u_alloc_pixels(Display *dpy, Beb4uConfig *cfg) {
    if (!cfg) return;
    unsigned long focus_fb = parse_hex_rgb24(cfg->focus_color, 0x4a4a4aUL);
    unsigned long unfocus_fb = parse_hex_rgb24(cfg->unfocus_color, 0xb8b8b8UL);

    if (!dpy) {
        cfg->focus_pixel = focus_fb;
        cfg->unfocus_pixel = unfocus_fb;
        return;
    }

    int scr = DefaultScreen(dpy);
    Colormap cmap = DefaultColormap(dpy, scr);
    XColor xc;

    if (XParseColor(dpy, cmap, cfg->focus_color, &xc) && XAllocColor(dpy, cmap, &xc)) {
        cfg->focus_pixel = xc.pixel;
    } else {
        cfg->focus_pixel = BlackPixel(dpy, scr);
    }

    if (XParseColor(dpy, cmap, cfg->unfocus_color, &xc) && XAllocColor(dpy, cmap, &xc)) {
        cfg->unfocus_pixel = xc.pixel;
    } else {
        cfg->unfocus_pixel = WhitePixel(dpy, scr);
    }
}

void beb4u_load(Display *dpy, Beb4uConfig *cfg) {
    if (!cfg) return;
    beb4u_init_defaults(cfg);

    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = resolve_home_dir();
    char user_path[1024];
    int loaded = 0;

    if (xdg && xdg[0] == '/') {
        int n = snprintf(user_path, sizeof(user_path), "%s/muzuwm/b4u.conf", xdg);
        if (n > 0 && (size_t)n < sizeof(user_path)) {
            loaded = beb4u_load_file(cfg, user_path);
        }
    } else if (home) {
        int n = snprintf(user_path, sizeof(user_path), "%s/.config/muzuwm/b4u.conf", home);
        if (n > 0 && (size_t)n < sizeof(user_path)) {
            loaded = beb4u_load_file(cfg, user_path);
        }
    }
    if (!loaded) {
        beb4u_load_file(cfg, BEB4U_SYS_CONF_PATH);
    }
    beb4u_alloc_pixels(dpy, cfg);
}

int beb4u_effective_border_width(const Beb4uConfig *cfg, const Client *c) {
    if (!cfg || !cfg->enabled_border) return 0;
    if (c && (c->is_fullscreen || c->is_borderless)) return 0;
    int w = cfg->width;
    if (w < 0) w = 0;
    if (w > 16) w = 16;
    return w;
}

int beb4u_effective_titlebar_height(const Beb4uConfig *cfg, const Client *c) {
    if (!cfg || cfg->windowdeco == BEB4U_DECO_NONE) return 0;
    if (c && (c->is_fullscreen || c->is_borderless || c->is_csd || c->is_splash)) {
        return 0;
    }
    return BEB4U_TITLEBAR_HEIGHT;
}

int beb4u_effective_resize_border(const Beb4uConfig *cfg, const Client *c) {
    if (!cfg || cfg->resize_border <= 0) return 0;
    if (c && (c->is_fullscreen || c->is_borderless || c->is_csd || c->is_splash)) {
        return 0;
    }
    int rb = cfg->resize_border;
    if (rb > 16) rb = 16;
    return rb;
}

void beb4u_frame_extents(const Beb4uConfig *cfg, const Client *c,
                         int *out_left, int *out_right, int *out_top, int *out_bottom) {
    int th = beb4u_effective_titlebar_height(cfg, c);
    int rb = beb4u_effective_resize_border(cfg, c);
    if (out_left) *out_left = rb;
    if (out_right) *out_right = rb;
    if (out_bottom) *out_bottom = rb;
    if (out_top) *out_top = (th > 0) ? th : rb;
}

int beb4u_hit_test_resize(const Beb4uConfig *cfg, const Client *c,
                          int frame_w, int frame_h, int x, int y) {
    if (frame_w <= 0 || frame_h <= 0 || x < 0 || y < 0 || x >= frame_w || y >= frame_h) {
        return -1;
    }
    int rb = beb4u_effective_resize_border(cfg, c);
    if (rb <= 0) return -1;

    int th = beb4u_effective_titlebar_height(cfg, c);
    int top_hit = (th > 0) ? ((rb > 4) ? 4 : rb) : rb;
    int left = rb;
    int right = rb;
    int bottom = rb;

    int in_l = (x < left);
    int in_r = (x >= frame_w - right);
    int in_t = (y < top_hit);
    int in_b = (y >= frame_h - bottom);
    if (!in_l && !in_r && !in_t && !in_b) {
        return -1;
    }

    int corner = (rb * 3 > 20) ? (rb * 3) : 20;
    int max_cw = frame_w / 3;
    int max_ch = frame_h / 3;
    if (max_cw < corner) corner = max_cw;
    if (max_ch < corner) corner = max_ch;
    if (corner < rb) corner = rb;

    int near_l = (x < corner);
    int near_r = (x >= frame_w - corner);
    int near_t = (y < corner);
    int near_b = (y >= frame_h - corner);

    if ((in_l && near_t) || (in_t && near_l)) return WM_MOVERESIZE_SIZE_TOPLEFT;
    if ((in_r && near_t) || (in_t && near_r)) return WM_MOVERESIZE_SIZE_TOPRIGHT;
    if ((in_l && near_b) || (in_b && near_l)) return WM_MOVERESIZE_SIZE_BOTTOMLEFT;
    if ((in_r && near_b) || (in_b && near_r)) return WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
    if (in_l) return WM_MOVERESIZE_SIZE_LEFT;
    if (in_r) return WM_MOVERESIZE_SIZE_RIGHT;
    if (in_t) return WM_MOVERESIZE_SIZE_TOP;
    if (in_b) return WM_MOVERESIZE_SIZE_BOTTOM;
    return -1;
}

void beb4u_apply_border(Display *dpy, const Beb4uConfig *cfg, const Client *c) {
    if (!dpy || !cfg || !c || c->win == None) return;
    Window outer = client_outer_win(c);
    if (c->frame != None) {
        XSetWindowBorderWidth(dpy, c->win, 0);
        XSetWindowBackground(dpy, c->frame, c->is_focused ? cfg->focus_pixel : cfg->unfocus_pixel);
        XClearWindow(dpy, c->frame);
    }
    int bw = beb4u_effective_border_width(cfg, c);
    XSetWindowBorderWidth(dpy, outer, (unsigned int)bw);
    if (bw > 0) {
        XSetWindowBorder(dpy, outer, c->is_focused ? cfg->focus_pixel : cfg->unfocus_pixel);
    }
}

int beb4u_compute_buttons(const Beb4uConfig *cfg, int frame_w, Beb4uButtonRect out[3]) {
    if (!out) return 0;
    memset(out, 0, sizeof(Beb4uButtonRect) * 3);
    if (!cfg || cfg->windowdeco == BEB4U_DECO_NONE || frame_w < 12) {
        return 0;
    }

    int btn_w = 20;
    int btn_h = 20;
    int gap = 4;
    int margin = 6;
    if (frame_w < 80) {
        margin = 2;
        gap = 2;
        btn_w = (frame_w - 2 * margin - 2 * gap) / 3;
        if (btn_w < 2) btn_w = 2;
        btn_h = (btn_w < 20) ? btn_w : 20;
    }
    int y = (BEB4U_TITLEBAR_HEIGHT - btn_h) / 2;

    Beb4uButton order[3];
    int start_x = 0;

    if (cfg->windowdeco == BEB4U_DECO_WINDOWS) {
        order[0] = BEB4U_BTN_MINIMIZE;
        order[1] = BEB4U_BTN_MAXIMIZE;
        order[2] = BEB4U_BTN_CLOSE;
        start_x = frame_w - margin - (3 * btn_w + 2 * gap);
        if (start_x < 0) start_x = 0;
    } else if (cfg->windowdeco == BEB4U_DECO_MAC) {
        order[0] = BEB4U_BTN_CLOSE;
        order[1] = BEB4U_BTN_MINIMIZE;
        order[2] = BEB4U_BTN_MAXIMIZE;
        start_x = margin;
    } else {
        return 0;
    }

    for (int i = 0; i < 3; i++) {
        out[i].x = start_x + i * (btn_w + gap);
        out[i].y = y;
        out[i].w = btn_w;
        out[i].h = btn_h;
        out[i].button = order[i];
    }
    return 3;
}

Beb4uButton beb4u_hit_test_button(const Beb4uConfig *cfg, int frame_w, int x, int y) {
    if (!cfg || cfg->windowdeco == BEB4U_DECO_NONE || frame_w <= 0) {
        return BEB4U_BTN_NONE;
    }
    if (y < 0 || y >= BEB4U_TITLEBAR_HEIGHT) {
        return BEB4U_BTN_NONE;
    }

    Beb4uButtonRect rects[3];
    int count = beb4u_compute_buttons(cfg, frame_w, rects);
    for (int i = 0; i < count; i++) {
        if (x >= rects[i].x && x < rects[i].x + rects[i].w &&
            y >= rects[i].y && y < rects[i].y + rects[i].h) {
            return rects[i].button;
        }
    }
    return BEB4U_BTN_NONE;
}

static void draw_button_glyph(cairo_t *cr, Beb4uDecoStyle style, const Beb4uButtonRect *r,
                              const GtkTheme *theme, int is_focused) {
    double cx = r->x + r->w * 0.5;
    double cy = r->y + r->h * 0.5;
    double alpha = is_focused ? 0.85 : 0.45;
    ColorRGBA fg = theme->fg_color;

    if (style == BEB4U_DECO_MAC) {
        double dot_alpha = is_focused ? (r->button == BEB4U_BTN_CLOSE ? 0.85 : 0.55) : 0.35;
        cairo_set_source_rgba(cr, fg.r, fg.g, fg.b, dot_alpha);
        cairo_arc(cr, cx, cy, 4.5, 0.0, 2.0 * 3.14159265358979323846);
        cairo_fill(cr);
        return;
    }

    cairo_set_source_rgba(cr, fg.r, fg.g, fg.b, alpha);
    cairo_set_line_width(cr, 1.25);

    if (r->button == BEB4U_BTN_MINIMIZE) {
        cairo_move_to(cr, cx - 4.0, cy + 2.5);
        cairo_line_to(cr, cx + 4.0, cy + 2.5);
        cairo_stroke(cr);
    } else if (r->button == BEB4U_BTN_MAXIMIZE) {
        cairo_rectangle(cr, cx - 4.0, cy - 4.0, 8.0, 8.0);
        cairo_stroke(cr);
    } else if (r->button == BEB4U_BTN_CLOSE) {
        cairo_move_to(cr, cx - 4.0, cy - 4.0);
        cairo_line_to(cr, cx + 4.0, cy + 4.0);
        cairo_move_to(cr, cx + 4.0, cy - 4.0);
        cairo_line_to(cr, cx - 4.0, cy + 4.0);
        cairo_stroke(cr);
    }
}

void beb4u_render_titlebar(Display *dpy, const Beb4uConfig *cfg, const GtkTheme *theme,
                           const Client *c, Window frame, int frame_w) {
    if (!dpy || !cfg || !c || frame == None || frame_w <= 0) return;
    if (frame_w > 16384) frame_w = 16384;

    int th = beb4u_effective_titlebar_height(cfg, c);
    if (th <= 0) return;
    if (th > 256) th = 256;

    GtkTheme fallback;
    if (!theme) {
        theme_load(&fallback, "light", "cairo");
        theme = &fallback;
    }

    int screen = DefaultScreen(dpy);
    cairo_surface_t *surface = cairo_xlib_surface_create(dpy, frame,
                                                         DefaultVisual(dpy, screen),
                                                         frame_w, th);
    if (!surface || cairo_surface_status(surface) != CAIRO_STATUS_SUCCESS) {
        if (surface) cairo_surface_destroy(surface);
        return;
    }

    cairo_t *cr = cairo_create(surface);
    if (!cr) {
        cairo_surface_destroy(surface);
        return;
    }

    ColorRGBA bg = c->is_focused ? theme->panel_bg : theme->bg_surface;
    cairo_set_source_rgba(cr, bg.r, bg.g, bg.b, 1.0);
    cairo_rectangle(cr, 0.0, 0.0, (double)frame_w, (double)th);
    cairo_fill(cr);

    cairo_set_source_rgba(cr, theme->separator_color.r, theme->separator_color.g,
                          theme->separator_color.b, theme->separator_color.a);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0.0, (double)th - 0.5);
    cairo_line_to(cr, (double)frame_w, (double)th - 0.5);
    cairo_stroke(cr);

    Beb4uButtonRect btns[3];
    int btn_count = beb4u_compute_buttons(cfg, frame_w, btns);

    int left_pad = (cfg->windowdeco == BEB4U_DECO_MAC && btn_count > 0)
        ? (btns[btn_count - 1].x + btns[btn_count - 1].w + 10) : 10;
    int right_pad = (cfg->windowdeco == BEB4U_DECO_WINDOWS && btn_count > 0)
        ? (frame_w - btns[0].x + 10) : 10;
    int avail_w = frame_w - left_pad - right_pad;

    if (c->icon_surface &&
        cairo_surface_status(c->icon_surface) == CAIRO_STATUS_SUCCESS &&
        cairo_surface_get_type(c->icon_surface) == CAIRO_SURFACE_TYPE_IMAGE &&
        avail_w > 32) {
        int iw = cairo_image_surface_get_width(c->icon_surface);
        int ih = cairo_image_surface_get_height(c->icon_surface);
        if (iw > 0 && ih > 0) {
            const double target = 16.0;
            double max_dim = (iw > ih) ? (double)iw : (double)ih;
            double scale = target / max_dim;
            double dw = (double)iw * scale;
            double dh = (double)ih * scale;
            double ix = (double)left_pad + (target - dw) * 0.5;
            double iy = ((double)th - dh) * 0.5;
            cairo_save(cr);
            cairo_translate(cr, ix, iy);
            cairo_scale(cr, scale, scale);
            cairo_set_source_surface(cr, c->icon_surface, 0.0, 0.0);
            cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
            cairo_paint_with_alpha(cr, c->is_focused ? 1.0 : 0.65);
            cairo_restore(cr);
            left_pad += 22;
            avail_w -= 22;
        }
    }

    if (c->title[0] != '\0' && avail_w > 12) {
        const char *font_family = (theme->font_family[0] != '\0') ? theme->font_family : "Sans";
        ColorRGBA fg = theme->fg_color;
        cairo_set_source_rgba(cr, fg.r, fg.g, fg.b, c->is_focused ? fg.a : 0.6);
        text_render_draw(cr, font_family, 11.5, 0,
                         (double)left_pad, 0.0, (double)avail_w,
                         TEXT_ALIGN_CENTER, (double)th, c->title);
    }

    for (int i = 0; i < btn_count; i++) {
        draw_button_glyph(cr, cfg->windowdeco, &btns[i], theme, c->is_focused);
    }

    cairo_destroy(cr);
    cairo_surface_flush(surface);
    cairo_surface_finish(surface);
    cairo_surface_destroy(surface);
}
