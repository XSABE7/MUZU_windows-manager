// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_THEME_H
#define MUZU_THEME_H

#include <stddef.h>
#include <X11/Xlib.h>
#include "wm.h"

/* Resolve whether dark mode should be active from `mode` ("light", "dark", "auto")
 * and an optional GTK3 settings.ini path. Defaults to 0 (light). */
int theme_resolve_is_dark(const char *mode, const char *gtk_settings_ini_path);

/* Return 1 if compiled with GTK3 style-context support (HAVE_GTK3), 0 otherwise. */
int theme_has_gtk3_support(void);

/* Load theme palette and metadata into `out` using an explicit GTK3 settings.ini path. */
void theme_load_with_ini(GtkTheme *out, const char *mode, const char *backend,
                         const char *gtk_settings_ini_path);

/* Load theme palette and metadata into `out` using the user's default GTK3 settings.ini. */
void theme_load(GtkTheme *out, const char *mode, const char *backend);

/* Allocate an X11 pixel for `c` on `dpy`, or return `fallback` on failure/NULL display. */
unsigned long theme_color_to_xpixel(Display *dpy, ColorRGBA c, unsigned long fallback);

/* Format `c` as a lowercase #rrggbb hex string into `out`. */
void theme_color_to_hex(ColorRGBA c, char *out, size_t out_len);

#endif /* MUZU_THEME_H */
