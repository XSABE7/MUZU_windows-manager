#ifndef MUZU_COLORMAP_H
#define MUZU_COLORMAP_H

#include <X11/Xlib.h>
#include "wm_state.h"

#define MAX_COLORMAP_WINDOWS 64

int colormap_dedup_windows(Window client_win, const Window *raw, int raw_count,
                           Window *out, int max_out);
void wm_colormap_read_client(WmState *st, Client *c);
void wm_colormap_free_client(Client *c);
void wm_colormap_install_for_client(WmState *st, const Client *c);
void wm_colormap_handle_notify(WmState *st, const XColormapEvent *ev);

#endif /* MUZU_COLORMAP_H */
