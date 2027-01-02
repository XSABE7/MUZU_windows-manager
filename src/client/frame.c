#include <string.h>
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include "frame.h"

#define FRAME_CTRL_MASK (ButtonPressMask | ButtonReleaseMask | EnterWindowMask | \
                         LeaveWindowMask | ExposureMask)

static Bool match_own_unmap(Display *dpy, XEvent *ev, XPointer arg) {
    (void)dpy;
    Window target = *(Window *)arg;
    return (ev->type == UnmapNotify && !ev->xunmap.send_event && ev->xunmap.window == target) ? True : False;
}

static void drain_reparent_unmaps(Display *dpy, Window win) {
    XEvent ev;
    XSync(dpy, False);
    while (XCheckIfEvent(dpy, &ev, match_own_unmap, (XPointer)&win)) {
        /* discard server-generated UnmapNotify from our own XReparentWindow */
    }
}

static Window make_child_win(Display *dpy, Window parent, unsigned int mask,
                             unsigned long bg_pixel, unsigned int cursor_shape) {
    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.background_pixel = bg_pixel;
    attrs.event_mask = mask;
    Window w = XCreateWindow(dpy, parent, 0, 0, 1, 1, 0, CopyFromParent,
                             InputOutput, CopyFromParent,
                             CWBackPixel | CWEventMask, &attrs);
    if (w != None && cursor_shape != 0) {
        Cursor cur = XCreateFontCursor(dpy, cursor_shape);
        if (cur != None) {
            XDefineCursor(dpy, w, cur);
            XFreeCursor(dpy, cur);
        }
    }
    return w;
}

void frame_compute_extents(const RrTheme *theme, int can_resize, int is_fullscreen,
                           int is_maximized, int is_decorated,
                           int *out_l, int *out_r, int *out_t, int *out_b) {
    int l = 0, r = 0, t = 0, b = 0;
    if (is_decorated && !is_fullscreen && theme) {
        int fb = (theme->fbwidth > 0) ? theme->fbwidth : 0;
        int th = (theme->title_height > 0) ? theme->title_height : 20;
        int cbx = (theme->cbwidthx > 0) ? theme->cbwidthx : 0;
        int cby = (theme->cbwidthy > 0) ? theme->cbwidthy : 0;
        int hh = (can_resize && !is_maximized && theme->handle_height > 0)
                     ? theme->handle_height
                     : 0;
        l = fb + cbx;
        r = fb + cbx;
        t = fb + th + fb + cby;
        b = (hh > 0 ? (fb + hh + fb) : fb) + cby;
    }
    if (out_l) *out_l = l;
    if (out_r) *out_r = r;
    if (out_t) *out_t = t;
    if (out_b) *out_b = b;
}

int frame_shaded_height(const RrTheme *theme) {
    if (!theme) return 0;
    int fb = (theme->fbwidth > 0) ? theme->fbwidth : 0;
    int th = (theme->title_height > 0) ? theme->title_height : 20;
    return fb + th + fb;
}

void frame_inner_to_outer(int ix, int iy, int iw, int ih, int l, int r, int t, int b,
                          int *ox, int *oy, int *ow, int *oh) {
    if (ox) *ox = ix - l;
    if (oy) *oy = iy - t;
    if (ow) *ow = iw + l + r;
    if (oh) *oh = ih + t + b;
}

void frame_outer_to_inner(int ox, int oy, int ow, int oh, int l, int r, int t, int b,
                          int *ix, int *iy, int *iw, int *ih) {
    int w = ow - l - r;
    int h = oh - t - b;
    if (ix) *ix = ox + l;
    if (iy) *iy = oy + t;
    if (iw) *iw = (w > 1) ? w : 1;
    if (ih) *ih = (h > 1) ? h : 1;
}

