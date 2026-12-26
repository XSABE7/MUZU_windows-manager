// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theme.h"

#ifdef HAVE_GTK3
/*
 * GTK3 GtkStyleContext color sampling adapted from xfwm4/src/ui_style.c
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * xfwm4 - (c) 2002-2011 Olivier Fourdan
 */
#include <gdk/gdk.h>
#include <gtk/gtk.h>
#include <pango/pango-font.h>
#endif

typedef struct {
    int prefer_dark;
    int has_dark_theme_name;
    char theme_name[128];
    char icon_theme_name[128];
    char cursor_theme_name[128];
    int cursor_theme_size;
    char font_name[128];
} GtkIniInfo;

static double clamp01(double v) {
    if (v < 0.0) return 0.0;
    if (v > 1.0) return 1.0;
    return v;
}

static ColorRGBA rgba_from_rgb8(unsigned int r, unsigned int g, unsigned int b) {
    ColorRGBA c;
    c.r = (double)r / 255.0;
    c.g = (double)g / 255.0;
    c.b = (double)b / 255.0;
    c.a = 1.0;
    return c;
}

static int ascii_tolower(int c) {
    if (c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}

static int ascii_strcasecmp(const char *a, const char *b) {
    if (!a || !b) {
        return (a == b) ? 0 : (a ? 1 : -1);
    }
    while (*a && *b) {
        int ca = ascii_tolower((unsigned char)*a);
        int cb = ascii_tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return ascii_tolower((unsigned char)*a) - ascii_tolower((unsigned char)*b);
}

static int ascii_ends_with_ci(const char *s, const char *suffix) {
    if (!s || !suffix) return 0;
    size_t slen = strlen(s);
    size_t suff_len = strlen(suffix);
    if (slen < suff_len) return 0;
    return ascii_strcasecmp(s + (slen - suff_len), suffix) == 0;
}

static char *trim_inplace(char *s) {
    if (!s) return NULL;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0) {
        char ch = s[len - 1];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            s[--len] = '\0';
        } else {
            break;
        }
    }
    return s;
}

static void strip_matching_quotes(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    if (len >= 2 &&
        ((s[0] == '"' && s[len - 1] == '"') ||
         (s[0] == '\'' && s[len - 1] == '\''))) {
        memmove(s, s + 1, len - 2);
        s[len - 2] = '\0';
    }
}

static void copy_str_field(char *dst, size_t dst_size, const char *src) {
    if (!dst || dst_size == 0 || !src || src[0] == '\0') return;
    snprintf(dst, dst_size, "%s", src);
}

static void parse_font_name(const char *font_str, char *family_out, size_t family_size, double *size_out) {
    if (!font_str || font_str[0] == '\0') return;
    char buf[128];
    copy_str_field(buf, sizeof(buf), font_str);
    char *trimmed = trim_inplace(buf);
    size_t len = strlen(trimmed);
    if (len == 0) return;

    char *last_space = strrchr(trimmed, ' ');
    if (last_space && last_space[1] != '\0') {
        char *endptr = NULL;
        double sz = strtod(last_space + 1, &endptr);
        if (endptr != last_space + 1 && *endptr == '\0' && isfinite(sz) && sz >= 1.0 && sz <= 256.0) {
            *size_out = sz;
            *last_space = '\0';
            trimmed = trim_inplace(trimmed);
        }
    }
    if (trimmed[0] != '\0') {
        copy_str_field(family_out, family_size, trimmed);
    }
}

static void discard_rest_of_line(FILE *f, const char *buf) {
    if (!f || !buf || strchr(buf, '\n') != NULL || feof(f) || ferror(f)) return;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {}
}

