#ifndef MUZU_FRAME_H
#define MUZU_FRAME_H

#include "wm_state.h"

typedef enum {
    FRAME_BTN_NONE = 0,
    FRAME_BTN_ICONIFY = 1,
    FRAME_BTN_MAX = 2,
    FRAME_BTN_CLOSE = 3,
    FRAME_BTN_DESK = 4,
    FRAME_BTN_SHADE = 5
} FrameBtn;

int frame_shaded_height(const RrTheme *theme);

void frame_compute_extents(const RrTheme *theme, int can_resize, int is_fullscreen,
                           int is_maximized, int is_decorated,
                           int *out_l, int *out_r, int *out_t, int *out_b);
void frame_inner_to_outer(int ix, int iy, int iw, int ih, int l, int r, int t, int b,
                          int *ox, int *oy, int *ow, int *oh);
void frame_outer_to_inner(int ox, int oy, int ow, int oh, int l, int r, int t, int b,
                          int *ix, int *iy, int *iw, int *ih);
int frame_hit_button(const Client *c, Window w);
int frame_hit_resize_dir(const Client *c, Window w, int rx, int ry);
void frame_create(WmState *st, Client *c);
void frame_destroy(WmState *st, Client *c, int remap_client);
void frame_layout_subwindows(WmState *st, Client *c);
void frame_set_fullscreen(WmState *st, Client *c, int fullscreen);

void wm_client_sync_geometry(WmState *st, Client *c);
void wm_send_synthetic_configure_notify(WmState *st, const Client *c);
void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg);

#endif
