// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <string.h>
#include "frame.h"
#include "ewmh.h"
#include "shape.h"

#define FRAME_EVENT_MASK (SubstructureRedirectMask | SubstructureNotifyMask | \
                          ButtonPressMask | ButtonReleaseMask | PointerMotionMask | \
                          ExposureMask | EnterWindowMask | StructureNotifyMask)

static void frame_sync_inner_window(Display *d, const Beb4uConfig *beb4u, const Client *c) {
    if (!d || !beb4u || !c || c->frame == None || c->win == None) return;
    int fl = c->frame_left;
    int fr = c->frame_right;
    int ft = c->frame_th;
    int fb = c->frame_bottom;
    if (fl <= 0 && fr <= 0 && ft <= 0 && fb <= 0) {
        beb4u_frame_extents(beb4u, c, &fl, &fr, &ft, &fb);
    }
    int inner_w = (c->width > fl + fr) ? (c->width - fl - fr) : 1;
    int inner_h = (c->height > ft + fb) ? (c->height - ft - fb) : 1;
    XMoveResizeWindow(d, c->win, fl, ft, (unsigned int)inner_w, (unsigned int)inner_h);
}

void wm_client_render_titlebar(WmState *st, const Client *c) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    if (client_is_hidden(c)) return;
    if (beb4u_effective_titlebar_height(&st->beb4u, c) <= 0) return;
    beb4u_render_titlebar(st->dpy, &st->beb4u, &st->theme, c, c->frame, c->width);
}

void wm_apply_client_border(WmState *st, const Client *c, int bw) {
    if (!st || !st->dpy || !c || c->win == None) return;
    (void)bw;
    beb4u_apply_border(st->dpy, &st->beb4u, c);
    if (c->frame != None) {
        wm_client_render_titlebar(st, c);
    }
}

void wm_client_sync_geometry(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    Display *d = st->dpy;
    Window outer = client_outer_win(c);
    unsigned int w = (unsigned int)((c->width > 0) ? c->width : 1);
    unsigned int h = (unsigned int)((c->height > 0) ? c->height : 1);
    if (c->is_shaded && c->mode == CLIENT_FLOATING && c->frame != None && c->frame_th > 0) {
        XMoveResizeWindow(d, c->frame, c->x, c->y, w, (unsigned int)c->frame_th);
        wm_client_render_titlebar(st, c);
        return;
    }
    XMoveResizeWindow(d, outer, c->x, c->y, w, h);
    if (c->frame != None) {
        frame_sync_inner_window(d, &st->beb4u, c);
        wm_client_render_titlebar(st, c);
        wm_shape_sync_frame(st, c);
    }
}

void wm_send_synthetic_configure_notify(WmState *st, const Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    int fl = 0, fr = 0, ft = 0, fb = 0;
    if (c->frame != None) {
        fl = c->frame_left;
        fr = c->frame_right;
        ft = c->frame_th;
        fb = c->frame_bottom;
        if (fl <= 0 && fr <= 0 && ft <= 0 && fb <= 0) {
            beb4u_frame_extents(&st->beb4u, c, &fl, &fr, &ft, &fb);
        }
    }
    int inner_w = (c->width > fl + fr) ? (c->width - fl - fr) : 1;
    int inner_h = (c->height > ft + fb) ? (c->height - ft - fb) : 1;
    XEvent ce;
    memset(&ce, 0, sizeof(ce));
    ce.type = ConfigureNotify;
    ce.xconfigure.display = st->dpy;
    ce.xconfigure.event = c->win;
    ce.xconfigure.window = c->win;
    ce.xconfigure.x = c->x + fl;
    ce.xconfigure.y = c->y + ft;
    ce.xconfigure.width = inner_w;
    ce.xconfigure.height = inner_h;
    ce.xconfigure.border_width = 0;
    ce.xconfigure.above = None;
    ce.xconfigure.override_redirect = False;
    XSendEvent(st->dpy, c->win, False, StructureNotifyMask, &ce);
}

