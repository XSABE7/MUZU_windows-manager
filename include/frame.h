// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_FRAME_H
#define MUZU_FRAME_H

#include "wm_state.h"
#include "beb4u.h"

void wm_apply_client_border(WmState *st, const Client *c, int bw);
void wm_client_sync_geometry(WmState *st, Client *c);
void wm_send_synthetic_configure_notify(WmState *st, const Client *c);
void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg);

#endif
