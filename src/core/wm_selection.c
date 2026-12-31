#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <X11/Xatom.h>
#include "wm_selection.h"

static unsigned long long sel_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL +
           (unsigned long long)(ts.tv_nsec / 1000000L);
}

int wm_selection_format_atom_name(int screen, char *out, size_t out_size) {
    if (screen < 0 || !out || out_size == 0) return 0;
    int n = snprintf(out, out_size, "WM_S%d", screen);
    if (n <= 0 || (size_t)n >= out_size) return 0;
    return 1;
}

int wm_selection_should_replace(Window existing_owner, int replace_flag) {
    if (existing_owner == None) return 1;
    return replace_flag ? 2 : 0;
}

Time wm_selection_acquire_timestamp(Display *dpy, Window owner, Atom prop) {
    if (!dpy || owner == None || prop == None) return CurrentTime;
    XSelectInput(dpy, owner, PropertyChangeMask);
    XChangeProperty(dpy, owner, prop, XA_STRING, 8, PropModeAppend,
                    (const unsigned char *)"", 0);
    XFlush(dpy);
    XEvent ev;
    int fd = ConnectionNumber(dpy);
    unsigned long long deadline = sel_monotonic_ms() + 1000ULL;
    for (;;) {
        if (XCheckTypedWindowEvent(dpy, owner, PropertyNotify, &ev)) {
            return ev.xproperty.time;
        }
        unsigned long long now = sel_monotonic_ms();
        if (now >= deadline) return CurrentTime;
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        int rem = (int)(deadline - now);
        int pr = poll(&pfd, 1, rem);
        if (pr < 0 && errno != EINTR) return CurrentTime;
    }
}

int wm_selection_acquire_ex(Display *dpy, Window root, Window owner, Atom wm_sn_atom,
                            int replace_flag, unsigned long long timeout_ms, Time *out_ts) {
    if (!dpy || root == None || owner == None || wm_sn_atom == None) return -1;

    Window old_owner = XGetSelectionOwner(dpy, wm_sn_atom);
    int decision = wm_selection_should_replace(old_owner, replace_flag);
    if (decision == 0) {
        return -1;
    }

    if (decision == 2) {
        XSelectInput(dpy, old_owner, StructureNotifyMask);
    }

    Time ts = wm_selection_acquire_timestamp(dpy, owner, wm_sn_atom);
    XSetSelectionOwner(dpy, wm_sn_atom, owner, ts);
    XSync(dpy, False);
    if (XGetSelectionOwner(dpy, wm_sn_atom) != owner) {
        return -1;
    }

    if (decision == 2 && old_owner != owner) {
        unsigned long long deadline = sel_monotonic_ms() + timeout_ms;
        int fd = ConnectionNumber(dpy);
        XEvent ev;
        int destroyed = 0;
        for (;;) {
            if (XCheckTypedWindowEvent(dpy, old_owner, DestroyNotify, &ev)) {
                destroyed = 1;
                break;
            }
            XWindowAttributes wa;
            if (!XGetWindowAttributes(dpy, old_owner, &wa)) {
                destroyed = 1;
                break;
            }
            unsigned long long now = sel_monotonic_ms();
            if (now >= deadline) break;
            struct pollfd pfd;
            pfd.fd = fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            int rem = (int)(deadline - now);
            if (rem > 100) rem = 100;
            int pr = poll(&pfd, 1, rem);
            if (pr < 0 && errno != EINTR) break;
        }
        if (!destroyed) {
            XSetSelectionOwner(dpy, wm_sn_atom, None, ts);
            XFlush(dpy);
            return -1;
        }
    }

    if (out_ts) *out_ts = ts;
    return 0;
}

int wm_selection_acquire(Display *dpy, Window root, Window owner, Atom wm_sn_atom,
                         int replace_flag, unsigned long long timeout_ms) {
    return wm_selection_acquire_ex(dpy, root, owner, wm_sn_atom, replace_flag, timeout_ms, NULL);
}

void wm_selection_broadcast_manager(Display *dpy, Window root, Window owner,
                                    Atom wm_sn_atom, Time ts) {
    if (!dpy || root == None || owner == None || wm_sn_atom == None) return;
    static Display *s_mgr_dpy = NULL;
    static Atom s_manager = None;
    if (s_mgr_dpy != dpy) {
        s_mgr_dpy = dpy;
        s_manager = XInternAtom(dpy, "MANAGER", False);
    }
    Atom manager = s_manager;
    XClientMessageEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.window = root;
    ev.message_type = manager;
    ev.format = 32;
    ev.data.l[0] = (long)ts;
    ev.data.l[1] = (long)wm_sn_atom;
    ev.data.l[2] = (long)owner;
    ev.data.l[3] = 0;
    ev.data.l[4] = 0;
    XSendEvent(dpy, root, False, StructureNotifyMask, (XEvent *)&ev);
    XFlush(dpy);
}
