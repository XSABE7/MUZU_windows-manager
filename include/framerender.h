#ifndef MUZU_FRAMERENDER_H
#define MUZU_FRAMERENDER_H

#include "wm_state.h"

void frame_render(WmState *st, Client *c);
void frame_render_title(WmState *st, Client *c);
void frame_render_button(WmState *st, Client *c, int btn);

#endif