int frame_hit_button(const Client *c, Window w) {
    if (!c || w == None) return FRAME_BTN_NONE;
    if (w == c->btn_desk) return FRAME_BTN_DESK;
    if (w == c->btn_shade) return FRAME_BTN_SHADE;
    if (w == c->btn_iconify) return FRAME_BTN_ICONIFY;
    if (w == c->btn_max) return FRAME_BTN_MAX;
    if (w == c->btn_close) return FRAME_BTN_CLOSE;
    return FRAME_BTN_NONE;
}

int frame_hit_resize_dir(const Client *c, Window w, int rx, int ry) {
    if (!c || !c->can_resize || c->is_shaded || w == None) return -1;
    if (w == c->left_grip) return WM_MOVERESIZE_SIZE_BOTTOMLEFT;
    if (w == c->right_grip) return WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
    if (w == c->handle) return WM_MOVERESIZE_SIZE_BOTTOM;
    if (w == c->frame) {
        int lx = rx - c->x;
        int ly = ry - c->y;
        int edge = (c->frame_l > 4) ? c->frame_l : 4;
        int near_l = (lx < edge);
        int near_r = (lx >= c->width - edge);
        int near_t = (ly < edge);
        int near_b = (ly >= c->height - edge);
        if (near_t && near_l) return WM_MOVERESIZE_SIZE_TOPLEFT;
        if (near_t && near_r) return WM_MOVERESIZE_SIZE_TOPRIGHT;
        if (near_b && near_l) return WM_MOVERESIZE_SIZE_BOTTOMLEFT;
        if (near_b && near_r) return WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
        if (near_l) return WM_MOVERESIZE_SIZE_LEFT;
        if (near_r) return WM_MOVERESIZE_SIZE_RIGHT;
        if (near_t) return WM_MOVERESIZE_SIZE_TOP;
        if (near_b) return WM_MOVERESIZE_SIZE_BOTTOM;
    }
    return -1;
}

static void place_btn(Display *dpy, Window w, int x, int y, int size, int show) {
    if (w == None) return;
    if (show && size > 0) {
        XMoveResizeWindow(dpy, w, x, y, (unsigned int)size, (unsigned int)size);
        XMapWindow(dpy, w);
    } else {
        XUnmapWindow(dpy, w);
    }
}

