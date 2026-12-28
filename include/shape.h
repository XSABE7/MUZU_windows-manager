// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_SHAPE_H
#define MUZU_SHAPE_H

#include "wm_state.h"

typedef struct {
    int x;
    int y;
    int width;
    int height;
} ShapeRect;

int wm_shape_init(Display *dpy, int *out_event_base, int *out_error_base);
void wm_shape_select_input(Display *dpy, int has_xshape, Window win);
int wm_shape_titlebar_rect(int frame_w, int frame_th, ShapeRect *out);
void wm_shape_sync_frame(WmState *st, const Client *c);
void wm_shape_handle_event(WmState *st, XEvent *ev);

#endif
