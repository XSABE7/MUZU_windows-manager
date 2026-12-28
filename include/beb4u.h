// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_BEB4U_H
#define MUZU_BEB4U_H

#include <X11/Xlib.h>
#include "wm.h"

typedef enum {
    BEB4U_DECO_NONE    = 0,
    BEB4U_DECO_WINDOWS = 1, /* min, max, close on right */
    BEB4U_DECO_MAC     = 2  /* close, min, max on left */
} Beb4uDecoStyle;

typedef enum {
    BEB4U_BTN_NONE = 0,
    BEB4U_BTN_CLOSE,
    BEB4U_BTN_MAXIMIZE,
    BEB4U_BTN_MINIMIZE
} Beb4uButton;

#define BEB4U_TITLEBAR_HEIGHT 24

typedef struct {
    int enabled_border;      /* default 0 */
    int width;               /* default 1, clamped [0, 16] */
    int resize_border;       /* default 0, clamped [0, 16] clickable resize grip */
    char focus_color[16];    /* default "#4a4a4a" */
    char unfocus_color[16];  /* default "#b8b8b8" */
    Beb4uDecoStyle windowdeco; /* default BEB4U_DECO_NONE */
    unsigned long focus_pixel;
    unsigned long unfocus_pixel;
} Beb4uConfig;

typedef struct {
    int x, y, w, h;
    Beb4uButton button;
} Beb4uButtonRect;

/* Populate `cfg` with MUZUwm borderless neutral defaults. */
void beb4u_init_defaults(Beb4uConfig *cfg);

/* Load `b4u.conf` from `path` into `cfg`. Returns 1 on success, 0 on open failure. */
int beb4u_load_file(Beb4uConfig *cfg, const char *path);

/* Load `b4u.conf` from ~/.config/muzuwm/b4u.conf, /etc/muzuwm/b4u.conf, or defaults,
 * and allocate X11 border pixels if `dpy` is non-NULL. */
void beb4u_load(Display *dpy, Beb4uConfig *cfg);

/* Allocate X11 pixel values for focus/unfocus border colors (safe when `dpy` is NULL). */
void beb4u_alloc_pixels(Display *dpy, Beb4uConfig *cfg);

/* Return effective X11 border width for `c` (0 when disabled, fullscreen, or borderless). */
int beb4u_effective_border_width(const Beb4uConfig *cfg, const Client *c);

/* Return effective titlebar height for `c` (0 when windowdeco==0, fullscreen, borderless, or CSD). */
int beb4u_effective_titlebar_height(const Beb4uConfig *cfg, const Client *c);

/* Return effective clickable resize grip border width for `c` (0 when disabled, fullscreen, borderless, CSD, or splash). */
int beb4u_effective_resize_border(const Beb4uConfig *cfg, const Client *c);

/* Compute frame extents (left, right, top, bottom) for `c`. */
void beb4u_frame_extents(const Beb4uConfig *cfg, const Client *c,
                         int *out_left, int *out_right, int *out_top, int *out_bottom);

/* Hit-test frame-relative coordinates `(x, y)` against resize borders/corners.
 * Returns one of WM_MOVERESIZE_SIZE_* or -1 if outside the resize grip. */
int beb4u_hit_test_resize(const Beb4uConfig *cfg, const Client *c,
                          int frame_w, int frame_h, int x, int y);

/* Apply X11 border width and focus/unfocus border color to `c`. */
void beb4u_apply_border(Display *dpy, const Beb4uConfig *cfg, const Client *c);

/* Compute up to 3 titlebar button rects into `out`. Returns button count (0 or 3). */
int beb4u_compute_buttons(const Beb4uConfig *cfg, int frame_w, Beb4uButtonRect out[3]);

/* Hit-test titlebar coordinates `(x, y)` against computed button rects. */
Beb4uButton beb4u_hit_test_button(const Beb4uConfig *cfg, int frame_w, int x, int y);

/* Render flat Cairo titlebar strip into `frame` using `theme` colors. */
void beb4u_render_titlebar(Display *dpy, const Beb4uConfig *cfg, const GtkTheme *theme,
                           const Client *c, Window frame, int frame_w);

#endif /* MUZU_BEB4U_H */
