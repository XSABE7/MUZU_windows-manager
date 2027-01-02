// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "theme.h"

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

int theme_resolve_is_dark(const char *mode, const char *unused_ini_path) {
    (void)unused_ini_path;
    return (mode && strcasecmp(mode, "dark") == 0) ? 1 : 0;
}

int theme_load_with_ini(GtkTheme *out, const char *mode, const char *unused_ini_path) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));

    int is_dark = theme_resolve_is_dark(mode, unused_ini_path);
    out->is_dark = is_dark;
    snprintf(out->theme_name, sizeof(out->theme_name), "%s",
             is_dark ? "muzuwm-dark" : "muzuwm-light");
    snprintf(out->icon_theme_name, sizeof(out->icon_theme_name), "%s", "Adwaita");
    snprintf(out->cursor_theme_name, sizeof(out->cursor_theme_name), "%s", "Adwaita");
    out->cursor_theme_size = 24;
    snprintf(out->font_family, sizeof(out->font_family), "%s", "Sans");
    out->font_size = 10.0;
    out->corner_radius = 0.0;

    if (is_dark) {
        out->bg_surface      = rgba_from_rgb8(0x22, 0x22, 0x22);
        out->border_color    = rgba_from_rgb8(0x3d, 0x3d, 0x3d);
        out->fg_color        = rgba_from_rgb8(0xe6, 0xe6, 0xe6);
        out->hover_bg        = rgba_from_rgb8(0x36, 0x36, 0x36);
        out->hover_fg        = rgba_from_rgb8(0xe6, 0xe6, 0xe6);
        out->accent_color    = rgba_from_rgb8(0xa8, 0xa8, 0xa8);
        out->separator_color = rgba_from_rgb8(0x3d, 0x3d, 0x3d);
    } else {
        out->bg_surface      = rgba_from_rgb8(0xf5, 0xf5, 0xf5);
        out->border_color    = rgba_from_rgb8(0xd0, 0xd0, 0xd0);
        out->fg_color        = rgba_from_rgb8(0x1f, 0x23, 0x28);
        out->hover_bg        = rgba_from_rgb8(0xe6, 0xe6, 0xe6);
        out->hover_fg        = rgba_from_rgb8(0x1f, 0x23, 0x28);
        out->accent_color    = rgba_from_rgb8(0x4a, 0x4a, 0x4a);
        out->separator_color = rgba_from_rgb8(0xd8, 0xd8, 0xd8);
    }
    return 1;
}

int theme_load(GtkTheme *out, const char *mode) {
    return theme_load_with_ini(out, mode, NULL);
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