void frame_layout_subwindows(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    Display *d = st->dpy;

    int l = 0, r = 0, t = 0, b = 0;
    frame_compute_extents(st->ob_theme, (int)c->can_resize, (int)c->is_fullscreen,
                          (int)c->is_maximized, 1, &l, &r, &t, &b);
    c->frame_l = l;
    c->frame_r = r;
    c->frame_t = t;
    c->frame_b = b;

    int shaded = (c->is_shaded && !c->is_fullscreen && st->ob_theme != NULL);
    int ow = (c->width > 1) ? c->width : 1;
    int oh = (c->height > 1) ? c->height : 1;
    int iw = 1, ih = 1;
    frame_outer_to_inner(c->x, c->y, ow, oh, l, r, t, b, NULL, NULL, &iw, &ih);

    if (shaded) {
        int sh = frame_shaded_height(st->ob_theme);
        if (sh > 0) XResizeWindow(d, c->frame, (unsigned int)ow, (unsigned int)sh);
        /* Unmap plate only — never call XUnmapWindow(c->win) so client stays managed. */
        XUnmapWindow(d, c->plate);
    } else {
        XResizeWindow(d, c->frame, (unsigned int)ow, (unsigned int)oh);
        XMoveResizeWindow(d, c->plate, l, t, (unsigned int)iw, (unsigned int)ih);
        XMoveResizeWindow(d, c->win, 0, 0, (unsigned int)iw, (unsigned int)ih);
        XMapWindow(d, c->plate);
    }

    if (c->is_fullscreen || !st->ob_theme) {
        XUnmapWindow(d, c->title_win);
        if (c->title_sep != None) XUnmapWindow(d, c->title_sep);
        if (c->cb_top != None) XUnmapWindow(d, c->cb_top);
        if (c->cb_bottom != None) XUnmapWindow(d, c->cb_bottom);
        if (c->cb_left != None) XUnmapWindow(d, c->cb_left);
        if (c->cb_right != None) XUnmapWindow(d, c->cb_right);
        XUnmapWindow(d, c->handle);
        XUnmapWindow(d, c->left_grip);
        XUnmapWindow(d, c->right_grip);
        return;
    }

    const RrTheme *th_obj = st->ob_theme;
    int fb = (th_obj->fbwidth > 0) ? th_obj->fbwidth : 0;
    int th = (th_obj->title_height > 0) ? th_obj->title_height : 20;
    int cbx = (th_obj->cbwidthx > 0) ? th_obj->cbwidthx : 0;
    int cby = (th_obj->cbwidthy > 0) ? th_obj->cbwidthy : 0;
    int tw = ow - 2 * fb;
    if (tw < 1) tw = 1;
    XMoveResizeWindow(d, c->title_win, fb, fb, (unsigned int)tw, (unsigned int)th);
    XMapWindow(d, c->title_win);

    if (c->title_sep != None) {
        if (fb > 0) {
            XMoveResizeWindow(d, c->title_sep, fb, fb + th, (unsigned int)tw, (unsigned int)fb);
            XMapWindow(d, c->title_sep);
        } else {
            XUnmapWindow(d, c->title_sep);
        }
    }

    int pad_y0 = fb + th + fb;
    int pad_h_total = ih + 2 * cby;
    if (shaded) {
        if (c->cb_top != None) XUnmapWindow(d, c->cb_top);
        if (c->cb_bottom != None) XUnmapWindow(d, c->cb_bottom);
        if (c->cb_left != None) XUnmapWindow(d, c->cb_left);
        if (c->cb_right != None) XUnmapWindow(d, c->cb_right);
    } else {
        if (c->cb_top != None) {
            if (cby > 0) {
                XMoveResizeWindow(d, c->cb_top, fb, pad_y0, (unsigned int)tw, (unsigned int)cby);
                XMapWindow(d, c->cb_top);
            } else {
                XUnmapWindow(d, c->cb_top);
            }
        }
        if (c->cb_bottom != None) {
            if (cby > 0) {
                XMoveResizeWindow(d, c->cb_bottom, fb, pad_y0 + cby + ih, (unsigned int)tw, (unsigned int)cby);
                XMapWindow(d, c->cb_bottom);
            } else {
                XUnmapWindow(d, c->cb_bottom);
            }
        }
        if (c->cb_left != None) {
            if (cbx > 0 && pad_h_total > 0) {
                XMoveResizeWindow(d, c->cb_left, fb, pad_y0, (unsigned int)cbx, (unsigned int)pad_h_total);
                XMapWindow(d, c->cb_left);
            } else {
                XUnmapWindow(d, c->cb_left);
            }
        }
        if (c->cb_right != None) {
            if (cbx > 0 && pad_h_total > 0) {
                XMoveResizeWindow(d, c->cb_right, fb + cbx + iw, pad_y0, (unsigned int)cbx, (unsigned int)pad_h_total);
                XMapWindow(d, c->cb_right);
            } else {
                XUnmapWindow(d, c->cb_right);
            }
        }
    }

    int pad_x = (th_obj->paddingx >= 0) ? th_obj->paddingx : 2;
    int btn_size = (th_obj->button_size > 0 && th_obj->button_size <= th)
                       ? th_obj->button_size
                       : (th > 4 ? th - 4 : th);
    int btn_y = (th - btn_size) / 2;
    int btn_gap = (pad_x > 1) ? pad_x : 2;

    const char *layout = (st->title_layout[0] != '\0') ? st->title_layout : "NLIMC";
    int saw_label = 0;
    int lx = pad_x + 1;
    int rx = tw - pad_x - 1;
    int show_n = 0, show_d = 0, show_s = 0, show_i = 0, show_m = 0, show_c = 0;
    int len = (int)strlen(layout);

    /* Pack items before 'L' left-to-right */
    for (int idx = 0; idx < len; idx++) {
        char ch = layout[idx];
        if (ch == 'L') { saw_label = 1; break; }
        Window bw = None;
        if (ch == 'N') { bw = c->icon; show_n = 1; }
        else if (ch == 'D') { bw = c->btn_desk; show_d = 1; }
        else if (ch == 'S') { bw = c->btn_shade; show_s = 1; }
        else if (ch == 'I') { bw = c->btn_iconify; show_i = 1; }
        else if (ch == 'M') { bw = c->btn_max; show_m = 1; }
        else if (ch == 'C') { bw = c->btn_close; show_c = 1; }
        if (bw != None) {
            place_btn(d, bw, lx, btn_y, btn_size, 1);
            lx += btn_size + btn_gap;
        }
    }
    /* Pack items after 'L' right-to-left */
    if (saw_label) {
        for (int idx = len - 1; idx >= 0; idx--) {
            char ch = layout[idx];
            if (ch == 'L') break;
            Window bw = None;
            if (ch == 'N') { bw = c->icon; show_n = 1; }
            else if (ch == 'D') { bw = c->btn_desk; show_d = 1; }
            else if (ch == 'S') { bw = c->btn_shade; show_s = 1; }
            else if (ch == 'I') { bw = c->btn_iconify; show_i = 1; }
            else if (ch == 'M') { bw = c->btn_max; show_m = 1; }
            else if (ch == 'C') { bw = c->btn_close; show_c = 1; }
            if (bw != None) {
                rx -= btn_size;
                place_btn(d, bw, rx, btn_y, btn_size, 1);
                rx -= btn_gap;
            }
        }
    }
    if (!show_n) place_btn(d, c->icon, 0, 0, 0, 0);
    if (!show_d) place_btn(d, c->btn_desk, 0, 0, 0, 0);
    if (!show_s) place_btn(d, c->btn_shade, 0, 0, 0, 0);
    if (!show_i) place_btn(d, c->btn_iconify, 0, 0, 0, 0);
    if (!show_m) place_btn(d, c->btn_max, 0, 0, 0, 0);
    if (!show_c) place_btn(d, c->btn_close, 0, 0, 0, 0);

    int lw = rx - lx;
    if (lw < 1) lw = 1;
    if (saw_label) {
        XMoveResizeWindow(d, c->label, lx, 0, (unsigned int)lw, (unsigned int)th);
        XMapWindow(d, c->label);
    } else {
        XUnmapWindow(d, c->label);
    }

    int hh = (!shaded && c->can_resize && !c->is_maximized && th_obj->handle_height > 0)
                 ? th_obj->handle_height
                 : 0;
    if (hh > 0) {
        int hy = oh - fb - hh;
        int gw = (th_obj->grip_width > 0) ? th_obj->grip_width : 20;
        if (2 * gw > tw) gw = tw / 2;
        int hw = tw - 2 * gw;
        if (hw < 1) hw = 1;
        XMoveResizeWindow(d, c->left_grip, fb, hy, (unsigned int)(gw > 0 ? gw : 1), (unsigned int)hh);
        XMoveResizeWindow(d, c->handle, fb + gw, hy, (unsigned int)hw, (unsigned int)hh);
        XMoveResizeWindow(d, c->right_grip, fb + gw + hw, hy, (unsigned int)(gw > 0 ? gw : 1), (unsigned int)hh);
        XMapWindow(d, c->left_grip);
        XMapWindow(d, c->handle);
        XMapWindow(d, c->right_grip);
    } else {
        XUnmapWindow(d, c->left_grip);
        XUnmapWindow(d, c->handle);
        XUnmapWindow(d, c->right_grip);
    }
}

