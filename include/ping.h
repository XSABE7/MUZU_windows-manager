#ifndef MUZU_PING_H
#define MUZU_PING_H

#include <X11/Xlib.h>
#include "wm_state.h"

#define PING_TIMEOUT_MS 3000ULL

unsigned long wm_ping_next_serial(unsigned int *counter);
int wm_ping_match_reply(const Client *c, Window reply_win, unsigned long reply_serial);
int wm_ping_is_timed_out(const Client *c, unsigned long long now_ms, unsigned long long timeout_ms);
int wm_ping_client_supports(Display *dpy, Window win, Atom ping_atom);
int wm_ping_send(WmState *st, Client *c, unsigned long long now_ms);
int wm_ping_handle_reply(WmState *st, const XClientMessageEvent *cm);
void wm_ping_check_timeouts(WmState *st, unsigned long long now_ms);
int wm_ping_should_open_prompt(const Client *c);
int wm_ping_next_timeout_ms(const WmState *st, unsigned long long now_ms);

#endif /* MUZU_PING_H */
