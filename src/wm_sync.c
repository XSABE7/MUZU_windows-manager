// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <limits.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/extensions/sync.h>
#include "wm_sync.h"

_Static_assert(sizeof(XSyncAlarmNotifyEvent) <= sizeof(XEvent),
               "XSyncAlarmNotifyEvent must fit inside XEvent");

static int sync_val_ge(unsigned int a_hi, unsigned int a_lo,
                       unsigned int b_hi, unsigned int b_lo) {
    return (a_hi > b_hi) || (a_hi == b_hi && a_lo >= b_lo);
}

int wm_sync_init(Display *dpy, int *out_event_base, int *out_error_base) {
    if (out_event_base) *out_event_base = 0;
    if (out_error_base) *out_error_base = 0;
    if (!dpy) return 0;

    int ev_base = 0;
    int err_base = 0;
    if (!XSyncQueryExtension(dpy, &ev_base, &err_base)) {
        return 0;
    }

    int major = 0;
    int minor = 0;
    if (!XSyncInitialize(dpy, &major, &minor)) {
        return 0;
    }

    if (out_event_base) *out_event_base = ev_base;
    if (out_error_base) *out_error_base = err_base;
    return 1;
}

int wm_sync_is_timed_out(unsigned long long now_ms, unsigned long long deadline_ms) {
    if (deadline_ms == 0ULL) return 0;
    return (now_ms >= deadline_ms) ? 1 : 0;
}

void wm_sync_value_increment(unsigned int *hi, unsigned int *lo) {
    if (!hi || !lo) return;
    (*lo)++;
    if (*lo == 0U) {
        (*hi)++;
    }
    if (*hi == 0U && *lo == 0U) {
        *lo = 1U;
    }
}

void wm_sync_client_attach(Display *dpy, Client *c, Atom atom_counter) {
    if (!dpy || !c || c->win == None || atom_counter == None) return;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0;
    unsigned long bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, c->win, atom_counter, 0, 1, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) != Success || !prop) {
        return;
    }

    XSyncCounter counter = None;
    if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 1) {
        counter = (XSyncCounter)((unsigned long *)prop)[0];
    }
    XFree(prop);

    if (counter == None) {
        wm_sync_client_detach(dpy, c);
        return;
    }
    if (c->sync_counter == (unsigned long)counter && c->sync_alarm != None) {
        return;
    }

    wm_sync_client_detach(dpy, c);

    XSyncValue init_val;
    XSyncIntToValue(&init_val, 0);
    if (!XSyncQueryCounter(dpy, counter, &init_val)) {
        return;
    }

    unsigned int start_hi = 0U;
    unsigned int start_lo = 0U;
    if (!XSyncValueIsNegative(init_val)) {
        start_hi = (unsigned int)XSyncValueHigh32(init_val);
        start_lo = (unsigned int)XSyncValueLow32(init_val);
        if (start_hi >= 0x7FFFFFFFU) {
            return;
        }
    }

    XSyncAlarmAttributes attr;
    memset(&attr, 0, sizeof(attr));
    attr.trigger.counter = counter;
    attr.trigger.value_type = XSyncAbsolute;
    attr.trigger.test_type = XSyncPositiveComparison;
    XSyncIntsToValue(&attr.trigger.wait_value, start_lo, (int)start_hi);
    XSyncIntToValue(&attr.delta, 0);
    attr.events = False;

    unsigned long mask = XSyncCACounter | XSyncCAValueType | XSyncCAValue |
                         XSyncCATestType | XSyncCADelta | XSyncCAEvents;
    XSyncAlarm alarm = XSyncCreateAlarm(dpy, mask, &attr);
    if (alarm == None) {
        return;
    }

    c->sync_counter = (unsigned long)counter;
    c->sync_alarm = (unsigned long)alarm;
    c->sync_val_hi = start_hi;
    c->sync_val_lo = start_lo;
    c->sync_pending = 0;
    c->sync_deadline_ms = 0ULL;
}

