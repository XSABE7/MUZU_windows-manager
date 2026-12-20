// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include "titlebar.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static ColorRGBA rgba_from_rgb8(unsigned int r, unsigned int g, unsigned int b) {
    ColorRGBA c;
    c.r = (double)r / 255.0;
    c.g = (double)g / 255.0;
    c.b = (double)b / 255.0;
    c.a = 1.0;
    return c;
}

static int hex_digit(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
    return -1;
}

static int parse_hex_rgba(const char *s, ColorRGBA *out) {
    if (!s || !out) return 0;
    if (s[0] == '#') s++;
    if (strlen(s) != 6) return 0;
    int d[6];
    for (int i = 0; i < 6; i++) {
        d[i] = hex_digit(s[i]);
        if (d[i] < 0) return 0;
    }
    *out = rgba_from_rgb8((unsigned int)((d[0] << 4) | d[1]),
                          (unsigned int)((d[2] << 4) | d[3]),
                          (unsigned int)((d[4] << 4) | d[5]));
    return 1;
}

static int parse_bool_val(const char *val, int *out) {
    if (!val || !out) return 0;
    if (strcasecmp(val, "1") == 0 || strcasecmp(val, "true") == 0 ||
        strcasecmp(val, "yes") == 0 || strcasecmp(val, "on") == 0) {
        *out = 1;
        return 1;
    }
    if (strcasecmp(val, "0") == 0 || strcasecmp(val, "false") == 0 ||
        strcasecmp(val, "no") == 0 || strcasecmp(val, "off") == 0) {
        *out = 0;
        return 1;
    }
    return 0;
}

static int parse_clamped_int(const char *val, int lo, int hi, int *out) {
    if (!val || val[0] == '\0' || !out) return 0;
    char *end = NULL;
    long v = strtol(val, &end, 10);
    if (!end || *end != '\0') return 0;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    *out = (int)v;
    return 1;
}

static char *trim_inplace(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static void parse_buttons_list(const char *val, TitlebarConfig *out) {
    out->button_count = 0;
    if (!val || val[0] == '\0') return;
    char buf[128];
    snprintf(buf, sizeof(buf), "%s", val);

    char *save = NULL;
    for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char *t = trim_inplace(tok);
        if (t[0] == '\0') continue;
        TitlebarButtonType btn;
        if (strcasecmp(t, "close") == 0) btn = TB_BTN_CLOSE;
        else if (strcasecmp(t, "maximize") == 0) btn = TB_BTN_MAXIMIZE;
        else if (strcasecmp(t, "minimize") == 0) btn = TB_BTN_MINIMIZE;
        else continue;

        int dup = 0;
        for (int i = 0; i < out->button_count; i++) {
            if (out->buttons[i] == btn) { dup = 1; break; }
        }
        if (!dup && out->button_count < TITLEBAR_MAX_BUTTONS) {
            out->buttons[out->button_count++] = btn;
        }
    }
}

void titlebar_config_init_defaults(TitlebarConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->enabled = 0;
    cfg->height = TITLEBAR_DEFAULT_HEIGHT;
    cfg->bg_focus = rgba_from_rgb8(0x1e, 0x1e, 0x2e);
    cfg->bg_unfocus = rgba_from_rgb8(0x18, 0x18, 0x25);
    cfg->fg_focus = rgba_from_rgb8(0xcd, 0xd6, 0xf4);
    cfg->fg_unfocus = rgba_from_rgb8(0x6c, 0x70, 0x86);
    cfg->border_color = rgba_from_rgb8(0x31, 0x32, 0x44);
    cfg->title_align = TB_ALIGN_LEFT;
    cfg->show_title = 1;
    snprintf(cfg->font_family, sizeof(cfg->font_family), "%s", "sans-serif");
    cfg->font_size = 11.0;
    cfg->button_side = TB_SIDE_RIGHT;
    cfg->button_style = TB_STYLE_NONE;
    cfg->button_style_explicit = 0;
    cfg->button_count = 0;
    cfg->button_size = 12;
    cfg->button_spacing = 24;
    cfg->btn_close_color = rgba_from_rgb8(0xf3, 0x8b, 0xa8);
    cfg->btn_max_color = rgba_from_rgb8(0xa6, 0xe3, 0xa1);
    cfg->btn_min_color = rgba_from_rgb8(0xf9, 0xe2, 0xaf);
    cfg->btn_unfocus_color = rgba_from_rgb8(0x58, 0x5b, 0x70);
    cfg->btn_disabled_color = rgba_from_rgb8(0x45, 0x47, 0x5a);
    snprintf(cfg->btn_close_label, sizeof(cfg->btn_close_label), "%s", "x");
    snprintf(cfg->btn_max_label, sizeof(cfg->btn_max_label), "%s", "+");
    snprintf(cfg->btn_min_label, sizeof(cfg->btn_min_label), "%s", "-");
}