void frame_create(WmState *st, Client *c) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->win == None || c->frame != None) return;
    Display *d = st->dpy;
    int screen = st->screen;
    unsigned long border_px = st->ob_theme->frame_focused_border_color
                                  ? RrColorPixel(st->ob_theme->frame_focused_border_color)
                                  : BlackPixel(d, screen);
    unsigned long bg_px = st->ob_theme->cb_focused_color
                              ? RrColorPixel(st->ob_theme->cb_focused_color)
                              : WhitePixel(d, screen);

    XWindowAttributes wa;
    memset(&wa, 0, sizeof(wa));
    if (!XGetWindowAttributes(d, c->win, &wa)) return;

    int l = 0, r = 0, t = 0, b = 0;
    frame_compute_extents(st->ob_theme, (int)c->can_resize, (int)c->is_fullscreen,
                          (int)c->is_maximized, 1, &l, &r, &t, &b);
    c->frame_l = l;
    c->frame_r = r;
    c->frame_t = t;
    c->frame_b = b;

    int ow = (c->width > 1) ? c->width : 1;
    int oh = (c->height > 1) ? c->height : 1;

    XSetWindowAttributes fattrs;
    memset(&fattrs, 0, sizeof(fattrs));
    fattrs.background_pixel = border_px;
    fattrs.override_redirect = False;
    fattrs.event_mask = SubstructureRedirectMask | SubstructureNotifyMask |
                        ButtonPressMask | ButtonReleaseMask |
                        EnterWindowMask | LeaveWindowMask | ExposureMask;
    c->frame = XCreateWindow(d, st->root, c->x, c->y, (unsigned int)ow, (unsigned int)oh, 0,
                             DefaultDepth(d, screen), InputOutput, DefaultVisual(d, screen),
                             CWBackPixel | CWOverrideRedirect | CWEventMask, &fattrs);
    if (c->frame == None) return;

    int iw = 1, ih = 1;
    frame_outer_to_inner(c->x, c->y, ow, oh, l, r, t, b, NULL, NULL, &iw, &ih);

    XSetWindowAttributes pattrs;
    memset(&pattrs, 0, sizeof(pattrs));
    pattrs.background_pixel = bg_px;
    pattrs.border_pixel = border_px;
    pattrs.event_mask = SubstructureRedirectMask | SubstructureNotifyMask;
    if (wa.depth == DefaultDepth(d, screen)) {
        c->plate = XCreateWindow(d, c->frame, l, t, (unsigned int)iw, (unsigned int)ih, 0,
                                 DefaultDepth(d, screen), InputOutput, DefaultVisual(d, screen),
                                 CWBackPixel | CWBorderPixel | CWEventMask, &pattrs);
    } else {
        pattrs.colormap = wa.colormap;
        c->plate = XCreateWindow(d, c->frame, l, t, (unsigned int)iw, (unsigned int)ih, 0,
                                 wa.depth, InputOutput, wa.visual,
                                 CWBackPixel | CWBorderPixel | CWColormap | CWEventMask, &pattrs);
    }

    c->title_win = make_child_win(d, c->frame, FRAME_CTRL_MASK, bg_px, 0);
    c->label = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->icon = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->btn_desk = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->btn_shade = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->btn_iconify = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->btn_max = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->btn_close = make_child_win(d, c->title_win, FRAME_CTRL_MASK, bg_px, 0);
    c->title_sep = make_child_win(d, c->frame, ExposureMask, border_px, 0);
    c->cb_top = make_child_win(d, c->frame, ExposureMask, bg_px, 0);
    c->cb_bottom = make_child_win(d, c->frame, ExposureMask, bg_px, 0);
    c->cb_left = make_child_win(d, c->frame, ExposureMask, bg_px, 0);
    c->cb_right = make_child_win(d, c->frame, ExposureMask, bg_px, 0);
    c->handle = make_child_win(d, c->frame, FRAME_CTRL_MASK, border_px, XC_bottom_side);
    c->left_grip = make_child_win(d, c->frame, FRAME_CTRL_MASK, border_px, XC_bottom_left_corner);
    c->right_grip = make_child_win(d, c->frame, FRAME_CTRL_MASK, border_px, XC_bottom_right_corner);

    XSetWindowBorderWidth(d, c->win, 0);
    XAddToSaveSet(d, c->win);
    XReparentWindow(d, c->win, c->plate, 0, 0);
    if (wa.map_state != IsUnmapped) {
        drain_reparent_unmaps(d, c->win);
    }
    frame_layout_subwindows(st, c);
    if (!c->is_shaded || c->is_fullscreen) {
        XMapWindow(d, c->plate);
    }
}