int wm_client_ensure_deco_frame(WmState *st, Client *c, int map_now) {
    if (!st || !st->dpy || !c || c->win == None || c->frame != None) return 0;
    int fl = 0, fr = 0, ft = 0, fb = 0;
    beb4u_frame_extents(&st->beb4u, c, &fl, &fr, &ft, &fb);
    if (fl <= 0 && fr <= 0 && ft <= 0 && fb <= 0) return 0;

    Display *d = st->dpy;
    XWindowAttributes wa;
    int was_mapped = (XGetWindowAttributes(d, c->win, &wa) && wa.map_state == IsViewable);

    if (c->is_maximized && !c->is_fullscreen) {
        c->saved_width += fl + fr;
        c->saved_height += ft + fb;
    } else if (c->mode == CLIENT_FLOATING && !c->is_fullscreen) {
        c->width += fl + fr;
        c->height += ft + fb;
    }
    int frame_w = (c->width > fl + fr) ? c->width : (fl + fr + 1);
    int frame_h = (c->height > ft + fb) ? c->height : (ft + fb + 1);
    int inner_w = (frame_w > fl + fr) ? (frame_w - fl - fr) : 1;
    int inner_h = (frame_h > ft + fb) ? (frame_h - ft - fb) : 1;
    int bw = beb4u_effective_border_width(&st->beb4u, c);

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.background_pixel = c->is_focused ? st->beb4u.focus_pixel : st->beb4u.unfocus_pixel;
    attrs.border_pixel = c->is_focused ? st->beb4u.focus_pixel : st->beb4u.unfocus_pixel;
    attrs.event_mask = FRAME_EVENT_MASK;

    Window frame = XCreateWindow(d, st->root,
                                 c->x, c->y,
                                 (unsigned int)frame_w,
                                 (unsigned int)frame_h,
                                 (unsigned int)bw,
                                 CopyFromParent, InputOutput, CopyFromParent,
                                 CWBackPixel | CWBorderPixel | CWEventMask,
                                 &attrs);
    if (frame == None) {
        if (c->is_maximized && !c->is_fullscreen) {
            if (c->saved_width > fl + fr) c->saved_width -= fl + fr;
            if (c->saved_height > ft + fb) c->saved_height -= ft + fb;
        } else if (c->mode == CLIENT_FLOATING && !c->is_fullscreen) {
            if (c->width > fl + fr) c->width -= fl + fr;
            if (c->height > ft + fb) c->height -= ft + fb;
        }
        return 0;
    }

    if (was_mapped) {
        c->ignore_unmap++;
    }
    XSetWindowBorderWidth(d, c->win, 0);
    XReparentWindow(d, c->win, frame, fl, ft);
    XMoveResizeWindow(d, c->win, fl, ft, (unsigned int)inner_w, (unsigned int)inner_h);
    c->frame = frame;
    c->frame_left = fl;
    c->frame_right = fr;
    c->frame_th = ft;
    c->frame_bottom = fb;
    c->frame_cursor_dir = -1;
    c->width = frame_w;
    c->height = frame_h;
    ewmh_set_frame_extents(d, c->win, fl, fr, ft, fb);
    beb4u_apply_border(d, &st->beb4u, c);
    if (c->bypass_compositor > 0 && st->atoms.net_wm_bypass_compositor != None) {
        unsigned long bc = (unsigned long)c->bypass_compositor;
        XChangeProperty(d, c->frame, st->atoms.net_wm_bypass_compositor, XA_CARDINAL, 32,
                        PropModeReplace, (unsigned char *)&bc, 1);
    }

    if ((map_now || was_mapped) && !client_is_hidden(c)) {
        XMapWindow(d, c->win);
        XMapWindow(d, c->frame);
        wm_client_render_titlebar(st, c);
    }
    wm_shape_sync_frame(st, c);
    return 1;
}

void wm_client_destroy_deco_frame(WmState *st, Client *c, int remap_client) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    Display *d = st->dpy;
    Window old_frame = c->frame;
    int prev_l = c->frame_left;
    int prev_r = c->frame_right;
    int prev_t = c->frame_th;
    int prev_b = c->frame_bottom;
    if (prev_l <= 0 && prev_r <= 0 && prev_t <= 0 && prev_b <= 0) {
        prev_t = BEB4U_TITLEBAR_HEIGHT;
    }

    XWindowAttributes wa;
    int client_alive = (c->win != None && XGetWindowAttributes(d, c->win, &wa));
    int was_mapped = (client_alive && wa.map_state == IsViewable);

    c->frame = None;
    c->frame_left = 0;
    c->frame_right = 0;
    c->frame_th = 0;
    c->frame_bottom = 0;
    c->frame_cursor_dir = -1;
    if (client_alive && remap_client >= 0) {
        int dw = prev_l + prev_r;
        int dh = prev_t + prev_b;
        if (c->is_maximized && !c->is_fullscreen) {
            c->saved_width = (c->saved_width > dw + 10) ? (c->saved_width - dw) : 10;
            c->saved_height = (c->saved_height > dh + 10) ? (c->saved_height - dh) : 10;
        } else if (c->mode == CLIENT_FLOATING && !c->is_fullscreen) {
            c->width = (c->width > dw + 10) ? (c->width - dw) : 10;
            c->height = (c->height > dh + 10) ? (c->height - dh) : 10;
        }
        if (was_mapped) {
            c->ignore_unmap++;
        }
        XReparentWindow(d, c->win, st->root, c->x, c->y);
        XMoveResizeWindow(d, c->win, c->x, c->y,
                          (unsigned int)(c->width > 0 ? c->width : 1),
                          (unsigned int)(c->height > 0 ? c->height : 1));
        ewmh_set_frame_extents(d, c->win, 0, 0, 0, 0);
        beb4u_apply_border(d, &st->beb4u, c);
        if (remap_client && !client_is_hidden(c)) {
            XMapWindow(d, c->win);
        }
    }
    XDestroyWindow(d, old_frame);
}

void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg,
                            const Beb4uConfig *beb4u) {
    if (!c || !cfg) return;
    if (!c->can_fullscreen) return;

    int bw = beb4u ? beb4u_effective_border_width(beb4u, c)
                   : ((!c->is_borderless && cfg->border_width > 0) ? cfg->border_width : 0);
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
            unsigned int mw = (unsigned int)((c->width > 0) ? c->width : 1);
            unsigned int mh = (unsigned int)((c->height > 0) ? c->height : 1);
            XMoveResizeWindow(dpy, target, c->x, c->y, mw, mh);
            frame_sync_inner_window(dpy, beb4u, c);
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
            unsigned int mw = (unsigned int)((c->width > 0) ? c->width : 1);
            unsigned int mh = (unsigned int)((c->height > 0) ? c->height : 1);
            XMoveResizeWindow(dpy, target, c->x, c->y, mw, mh);
            frame_sync_inner_window(dpy, beb4u, c);
        }
    }
}