void wm_sync_client_send_request(Display *dpy, Client *c, Atom atom_wm_protocols,
                                 Atom atom_sync_req, Time ts,
                                 unsigned long long now_ms,
                                 unsigned long long timeout_ms) {
    if (!dpy || !c || c->win == None || c->sync_counter == None || c->sync_alarm == None) {
        return;
    }
    if (atom_wm_protocols == None || atom_sync_req == None) {
        return;
    }

    if (c->sync_val_hi >= 0x7FFFFFFFU) {
        wm_sync_client_detach(dpy, c);
        return;
    }
    wm_sync_value_increment(&c->sync_val_hi, &c->sync_val_lo);

    XSyncAlarmAttributes attr;
    memset(&attr, 0, sizeof(attr));
    attr.trigger.counter = (XSyncCounter)c->sync_counter;
    attr.trigger.value_type = XSyncAbsolute;
    attr.trigger.test_type = XSyncPositiveComparison;
    XSyncIntsToValue(&attr.trigger.wait_value, c->sync_val_lo, (int)c->sync_val_hi);
    XSyncIntToValue(&attr.delta, 0);
    attr.events = True;

    unsigned long mask = XSyncCACounter | XSyncCAValueType | XSyncCAValue |
                         XSyncCATestType | XSyncCADelta | XSyncCAEvents;
    XSyncChangeAlarm(dpy, (XSyncAlarm)c->sync_alarm, mask, &attr);

    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.xclient.window = c->win;
    ev.xclient.message_type = atom_wm_protocols;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = (long)atom_sync_req;
    ev.xclient.data.l[1] = (long)ts;
    ev.xclient.data.l[2] = (long)c->sync_val_lo;
    ev.xclient.data.l[3] = (long)c->sync_val_hi;
    ev.xclient.data.l[4] = 0L;
    XSendEvent(dpy, c->win, False, NoEventMask, &ev);

    unsigned long long eff_timeout = (timeout_ms > 0ULL) ? timeout_ms : WM_SYNC_TIMEOUT_MS;
    c->sync_pending = 1;
    c->sync_deadline_ms = (now_ms > ULLONG_MAX - eff_timeout)
        ? ULLONG_MAX
        : (now_ms + eff_timeout);
}

int wm_sync_handle_alarm(WmState *st, XEvent *ev) {
    if (!st || !ev || !st->has_xsync) return 0;
    if (ev->type != st->xsync_event_base + XSyncAlarmNotify) return 0;

    XSyncAlarmNotifyEvent aev;
    memcpy(&aev, ev, sizeof(aev));

    for (Client *c = st->clients; c; c = c->next) {
        if (c->sync_alarm != None && c->sync_alarm == (unsigned long)aev.alarm) {
            if (aev.state == XSyncAlarmDestroyed) {
                c->sync_alarm = None;
                c->sync_counter = None;
                c->sync_pending = 0;
                c->sync_deadline_ms = 0ULL;
                return 1;
            }
            unsigned int cv_hi = (unsigned int)XSyncValueHigh32(aev.counter_value);
            unsigned int cv_lo = (unsigned int)XSyncValueLow32(aev.counter_value);
            if (sync_val_ge(cv_hi, cv_lo, c->sync_val_hi, c->sync_val_lo)) {
                c->sync_val_hi = cv_hi;
                c->sync_val_lo = cv_lo;
                c->sync_pending = 0;
                c->sync_deadline_ms = 0ULL;
            }
            return 1;
        }
    }
    return 0;
}

void wm_sync_client_detach(Display *dpy, Client *c) {
    if (!c) return;
    if (dpy && c->sync_alarm != None) {
        XSyncDestroyAlarm(dpy, (XSyncAlarm)c->sync_alarm);
    }
    c->sync_alarm = None;
    c->sync_counter = None;
    c->sync_val_hi = 0U;
    c->sync_val_lo = 0U;
    c->sync_pending = 0;
    c->sync_deadline_ms = 0ULL;
}
