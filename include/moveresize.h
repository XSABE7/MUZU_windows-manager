// this for MUZU made in 2026-12-22 by peachyx86SABE7
// Direct Xlib port of window move logic from xfwm4/src/moveresize.c

#ifndef MUZU_MOVERESIZE_H
#define MUZU_MOVERESIZE_H

#include <X11/Xlib.h>
#include "wm_state.h"

static inline int muzu_move_should_snap(const Client *c) {
    if (!c) return 0;
    if (c->mode == CLIENT_FLOATING) return 0;
    return c->can_fullscreen ? 1 : 0;
}

int muzu_client_move(WmState *st, Client *c, XEvent *start_ev);

#endif
