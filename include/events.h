// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_EVENTS_H
#define MUZU_EVENTS_H

#include "wm_state.h"

void wm_handle_event(WmState *st, XEvent *ev);
int wm_next_reload_timeout_ms(const WmState *st);
void wm_flush_pending_reloads(WmState *st);
Client *wm_find_focused_client(const WmState *st);
void ev_dispatch_shortcut_action(WmState *st, ShortcutActionType type,
                                 int target_ws, const char *exec_cmd,
                                 Client *focused, int alttab_reverse);

#endif
