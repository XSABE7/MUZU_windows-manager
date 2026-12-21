// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <string.h>
#include "frame.h"

static void frame_sync_inner_window(Display *d, const Client *c) {
    if (!d || !c || c->frame == None || c->win == None) return;
    Beb4uConfig bcfg;
    beb4u_load(d, &bcfg);
    int th = beb4u_effective_titlebar_height(&bcfg, c);
    int inner_h = (c->height > th) ? (c->height - th) : 1;
    XMoveResizeWindow(d, c->win, 0, th, (unsigned int)c->width, (unsigned int)inner_h);
}

void wm_apply_client_border(WmState *st, const Client *c, int bw) {
    if (!st || !st->dpy || !c || c->win == None) return;
    (void)bw;
    Beb4uConfig bcfg;
    beb4u_load(st->dpy, &bcfg);
    beb4u_apply_border(st->dpy, &bcfg, c);
}

void wm_client_sync_geometry(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    Display *d = st->dpy;
    Window outer = client_outer_win(c);
    XMoveResizeWindow(d, outer, c->x, c->y, (unsigned int)c->width, (unsigned int)c->height);
    frame_sync_inner_window(d, c);
}

void wm_send_synthetic_configure_notify(WmState *st, const Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    XEvent ce;
    memset(&ce, 0, sizeof(ce));
    ce.type = ConfigureNotify;
    ce.xconfigure.display = st->dpy;
    ce.xconfigure.event = c->win;
    ce.xconfigure.window = c->win;
    ce.xconfigure.x = c->x;
    ce.xconfigure.y = c->y;
    ce.xconfigure.width = c->width;
    ce.xconfigure.height = c->height;
    ce.xconfigure.border_width = 0;
    ce.xconfigure.above = None;
    ce.xconfigure.override_redirect = False;
    XSendEvent(st->dpy, c->win, False, StructureNotifyMask, &ce);
}

void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg) {
    if (!c || !cfg) return;
    if (!c->can_fullscreen) return;

    int bw = (!c->is_borderless && cfg->border_width > 0) ? cfg->border_width : 0;
    int max_w = cfg->screen_width - cfg->left_inset - cfg->right_inset - 2 * bw;
    int max_h = cfg->screen_height - cfg->top_inset - cfg->bottom_inset - 2 * bw;
    if (max_w < 10) max_w = 10;
    if (max_h < 10) max_h = 10;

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
            frame_sync_inner_window(dpy, c);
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
            frame_sync_inner_window(dpy, c);
        }
    }
}
