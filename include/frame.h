#ifndef MUZU_FRAME_H
#define MUZU_FRAME_H

#include "wm_state.h"

void wm_client_sync_geometry(WmState *st, Client *c);
void wm_send_synthetic_configure_notify(WmState *st, const Client *c);
void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg);

#endif