void titlebar_config_parse(const char *text, TitlebarConfig *out) {
    if (!out) return;
    titlebar_config_init_defaults(out);
    if (!text || text[0] == '\0') return;

    const char *p = text;
    while (*p != '\0') {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[256];
        size_t copy_len = (len < sizeof(line) - 1) ? len : (sizeof(line) - 1);
        memcpy(line, p, copy_len);
        line[copy_len] = '\0';
        p = nl ? (nl + 1) : (p + len);

        char *s = trim_inplace(line);
        if (s[0] == '\0' || s[0] == '#') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = trim_inplace(s);
        char *val = trim_inplace(eq + 1);
        if (key[0] == '\0') continue;

        if (strcmp(key, "enabled") == 0) {
            parse_bool_val(val, &out->enabled);
        } else if (strcmp(key, "height") == 0) {
            parse_clamped_int(val, TITLEBAR_MIN_HEIGHT, TITLEBAR_MAX_HEIGHT, &out->height);
        } else if (strcmp(key, "bg_focus") == 0) {
            parse_hex_rgba(val, &out->bg_focus);
        } else if (strcmp(key, "bg_unfocus") == 0) {
            parse_hex_rgba(val, &out->bg_unfocus);
        } else if (strcmp(key, "fg_focus") == 0) {
            parse_hex_rgba(val, &out->fg_focus);
        } else if (strcmp(key, "fg_unfocus") == 0) {
            parse_hex_rgba(val, &out->fg_unfocus);
        } else if (strcmp(key, "border_color") == 0) {
            parse_hex_rgba(val, &out->border_color);
        } else if (strcmp(key, "title_align") == 0) {
            if (strcasecmp(val, "center") == 0) out->title_align = TB_ALIGN_CENTER;
            else if (strcasecmp(val, "left") == 0) out->title_align = TB_ALIGN_LEFT;
        } else if (strcmp(key, "show_title") == 0) {
            parse_bool_val(val, &out->show_title);
        } else if (strcmp(key, "font_family") == 0) {
            if (val[0] != '\0') snprintf(out->font_family, sizeof(out->font_family), "%s", val);
        } else if (strcmp(key, "font_size") == 0) {
            char *end = NULL;
            double fs = strtod(val, &end);
            if (end && *end == '\0' && !isnan(fs) && !isinf(fs)) {
                if (fs < 8.0) fs = 8.0;
                if (fs > 20.0) fs = 20.0;
                out->font_size = fs;
            }
        } else if (strcmp(key, "button_side") == 0) {
            if (strcasecmp(val, "left") == 0) out->button_side = TB_SIDE_LEFT;
            else if (strcasecmp(val, "right") == 0) out->button_side = TB_SIDE_RIGHT;
        } else if (strcmp(key, "button_style") == 0) {
            if (strcasecmp(val, "none") == 0) {
                out->button_style = TB_STYLE_NONE;
                out->button_style_explicit = 1;
            } else if (strcasecmp(val, "circle") == 0) {
                out->button_style = TB_STYLE_CIRCLE;
                out->button_style_explicit = 1;
            } else if (strcasecmp(val, "symbol") == 0) {
                out->button_style = TB_STYLE_SYMBOL;
                out->button_style_explicit = 1;
            } else if (strcasecmp(val, "text") == 0) {
                out->button_style = TB_STYLE_TEXT;
                out->button_style_explicit = 1;
            }
        } else if (strcmp(key, "buttons") == 0) {
            parse_buttons_list(val, out);
        } else if (strcmp(key, "button_size") == 0) {
            parse_clamped_int(val, 8, 24, &out->button_size);
        } else if (strcmp(key, "button_spacing") == 0) {
            parse_clamped_int(val, 16, 40, &out->button_spacing);
        } else if (strcmp(key, "btn_close_color") == 0) {
            parse_hex_rgba(val, &out->btn_close_color);
        } else if (strcmp(key, "btn_max_color") == 0) {
            parse_hex_rgba(val, &out->btn_max_color);
        } else if (strcmp(key, "btn_min_color") == 0) {
            parse_hex_rgba(val, &out->btn_min_color);
        } else if (strcmp(key, "btn_unfocus_color") == 0) {
            parse_hex_rgba(val, &out->btn_unfocus_color);
        } else if (strcmp(key, "btn_disabled_color") == 0) {
            parse_hex_rgba(val, &out->btn_disabled_color);
        } else if (strcmp(key, "btn_close_label") == 0) {
            if (val[0] != '\0') snprintf(out->btn_close_label, sizeof(out->btn_close_label), "%s", val);
        } else if (strcmp(key, "btn_max_label") == 0) {
            if (val[0] != '\0') snprintf(out->btn_max_label, sizeof(out->btn_max_label), "%s", val);
        } else if (strcmp(key, "btn_min_label") == 0) {
            if (val[0] != '\0') snprintf(out->btn_min_label, sizeof(out->btn_min_label), "%s", val);
        }
    }

    if (!out->button_style_explicit && out->button_count > 0) {
        out->button_style = TB_STYLE_CIRCLE;
    }
}

