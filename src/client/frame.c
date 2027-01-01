#include <string.h>
#include "frame.h"

void wm_client_sync_geometry(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    unsigned int w = (unsigned int)((c->width > 0) ? c->width : 1);
    unsigned int h = (unsigned int)((c->height > 0) ? c->height : 1);
    XMoveResizeWindow(st->dpy, c->win, c->x, c->y, w, h);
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
    ce.xconfigure.width = (c->width > 0) ? c->width : 1;
    ce.xconfigure.height = (c->height > 0) ? c->height : 1;
    ce.xconfigure.border_width = 0;
    ce.xconfigure.above = None;
    ce.xconfigure.override_redirect = False;
    XSendEvent(st->dpy, c->win, False, StructureNotifyMask, &ce);
}

void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg) {
    if (!c || !cfg || !c->can_fullscreen) return;

    int max_w = cfg->screen_width - cfg->left_inset - cfg->right_inset;
    int max_h = cfg->screen_height - cfg->top_inset - cfg->bottom_inset;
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
    }

    if (dpy && c->win != None) {
        unsigned int mw = (unsigned int)((c->width > 0) ? c->width : 1);
        unsigned int mh = (unsigned int)((c->height > 0) ? c->height : 1);
        XMoveResizeWindow(dpy, c->win, c->x, c->y, mw, mh);
    }
}
