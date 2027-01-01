#ifndef MUZU_FRAMERENDER_H
#define MUZU_FRAMERENDER_H

#include <cairo/cairo.h>
#include "wm_state.h"

int frame_icon_rgba_from_cairo(cairo_surface_t *surf, RrPixel32 **out_data, int *out_w, int *out_h);
void frame_render(WmState *st, Client *c);
void frame_render_title(WmState *st, Client *c);
void frame_render_button(WmState *st, Client *c, int btn);

#endif
