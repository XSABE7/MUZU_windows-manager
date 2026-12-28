// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_EVENTS_INTERNAL_H
#define MUZU_EVENTS_INTERNAL_H

#include <X11/Xlib.h>
#include "events.h"
#include "wm_state.h"

unsigned long long ev_monotonic_ms(void);
int ev_clamp_int_range(long v, int lo, int hi);
void ev_get_client_frame_extents_cached(const WmState *st, const Client *c,
                                        int *out_l, int *out_r, int *out_t, int *out_b);
void ev_compute_client_size_limits_and_workarea(WmState *st, const Client *c,
                                                int *out_wx, int *out_wy,
                                                int *out_ww, int *out_wh,
                                                SizeLimits *out);
void ev_dispatch_shortcut_action(WmState *st, ShortcutActionType type,
                                 int target_ws, const char *exec_cmd,
                                 Client *focused, int alttab_reverse);

void ev_handle_key_press(WmState *st, XEvent *ev);
void ev_handle_key_release(WmState *st, XEvent *ev);
void ev_handle_property_notify(WmState *st, XEvent *ev);
void ev_handle_button_press(WmState *st, XEvent *ev);
void ev_handle_leave_notify(WmState *st, XEvent *ev);
void ev_handle_enter_notify(WmState *st, XEvent *ev);
void ev_handle_motion_notify(WmState *st, XEvent *ev);
void ev_handle_button_release(WmState *st, XEvent *ev);
void ev_handle_client_message(WmState *st, XEvent *ev);

#endif /* MUZU_EVENTS_INTERNAL_H */