int titlebar_should_frame_client(const TitlebarConfig *cfg, const Client *c) {
    if (!cfg || !c || !cfg->enabled) return 0;
    if (c->is_csd || c->is_splash || c->is_fullscreen) return 0;
    return 1;
}

int titlebar_button_index_at(const TitlebarConfig *cfg, int click_x, int click_y, int width) {
    if (!cfg || width <= 0) return -1;
    if (click_y < 0 || click_y >= cfg->height) return -1;
    if (click_x < 0 || click_x >= width) return -1;
    if (cfg->button_style == TB_STYLE_NONE || cfg->button_count <= 0) return -1;

    int spacing = (cfg->button_spacing > 0) ? cfg->button_spacing : 24;
    int group_w = cfg->button_count * spacing;
    int start_x = (cfg->button_side == TB_SIDE_LEFT)
                      ? TITLEBAR_BUTTON_EDGE_PAD
                      : (width - TITLEBAR_BUTTON_EDGE_PAD - group_w);
    if (click_x < start_x || click_x >= start_x + group_w) return -1;
    int idx = (click_x - start_x) / spacing;
    if (idx < 0 || idx >= cfg->button_count) return -1;
    return idx;
}

TitlebarAction titlebar_hit_test(const TitlebarConfig *cfg, int click_x, int click_y, int width, const Client *c) {
    if (!cfg || width <= 0) return TITLEBAR_CLICK_NONE;
    if (click_y < 0 || click_y >= cfg->height || click_x < 0 || click_x >= width) {
        return TITLEBAR_CLICK_NONE;
    }
    int idx = titlebar_button_index_at(cfg, click_x, click_y, width);
    if (idx < 0) return TITLEBAR_CLICK_DRAG;

    switch (cfg->buttons[idx]) {
        case TB_BTN_CLOSE:
            return TITLEBAR_CLICK_CLOSE;
        case TB_BTN_MAXIMIZE:
            if (c && !c->can_fullscreen) return TITLEBAR_CLICK_NONE;
            return TITLEBAR_CLICK_MAXIMIZE;
        case TB_BTN_MINIMIZE:
            return TITLEBAR_CLICK_MINIMIZE;
        default:
            return TITLEBAR_CLICK_DRAG;
    }
}