void frame_destroy(WmState *st, Client *c, int remap_client) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    Display *d = st->dpy;
    int ix = c->x + c->frame_l;
    int iy = c->y + c->frame_t;

    if (c->win != None) {
        XWindowAttributes wa;
        int was_mapped = (XGetWindowAttributes(d, c->win, &wa) && wa.map_state != IsUnmapped);
        XReparentWindow(d, c->win, st->root, ix, iy);
        if (was_mapped) {
            drain_reparent_unmaps(d, c->win);
        }
        if (remap_client) {
            XMapWindow(d, c->win);
        }
    }
    XDestroyWindow(d, c->frame);
    c->frame = None;
    c->plate = None;
    c->title_win = None;
    c->label = None;
    c->icon = None;
    c->btn_desk = None;
    c->btn_shade = None;
    c->btn_iconify = None;
    c->btn_max = None;
    c->btn_close = None;
    c->title_sep = None;
    c->cb_top = None;
    c->cb_bottom = None;
    c->cb_left = None;
    c->cb_right = None;
    c->handle = None;
    c->left_grip = None;
    c->right_grip = None;
    c->frame_l = c->frame_r = c->frame_t = c->frame_b = 0;
    c->hover_btn = FRAME_BTN_NONE;
    c->pressed_btn = FRAME_BTN_NONE;
}

