// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <string.h>
#include <X11/Xlib.h>
#include <X11/extensions/shape.h>
#include "shape.h"

#define SHAPE_MAX_FRAME_W 16384
#define SHAPE_MAX_TITLEBAR_H 256

_Static_assert(sizeof(XShapeEvent) <= sizeof(XEvent),
               "XShapeEvent must fit inside XEvent");

int wm_shape_init(Display *dpy, int *out_event_base, int *out_error_base) {
    if (out_event_base) *out_event_base = 0;
    if (out_error_base) *out_error_base = 0;
    if (!dpy) return 0;

    int ev_base = 0;
    int err_base = 0;
    if (!XShapeQueryExtension(dpy, &ev_base, &err_base)) {
        return 0;
    }

    if (out_event_base) *out_event_base = ev_base;
    if (out_error_base) *out_error_base = err_base;
    return 1;
}

void wm_shape_select_input(Display *dpy, int has_xshape, Window win) {
    if (!dpy || !has_xshape || win == None) return;
    XShapeSelectInput(dpy, win, ShapeNotifyMask);
}

int wm_shape_titlebar_rect(int frame_w, int frame_th, ShapeRect *out) {
    if (!out || frame_w <= 0 || frame_th <= 0) return 0;
    if (frame_w > SHAPE_MAX_FRAME_W) frame_w = SHAPE_MAX_FRAME_W;
    if (frame_th > SHAPE_MAX_TITLEBAR_H) frame_th = SHAPE_MAX_TITLEBAR_H;
    out->x = 0;
    out->y = 0;
    out->width = frame_w;
    out->height = frame_th;
    return 1;
}

void wm_shape_sync_frame(WmState *st, const Client *c) {
    if (!st || !st->dpy || !st->has_xshape || !c || c->frame == None || c->win == None) {
        return;
    }

    if (c->is_fullscreen) {
        XShapeCombineMask(st->dpy, c->frame, ShapeBounding, 0, 0, None, ShapeSet);
        return;
    }

    int bounding_shaped = 0;
    int x_bounding = 0, y_bounding = 0;
    unsigned int w_bounding = 0, h_bounding = 0;
    int clip_shaped = 0;
    int x_clip = 0, y_clip = 0;
    unsigned int w_clip = 0, h_clip = 0;
    if (!XShapeQueryExtents(st->dpy, c->win,
                            &bounding_shaped, &x_bounding, &y_bounding,
                            &w_bounding, &h_bounding,
                            &clip_shaped, &x_clip, &y_clip,
                            &w_clip, &h_clip)) {
        return;
    }

    if (bounding_shaped) {
        XShapeCombineShape(st->dpy, c->frame, ShapeBounding,
                           c->frame_left, c->frame_th,
                           c->win, ShapeBounding, ShapeSet);
        ShapeRect tb;
        if (wm_shape_titlebar_rect(c->width, c->frame_th, &tb)) {
            XRectangle rect;
            rect.x = (short)tb.x;
            rect.y = (short)tb.y;
            rect.width = (unsigned short)tb.width;
            rect.height = (unsigned short)tb.height;
            XShapeCombineRectangles(st->dpy, c->frame, ShapeBounding,
                                    0, 0, &rect, 1, ShapeUnion, Unsorted);
        }
    } else {
        XShapeCombineMask(st->dpy, c->frame, ShapeBounding, 0, 0, None, ShapeSet);
    }
}

void wm_shape_handle_event(WmState *st, XEvent *ev) {
    if (!st || !ev || !st->has_xshape) return;
    if (ev->type != st->xshape_event_base + ShapeNotify) return;

    XShapeEvent se;
    memcpy(&se, ev, sizeof(se));
    if (se.kind != ShapeBounding) return;

    Client *c = client_find(st->clients, se.window);
    if (c) {
        wm_shape_sync_frame(st, c);
    }
}
// 102 line of code and it good
