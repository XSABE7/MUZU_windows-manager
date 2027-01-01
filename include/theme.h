#ifndef MUZU_THEME_H
#define MUZU_THEME_H

#include <stddef.h>
#include <X11/Xlib.h>
#include "wm.h"

/* Resolve whether dark mode should be active from `mode` ("light", "dark", "auto")
 * and an optional GTK3 settings.ini path. Defaults to 0 (light). */
int theme_resolve_is_dark(const char *mode, const char *gtk_settings_ini_path);

/* Load theme palette and metadata from GTK3 into `out` using an explicit settings.ini path.
 * Returns 1 on success, 0 if GTK3 fails to initialize (zero fallback palette). */
int theme_load_with_ini(GtkTheme *out, const char *mode, const char *gtk_settings_ini_path);

/* Load theme palette and metadata from GTK3 using the user's default settings.ini.
 * Returns 1 on success, 0 if GTK3 fails to initialize. */
int theme_load(GtkTheme *out, const char *mode);

/* Allocate an X11 pixel for `c` on `dpy`, or return `fallback` on failure/NULL display. */
unsigned long theme_color_to_xpixel(Display *dpy, ColorRGBA c, unsigned long fallback);

/* Format `c` as a lowercase #rrggbb hex string into `out`. */
void theme_color_to_hex(ColorRGBA c, char *out, size_t out_len);

#endif /* MUZU_THEME_H */
