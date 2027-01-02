#include <limits.h>
#include <string.h>
#include <X11/Xutil.h>
#include "ping.h"
#include "client_props.h"

int wm_ping_client_supports(Display *dpy, Window win, Atom ping_atom) {
    if (!dpy || win == None || ping_atom == None) return 0;
    Atom *protos = NULL;
    int count = 0;
    int found = 0;
    if (XGetWMProtocols(dpy, win, &protos, &count) && protos) {
        found = client_protocols_contain(protos, count, ping_atom);
        XFree(protos);
    }
    return found;
}

unsigned long wm_ping_next_serial(unsigned int *counter) {
    if (!counter) return 0UL;
    unsigned int next = *counter + 1U;
    if (next == 0U) next = 1U;
    *counter = next;
    return (unsigned long)next;
}

int wm_ping_match_reply(const Client *c, Window reply_win, unsigned long reply_serial) {
    if (!c || c->ping_serial == 0UL || reply_serial == 0UL) return 0;
    return (c->win == reply_win && c->ping_serial == reply_serial) ? 1 : 0;
}

int wm_ping_is_timed_out(const Client *c, unsigned long long now_ms, unsigned long long timeout_ms) {
    if (!c || c->ping_serial == 0UL || now_ms < c->ping_sent_ms) return 0;
    return ((now_ms - c->ping_sent_ms) >= timeout_ms) ? 1 : 0;
}

int wm_ping_send(WmState *st, Client *c, unsigned long long now_ms) {
    if (!st || !st->dpy || !c || c->win == None) return 0;
    if (st->atoms.wm_protocols == None || st->atoms.net_wm_ping == None) return 0;
    if (c->ping_serial != 0UL) {
        return 1;
    }

    unsigned long serial = wm_ping_next_serial(&st->ping_next_serial);
    if (serial == 0UL) return 0;

    XClientMessageEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.window = c->win;
    ev.message_type = st->atoms.wm_protocols;
    ev.format = 32;
    ev.data.l[0] = (long)st->atoms.net_wm_ping;
    ev.data.l[1] = (long)serial;
    ev.data.l[2] = (long)c->win;
    ev.data.l[3] = 0;
    ev.data.l[4] = 0;

    if (!XSendEvent(st->dpy, c->win, False, NoEventMask, (XEvent *)&ev)) {
        return 0;
    }
    c->ping_serial = serial;
    c->ping_sent_ms = now_ms;
    return 1;
}

int wm_ping_handle_reply(WmState *st, const XClientMessageEvent *cm) {
    if (!st || !cm) return 0;
    if (st->atoms.wm_protocols == None || st->atoms.net_wm_ping == None) return 0;
    if (cm->format != 32 || cm->window != st->root ||
        cm->message_type != st->atoms.wm_protocols) return 0;
    if ((Atom)cm->data.l[0] != st->atoms.net_wm_ping) return 0;

    unsigned long reply_serial = ((unsigned long)cm->data.l[1]) & 0xFFFFFFFFUL;
    Window reply_win = (Window)cm->data.l[2];
    for (Client *c = st->clients; c; c = c->next) {
        if (wm_ping_match_reply(c, reply_win, reply_serial)) {
            c->ping_serial = 0UL;
            c->ping_sent_ms = 0ULL;
            c->is_hung = 0U;
            c->close_prompt_pending = 0U;
            return 1;
        }
    }
    return 0;
}

void wm_ping_check_timeouts(WmState *st, unsigned long long now_ms) {
    if (!st) return;
    for (Client *c = st->clients; c; c = c->next) {
        if (c->ping_serial != 0UL && wm_ping_is_timed_out(c, now_ms, PING_TIMEOUT_MS)) {
            c->is_hung = 1U;
            c->ping_serial = 0UL;
            c->ping_sent_ms = 0ULL;
        }
    }
}

int wm_ping_should_open_prompt(const Client *c) {
    return (c && c->is_hung && c->close_prompt_pending) ? 1 : 0;
}

int wm_ping_next_timeout_ms(const WmState *st, unsigned long long now_ms) {
    if (!st) return -1;
    int best = -1;
    for (const Client *c = st->clients; c; c = c->next) {
        if (c->ping_serial == 0UL) continue;
        unsigned long long elapsed = (now_ms >= c->ping_sent_ms) ? (now_ms - c->ping_sent_ms) : 0ULL;
        int rem = (elapsed >= PING_TIMEOUT_MS) ? 0 : (int)(PING_TIMEOUT_MS - elapsed);
        if (best < 0 || rem < best) best = rem;
    }
    return best;
}