void frame_set_fullscreen(WmState *st, Client *c, int fullscreen) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    c->is_fullscreen = fullscreen ? 1U : 0U;
    frame_layout_subwindows(st, c);
}

void wm_client_sync_geometry(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    unsigned int w = (unsigned int)((c->width > 0) ? c->width : 1);
    unsigned int h = (unsigned int)((c->height > 0) ? c->height : 1);
    if (c->frame != None && c->is_shaded && !c->is_fullscreen && st->ob_theme) {
        int sh = frame_shaded_height(st->ob_theme);
        if (sh > 0) h = (unsigned int)sh;
    }
    Window outer = client_outer_win(c);
    XMoveResizeWindow(st->dpy, outer, c->x, c->y, w, h);
    if (c->frame != None) {
        frame_layout_subwindows(st, c);
    }
}

void wm_send_synthetic_configure_notify(WmState *st, const Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    int ix = c->x, iy = c->y, iw = c->width, ih = c->height;
    if (c->frame != None) {
        frame_outer_to_inner(c->x, c->y, c->width, c->height,
                             c->frame_l, c->frame_r, c->frame_t, c->frame_b,
                             &ix, &iy, &iw, &ih);
    }
    XEvent ce;
    memset(&ce, 0, sizeof(ce));
    ce.type = ConfigureNotify;
    ce.xconfigure.display = st->dpy;
    ce.xconfigure.event = c->win;
    ce.xconfigure.window = c->win;
    ce.xconfigure.x = ix;
    ce.xconfigure.y = iy;
    ce.xconfigure.width = (iw > 0) ? iw : 1;
    ce.xconfigure.height = (ih > 0) ? ih : 1;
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
        XMoveResizeWindow(dpy, client_outer_win(c), c->x, c->y, mw, mh);
    }
}