int titlebar_format_state(const TitlebarConfig *cfg, int framed_clients, char *out, size_t out_len) {
    if (!cfg || !out || out_len == 0) return 0;
    int n = snprintf(out, out_len, "enabled=%d\nheight=%d\nframed_clients=%d\n",
                     cfg->enabled ? 1 : 0, cfg->height, framed_clients >= 0 ? framed_clients : 0);
    if (n < 0 || (size_t)n >= out_len) return 0;
    return n;
}

static ColorRGBA resolve_button_color(const TitlebarConfig *cfg, const Client *c, TitlebarButtonType btn) {
    if (!c || !c->is_focused) return cfg->btn_unfocus_color;
    if (btn == TB_BTN_MAXIMIZE && !c->can_fullscreen) return cfg->btn_disabled_color;
    switch (btn) {
        case TB_BTN_CLOSE:    return cfg->btn_close_color;
        case TB_BTN_MAXIMIZE: return cfg->btn_max_color;
        case TB_BTN_MINIMIZE: return cfg->btn_min_color;
        default:              return cfg->fg_focus;
    }
}

static const char *resolve_button_label(const TitlebarConfig *cfg, TitlebarButtonType btn) {
    switch (btn) {
        case TB_BTN_CLOSE:    return cfg->btn_close_label;
        case TB_BTN_MAXIMIZE: return cfg->btn_max_label;
        case TB_BTN_MINIMIZE: return cfg->btn_min_label;
        default:              return "";
    }
}