static void parse_gtk_settings_ini(const char *path, GtkIniInfo *info) {
    memset(info, 0, sizeof(*info));
    if (!path || path[0] == '\0') return;

    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[512];
    int in_settings = 1;
    while (fgets(line, sizeof(line), f) != NULL) {
        discard_rest_of_line(f, line);
        char *p = trim_inplace(line);
        if (!p || p[0] == '\0' || p[0] == '#' || p[0] == ';') {
            continue;
        }
        if (p[0] == '[') {
            char *close = strchr(p + 1, ']');
            if (!close) {
                continue;
            }
            *close = '\0';
            char *sec = trim_inplace(p + 1);
            in_settings = (ascii_strcasecmp(sec, "Settings") == 0) ? 1 : 0;
            continue;
        }
        if (!in_settings) {
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        char *key = trim_inplace(p);
        char *val = trim_inplace(eq + 1);
        strip_matching_quotes(val);
        val = trim_inplace(val);
        if (key[0] == '\0' || val[0] == '\0') {
            continue;
        }

        if (ascii_strcasecmp(key, "gtk-application-prefer-dark-theme") == 0) {
            if (ascii_strcasecmp(val, "1") == 0 ||
                ascii_strcasecmp(val, "true") == 0 ||
                ascii_strcasecmp(val, "yes") == 0) {
                info->prefer_dark = 1;
            } else if (ascii_strcasecmp(val, "0") == 0 ||
                       ascii_strcasecmp(val, "false") == 0 ||
                       ascii_strcasecmp(val, "no") == 0) {
                info->prefer_dark = 0;
            }
        } else if (ascii_strcasecmp(key, "gtk-theme-name") == 0) {
            copy_str_field(info->theme_name, sizeof(info->theme_name), val);
            if (ascii_ends_with_ci(val, "-dark")) {
                info->has_dark_theme_name = 1;
            }
        } else if (ascii_strcasecmp(key, "gtk-icon-theme-name") == 0) {
            copy_str_field(info->icon_theme_name, sizeof(info->icon_theme_name), val);
        } else if (ascii_strcasecmp(key, "gtk-cursor-theme-name") == 0) {
            copy_str_field(info->cursor_theme_name, sizeof(info->cursor_theme_name), val);
        } else if (ascii_strcasecmp(key, "gtk-cursor-theme-size") == 0) {
            char *endptr = NULL;
            long sz = strtol(val, &endptr, 10);
            if (endptr != val && *endptr == '\0' && sz >= 1 && sz <= 256) {
                info->cursor_theme_size = (int)sz;
            }
        } else if (ascii_strcasecmp(key, "gtk-font-name") == 0) {
            copy_str_field(info->font_name, sizeof(info->font_name), val);
        }
    }

    fclose(f);
}

static void apply_neutral_palette(GtkTheme *t, int is_dark) {
    t->corner_radius = 0.0;
    if (is_dark) {
        t->bg_surface      = rgba_from_rgb8(0x22, 0x22, 0x22); /* #222222 */
        t->panel_bg        = rgba_from_rgb8(0x2a, 0x2a, 0x2a); /* #2a2a2a */
        t->border_color    = rgba_from_rgb8(0x3d, 0x3d, 0x3d); /* #3d3d3d */
        t->fg_color        = rgba_from_rgb8(0xe6, 0xe6, 0xe6); /* #e6e6e6 */
        t->hover_bg        = rgba_from_rgb8(0x36, 0x36, 0x36); /* #363636 */
        t->hover_fg        = rgba_from_rgb8(0xe6, 0xe6, 0xe6); /* #e6e6e6 */
        t->accent_color    = rgba_from_rgb8(0xa8, 0xa8, 0xa8); /* #a8a8a8 */
        t->separator_color = rgba_from_rgb8(0x3d, 0x3d, 0x3d); /* #3d3d3d */
    } else {
        t->bg_surface      = rgba_from_rgb8(0xf5, 0xf5, 0xf5); /* #f5f5f5 */
        t->panel_bg        = rgba_from_rgb8(0xff, 0xff, 0xff); /* #ffffff */
        t->border_color    = rgba_from_rgb8(0xd0, 0xd0, 0xd0); /* #d0d0d0 */
        t->fg_color        = rgba_from_rgb8(0x1f, 0x23, 0x28); /* #1f2328 */
        t->hover_bg        = rgba_from_rgb8(0xe6, 0xe6, 0xe6); /* #e6e6e6 */
        t->hover_fg        = rgba_from_rgb8(0x1f, 0x23, 0x28); /* #1f2328 */
        t->accent_color    = rgba_from_rgb8(0x4a, 0x4a, 0x4a); /* #4a4a4a */
        t->separator_color = rgba_from_rgb8(0xd8, 0xd8, 0xd8); /* #d8d8d8 */
    }
}

#ifdef HAVE_GTK3
static ColorRGBA gdk_rgba_to_color(const GdkRGBA *rgba) {
    ColorRGBA c;
    c.r = clamp01(rgba->red);
    c.g = clamp01(rgba->green);
    c.b = clamp01(rgba->blue);
    c.a = (rgba->alpha > 0.0) ? clamp01(rgba->alpha) : 1.0;
    return c;
}

static int gtk3_lookup_or_fallback(GtkStyleContext *ctx, const char *named_color,
                                   const char *property, GtkStateFlags flags,
                                   ColorRGBA *out) {
    GdkRGBA rgba;
    if (named_color && gtk_style_context_lookup_color(ctx, named_color, &rgba) &&
        rgba.alpha > 0.0) {
        *out = gdk_rgba_to_color(&rgba);
        return 1;
    }
    if (property) {
        GdkRGBA *result = NULL;
        gtk_style_context_save(ctx);
        gtk_style_context_add_class(ctx, "gtkstyle-fallback");
        gtk_style_context_set_state(ctx, flags);
        gtk_style_context_get(ctx, flags, property, &result, NULL);
        gtk_style_context_restore(ctx);
        if (result) {
            int ok = (result->alpha > 0.0);
            if (ok) {
                *out = gdk_rgba_to_color(result);
            }
            gdk_rgba_free(result);
            if (ok) return 1;
        }
    }
    return 0;
}

static double color_luminance(ColorRGBA c) {
    return 0.2126 * clamp01(c.r) + 0.7152 * clamp01(c.g) + 0.0722 * clamp01(c.b);
}

static int sample_gtk3_style(GtkTheme *t) {
    XErrorHandler prev_xerr = XSetErrorHandler(NULL);
    XSetErrorHandler(prev_xerr);
    int gtk_ok = gtk_init_check(NULL, NULL);
    if (prev_xerr != NULL) {
        XSetErrorHandler(prev_xerr);
    }
    if (!gtk_ok) {
        return 0;
    }

    GtkSettings *settings = gtk_settings_get_default();
    if (settings) {
        g_object_set(settings,
                     "gtk-application-prefer-dark-theme",
                     (gboolean)(t->is_dark ? TRUE : FALSE),
                     NULL);
        if (t->theme_name[0] != '\0' &&
            strcmp(t->theme_name, "muzuwm-dark") != 0 &&
            strcmp(t->theme_name, "muzuwm-light") != 0) {
            g_object_set(settings, "gtk-theme-name", t->theme_name, NULL);
        }
    }

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    if (!win) {
        return 0;
    }
    gtk_widget_realize(win);
    if (!gtk_widget_get_realized(win)) {
        gtk_widget_destroy(win);
        return 0;
    }

    GtkStyleContext *ctx = gtk_widget_get_style_context(win);
    if (ctx) {
        ColorRGBA sampled;
        if (gtk3_lookup_or_fallback(ctx, "theme_bg_color",
                                    GTK_STYLE_PROPERTY_BACKGROUND_COLOR,
                                    GTK_STATE_FLAG_NORMAL, &sampled)) {
            int lum_ok = t->is_dark ? (color_luminance(sampled) < 0.5)
                                    : (color_luminance(sampled) >= 0.5);
            if (lum_ok) {
                t->bg_surface = sampled;
                t->panel_bg = sampled;
            }
        }
        if (gtk3_lookup_or_fallback(ctx, "theme_fg_color",
                                    GTK_STYLE_PROPERTY_COLOR,
                                    GTK_STATE_FLAG_NORMAL, &sampled)) {
            int fg_ok = t->is_dark ? (color_luminance(sampled) > 0.35)
                                   : (color_luminance(sampled) <= 0.65);
            if (fg_ok) {
                t->fg_color = sampled;
                t->hover_fg = sampled;
            }
        }
        if (gtk3_lookup_or_fallback(ctx, NULL,
                                    GTK_STYLE_PROPERTY_BACKGROUND_COLOR,
                                    GTK_STATE_FLAG_PRELIGHT, &sampled)) {
            t->hover_bg = sampled;
        }
        if (gtk3_lookup_or_fallback(ctx, NULL,
                                    GTK_STYLE_PROPERTY_COLOR,
                                    GTK_STATE_FLAG_PRELIGHT, &sampled)) {
            t->hover_fg = sampled;
        }
        if (gtk3_lookup_or_fallback(ctx, "theme_selected_bg_color",
                                    GTK_STYLE_PROPERTY_BACKGROUND_COLOR,
                                    GTK_STATE_FLAG_SELECTED, &sampled)) {
            t->accent_color = sampled;
        }
        if (gtk3_lookup_or_fallback(ctx, "borders", NULL,
                                    GTK_STATE_FLAG_NORMAL, &sampled)) {
            t->border_color = sampled;
            t->separator_color = sampled;
        }
    }

    gtk_widget_destroy(win);
    return 1;
}
#endif

int theme_resolve_is_dark(const char *mode, const char *gtk_settings_ini_path) {
    if (!mode || mode[0] == '\0' || ascii_strcasecmp(mode, "light") == 0) {
        return 0;
    }
    if (ascii_strcasecmp(mode, "dark") == 0) {
        return 1;
    }
    if (ascii_strcasecmp(mode, "auto") == 0) {
        GtkIniInfo info;
        parse_gtk_settings_ini(gtk_settings_ini_path, &info);
        return (info.prefer_dark || info.has_dark_theme_name) ? 1 : 0;
    }
    return 0;
}

int theme_has_gtk3_support(void) {
#ifdef HAVE_GTK3
    return 1;
#else
    return 0;
#endif
}

void theme_load_with_ini(GtkTheme *out, const char *mode, const char *backend,
                         const char *gtk_settings_ini_path) {
    if (!out) return;
    memset(out, 0, sizeof(*out));

    int is_dark = theme_resolve_is_dark(mode, gtk_settings_ini_path);
    out->is_dark = is_dark;

    copy_str_field(out->theme_name, sizeof(out->theme_name),
                   is_dark ? "muzuwm-dark" : "muzuwm-light");
    copy_str_field(out->icon_theme_name, sizeof(out->icon_theme_name), "Adwaita");
    copy_str_field(out->cursor_theme_name, sizeof(out->cursor_theme_name), "Adwaita");
    out->cursor_theme_size = 24;
    copy_str_field(out->font_family, sizeof(out->font_family), "Sans");
    out->font_size = 10.0;

    if (gtk_settings_ini_path && gtk_settings_ini_path[0] != '\0') {
        GtkIniInfo info;
        parse_gtk_settings_ini(gtk_settings_ini_path, &info);
        copy_str_field(out->theme_name, sizeof(out->theme_name), info.theme_name);
        copy_str_field(out->icon_theme_name, sizeof(out->icon_theme_name), info.icon_theme_name);
        copy_str_field(out->cursor_theme_name, sizeof(out->cursor_theme_name), info.cursor_theme_name);
        if (info.cursor_theme_size > 0) {
            out->cursor_theme_size = info.cursor_theme_size;
        }
        parse_font_name(info.font_name, out->font_family, sizeof(out->font_family), &out->font_size);
    }

    apply_neutral_palette(out, is_dark);

    int want_gtk3 = (!backend || backend[0] == '\0' ||
                     ascii_strcasecmp(backend, "auto") == 0 ||
                     ascii_strcasecmp(backend, "gtk3") == 0);
#ifdef HAVE_GTK3
    if (want_gtk3 && sample_gtk3_style(out)) {
        out->use_gtk3 = 1;
    } else {
        out->use_gtk3 = 0;
    }
#else
    (void)want_gtk3;
    out->use_gtk3 = 0;
#endif
}

void theme_load(GtkTheme *out, const char *mode, const char *backend) {
    char path_buf[1024];
    const char *ini_path = NULL;
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");

    if (xdg && xdg[0] == '/') {
        int n = snprintf(path_buf, sizeof(path_buf), "%s/gtk-3.0/settings.ini", xdg);
        if (n > 0 && (size_t)n < sizeof(path_buf)) {
            ini_path = path_buf;
        }
    } else if (home && home[0] == '/') {
        int n = snprintf(path_buf, sizeof(path_buf), "%s/.config/gtk-3.0/settings.ini", home);
        if (n > 0 && (size_t)n < sizeof(path_buf)) {
            ini_path = path_buf;
        }
    }

    theme_load_with_ini(out, mode, backend, ini_path);
}

unsigned long theme_color_to_xpixel(Display *dpy, ColorRGBA c, unsigned long fallback) {
    if (!dpy) return fallback;
    XColor xc;
    memset(&xc, 0, sizeof(xc));
    xc.red   = (unsigned short)(clamp01(c.r) * 65535.0 + 0.5);
    xc.green = (unsigned short)(clamp01(c.g) * 65535.0 + 0.5);
    xc.blue  = (unsigned short)(clamp01(c.b) * 65535.0 + 0.5);
    xc.flags = DoRed | DoGreen | DoBlue;
    Colormap cmap = DefaultColormap(dpy, DefaultScreen(dpy));
    if (XAllocColor(dpy, cmap, &xc)) {
        return xc.pixel;
    }
    return fallback;
}

void theme_color_to_hex(ColorRGBA c, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    unsigned int r = (unsigned int)(clamp01(c.r) * 255.0 + 0.5);
    unsigned int g = (unsigned int)(clamp01(c.g) * 255.0 + 0.5);
    unsigned int b = (unsigned int)(clamp01(c.b) * 255.0 + 0.5);
    snprintf(out, out_len, "#%02x%02x%02x", r, g, b);
}
