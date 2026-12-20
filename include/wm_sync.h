// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_WM_SYNC_H
#define MUZU_WM_SYNC_H

#include "wm_state.h"

#define WM_SYNC_TIMEOUT_MS 120ULL

int wm_sync_init(Display *dpy, int *out_event_base, int *out_error_base);
int wm_sync_is_timed_out(unsigned long long now_ms, unsigned long long deadline_ms);
void wm_sync_value_increment(unsigned int *hi, unsigned int *lo);
void wm_sync_client_attach(Display *dpy, Client *c, Atom atom_counter);
void wm_sync_client_send_request(Display *dpy, Client *c, Atom atom_wm_protocols,
                                 Atom atom_sync_req, Time ts,
                                 unsigned long long now_ms,
                                 unsigned long long timeout_ms);
int wm_sync_handle_alarm(WmState *st, XEvent *ev);
void wm_sync_client_detach(Display *dpy, Client *c);

#endif