void titlebar_draw_surface(cairo_surface_t *surface, int width, const Client *c, const TitlebarConfig *cfg) {
    if (!surface || !c || !cfg) return;
    int w = (width > 0) ? width : 100;
    int h = (cfg->height >= TITLEBAR_MIN_HEIGHT && cfg->height <= TITLEBAR_MAX_HEIGHT)
                ? cfg->height
                : TITLEBAR_DEFAULT_HEIGHT;

    cairo_t *cr = cairo_create(surface);
    if (!cr || cairo_status(cr) != CAIRO_STATUS_SUCCESS) {
        if (cr) cairo_destroy(cr);
        return;
    }

    // 1. Background fill
    ColorRGBA bg = c->is_focused ? cfg->bg_focus : cfg->bg_unfocus;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgb(cr, bg.r, bg.g, bg.b);
    cairo_rectangle(cr, 0.0, 0.0, (double)w, (double)h);
    cairo_fill(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 2. Bottom 1px divider
    cairo_set_source_rgb(cr, cfg->border_color.r, cfg->border_color.g, cfg->border_color.b);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0.0, (double)h - 0.5);
    cairo_line_to(cr, (double)w, (double)h - 0.5);
    cairo_stroke(cr);

    // 3. Button geometry calculation
    int has_buttons = (cfg->button_style != TB_STYLE_NONE && cfg->button_count > 0);
    int spacing = (cfg->button_spacing > 0) ? cfg->button_spacing : 24;
    int group_w = has_buttons ? (cfg->button_count * spacing) : 0;
    int btn_start_x = (cfg->button_side == TB_SIDE_LEFT)
                          ? TITLEBAR_BUTTON_EDGE_PAD
                          : (w - TITLEBAR_BUTTON_EDGE_PAD - group_w);

    // 4. Title text clipped outside button region
    double text_left = 10.0;
    double text_right = (double)w - 10.0;
    if (has_buttons) {
        if (cfg->button_side == TB_SIDE_LEFT) {
            text_left = (double)(TITLEBAR_BUTTON_EDGE_PAD + group_w + 8);
        } else {
            text_right = (double)(btn_start_x - 8);
        }
    }
    double text_w = text_right - text_left;
    if (cfg->show_title && text_w > 12.0) {
        const char *title = (c->title[0] != '\0') ? c->title : "MUZUwm";
        const char *font_fam = (cfg->font_family[0] != '\0') ? cfg->font_family : "sans-serif";
        double font_sz = (cfg->font_size >= 8.0 && cfg->font_size <= 20.0) ? cfg->font_size : 11.0;
        ColorRGBA fg = c->is_focused ? cfg->fg_focus : cfg->fg_unfocus;

        cairo_save(cr);
        cairo_rectangle(cr, text_left, 0.0, text_w, (double)h);
        cairo_clip(cr);

        cairo_select_font_face(cr, font_fam, CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, font_sz);
        cairo_set_source_rgb(cr, fg.r, fg.g, fg.b);

        cairo_text_extents_t ext;
        cairo_text_extents(cr, title, &ext);
        double tx = text_left;
        if (cfg->title_align == TB_ALIGN_CENTER) {
            double centered = ((double)w - ext.width) / 2.0 - ext.x_bearing;
            if (centered < text_left) centered = text_left;
            if (centered + ext.width > text_right) centered = text_left;
            tx = centered;
        }
        double ty = ((double)h - ext.height) / 2.0 - ext.y_bearing;
        cairo_move_to(cr, tx, ty);
        cairo_show_text(cr, title);
        cairo_restore(cr);
    }

    // 5. Declarative buttons (zero hardcoded X/M/Z)
    if (has_buttons) {
        double cy = (double)h / 2.0;
        double sz = (double)cfg->button_size;
        if (sz > (double)h - 6.0) sz = (double)h - 6.0;
        if (sz < 6.0) sz = 6.0;
        double half = sz / 2.0;

        for (int i = 0; i < cfg->button_count; i++) {
            TitlebarButtonType btn = cfg->buttons[i];
            double cx = (double)btn_start_x + (double)i * (double)spacing + (double)spacing / 2.0;
            int is_disabled = (btn == TB_BTN_MAXIMIZE && !c->can_fullscreen);
            int is_hovered = (i == c->titlebar_hover_btn && !is_disabled);
            ColorRGBA col = resolve_button_color(cfg, c, btn);

            if (is_hovered) {
                double hr = (half + 3.5 < (double)h / 2.0 - 1.0) ? (half + 3.5) : ((double)h / 2.0 - 1.0);
                if (hr > 2.0) {
                    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
                    cairo_arc(cr, cx, cy, hr, 0.0, 2.0 * M_PI);
                    cairo_fill(cr);
                }
            }

            cairo_set_source_rgb(cr, col.r, col.g, col.b);
            if (cfg->button_style == TB_STYLE_CIRCLE) {
                cairo_arc(cr, cx, cy, half, 0.0, 2.0 * M_PI);
                cairo_fill(cr);
            } else if (cfg->button_style == TB_STYLE_SYMBOL) {
                double r = half * 0.72;
                cairo_set_line_width(cr, 1.5);
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                if (btn == TB_BTN_CLOSE) {
                    cairo_move_to(cr, cx - r, cy - r);
                    cairo_line_to(cr, cx + r, cy + r);
                    cairo_move_to(cr, cx + r, cy - r);
                    cairo_line_to(cr, cx - r, cy + r);
                    cairo_stroke(cr);
                } else if (btn == TB_BTN_MAXIMIZE) {
                    cairo_rectangle(cr, cx - r, cy - r, r * 2.0, r * 2.0);
                    cairo_stroke(cr);
                } else if (btn == TB_BTN_MINIMIZE) {
                    cairo_move_to(cr, cx - r, cy + r * 0.35);
                    cairo_line_to(cr, cx + r, cy + r * 0.35);
                    cairo_stroke(cr);
                }
            } else if (cfg->button_style == TB_STYLE_TEXT) {
                const char *lbl = resolve_button_label(cfg, btn);
                const char *font_fam = (cfg->font_family[0] != '\0') ? cfg->font_family : "sans-serif";
                cairo_select_font_face(cr, font_fam, CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
                cairo_set_font_size(cr, sz);
                cairo_text_extents_t ext;
                cairo_text_extents(cr, lbl, &ext);
                cairo_move_to(cr, cx - ext.width / 2.0 - ext.x_bearing,
                                  cy - ext.height / 2.0 - ext.y_bearing);
                cairo_show_text(cr, lbl);
            }
        }
    }

    cairo_destroy(cr);
}

void titlebar_draw(Display *dpy, Client *c, const TitlebarConfig *cfg) {
    if (!dpy || !c || !cfg || c->frame == None || c->titlebar_height <= 0) return;
    int screen = DefaultScreen(dpy);
    Visual *visual = DefaultVisual(dpy, screen);
    int width = (c->width > 0) ? c->width : 100;
    int h = c->titlebar_height;

    if (!c->titlebar_surface) {
        c->titlebar_surface = cairo_xlib_surface_create(dpy, c->frame, visual, width, h);
    } else {
        cairo_xlib_surface_set_size(c->titlebar_surface, width, h);
    }
    if (!c->titlebar_surface || cairo_surface_status(c->titlebar_surface) != CAIRO_STATUS_SUCCESS) {
        return;
    }

    titlebar_draw_surface(c->titlebar_surface, width, c, cfg);
    cairo_surface_flush(c->titlebar_surface);
    XFlush(dpy);
}

void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg) {
    if (!c || !cfg) return;
    if (!c->can_fullscreen) return;

    int bw = (cfg->border_width > 0) ? cfg->border_width : 0;
    int max_w = cfg->screen_width - cfg->left_inset - cfg->right_inset - 2 * bw;
    int max_h = cfg->screen_height - cfg->top_inset - cfg->bottom_inset - 2 * bw;
    if (max_w < 10) max_w = 10;
    if (max_h < 10) max_h = 10;

    int th = (c->frame != None && c->titlebar_height > 0) ? c->titlebar_height : 0;

    if (!c->is_maximized) {
        c->saved_x = c->x;
        c->saved_y = c->y;
        c->saved_width = c->width;
        c->saved_height = c->height;
        c->saved_mode = c->mode;

        c->mode = CLIENT_FLOATING;
        c->snap_state = SNAP_TOP;
        c->x = cfg->mon_x + cfg->left_inset;
        c->y = cfg->mon_y + cfg->top_inset;
        c->width = max_w;
        c->height = max_h;
        c->is_maximized = 1;

        if (dpy) {
            Window target = client_outer_win(c);
            XMoveResizeWindow(dpy, target, c->x, c->y, c->width, c->height);
            if (c->frame != None) {
                int ch = c->height - th;
                if (ch < 10) ch = 10;
                XMoveResizeWindow(dpy, c->win, 0, th, c->width, ch);
            }
        }
    } else {
        int bad_saved = (c->saved_width <= 0 || c->saved_width >= max_w ||
                         c->saved_height <= 0 || c->saved_height >= max_h);
        if (bad_saved) {
            c->saved_width = cfg->screen_width * 3 / 5;
            c->saved_height = cfg->screen_height * 3 / 5;
            c->saved_x = cfg->mon_x + cfg->left_inset + (max_w - c->saved_width) / 2;
            c->saved_y = cfg->mon_y + cfg->top_inset + (max_h - c->saved_height) / 2;
            c->saved_mode = CLIENT_FLOATING;
        }
        c->x = c->saved_x;
        c->y = c->saved_y;
        c->width = (c->saved_width > 0) ? c->saved_width : 600;
        c->height = (c->saved_height > 0) ? c->saved_height : 400;
        c->mode = c->saved_mode;
        c->snap_state = SNAP_NONE;
        c->is_maximized = 0;

        if (dpy) {
            Window target = client_outer_win(c);
            XMoveResizeWindow(dpy, target, c->x, c->y, c->width, c->height);
            if (c->frame != None) {
                int ch = c->height - th;
                if (ch < 10) ch = 10;
                XMoveResizeWindow(dpy, c->win, 0, th, c->width, ch);
            }
        }
    }
}

void titlebar_cleanup(Client *c) {
    if (!c) return;
    if (c->titlebar_surface) {
        cairo_surface_finish(c->titlebar_surface);
        cairo_surface_destroy(c->titlebar_surface);
        c->titlebar_surface = NULL;
    }
}
