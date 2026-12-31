#include <stdlib.h>
#include <X11/Xatom.h>
#include "colormap.h"

int colormap_dedup_windows(Window client_win, const Window *raw, int raw_count,
                           Window *out, int max_out) {
    (void)client_win;
    if (!raw || raw_count <= 0 || !out || max_out <= 0) return 0;
    int cap = (max_out < MAX_COLORMAP_WINDOWS) ? max_out : MAX_COLORMAP_WINDOWS;
    int n = 0;
    for (int i = 0; i < raw_count && n < cap; i++) {
        Window w = raw[i];
        if (w == None) continue;
        int dup = 0;
        for (int j = 0; j < n; j++) {
            if (out[j] == w) { dup = 1; break; }
        }
        if (!dup) out[n++] = w;
    }
    return n;
}

void wm_colormap_free_client(Client *c) {
    if (!c) return;
    free(c->cmap_windows);
    c->cmap_windows = NULL;
    c->cmap_window_count = 0;
}

void wm_colormap_read_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    Display *d = st->dpy;

    XWindowAttributes wa;
    if (XGetWindowAttributes(d, c->win, &wa)) {
        c->colormap = wa.colormap;
        XSelectInput(d, c->win, wa.your_event_mask | ColormapChangeMask);
    }

    /* Save old subwindow list so removed windows drop ColormapChangeMask. */
    Window *old_list = c->cmap_windows;
    int old_count = c->cmap_window_count;
    c->cmap_windows = NULL;
    c->cmap_window_count = 0;

    if (st->atoms.wm_colormap_windows != None) {
        Atom actual_type = None;
        int actual_format = 0;
        unsigned long nitems = 0, bytes_after = 0;
        unsigned char *prop = NULL;
        if (XGetWindowProperty(d, c->win, st->atoms.wm_colormap_windows,
                               0, MAX_COLORMAP_WINDOWS, False, XA_WINDOW,
                               &actual_type, &actual_format, &nitems, &bytes_after,
                               &prop) == Success && prop) {
            if (actual_type == XA_WINDOW && actual_format == 32 && nitems > 0) {
                int raw_n = (nitems > (unsigned long)MAX_COLORMAP_WINDOWS)
                                ? MAX_COLORMAP_WINDOWS
                                : (int)nitems;
                Window dedup[MAX_COLORMAP_WINDOWS];
                int count = colormap_dedup_windows(c->win, (const Window *)prop,
                                                   raw_n, dedup, MAX_COLORMAP_WINDOWS);
                Window filtered[MAX_COLORMAP_WINDOWS];
                int fcount = 0;
                for (int i = 0; i < count; i++) {
                    if (dedup[i] == st->root) continue;
                    filtered[fcount++] = dedup[i];
                }
                if (fcount > 0) {
                    Window *list = malloc((size_t)fcount * sizeof(Window));
                    if (list) {
                        for (int i = 0; i < fcount; i++) {
                            list[i] = filtered[i];
                            if (list[i] != c->win) {
                                XWindowAttributes swa;
                                if (XGetWindowAttributes(d, list[i], &swa)) {
                                    XSelectInput(d, list[i], swa.your_event_mask | ColormapChangeMask);
                                }
                            }
                        }
                        c->cmap_windows = list;
                        c->cmap_window_count = fcount;
                    }
                }
            }
            XFree(prop);
        }
    }

    if (old_list) {
        for (int i = 0; i < old_count; i++) {
            Window ow = old_list[i];
            if (ow == None || ow == c->win || ow == st->root) continue;
            int still_present = 0;
            if (c->cmap_windows) {
                for (int j = 0; j < c->cmap_window_count; j++) {
                    if (c->cmap_windows[j] == ow) { still_present = 1; break; }
                }
            }
            if (!still_present) {
                XWindowAttributes swa;
                if (XGetWindowAttributes(d, ow, &swa)) {
                    XSelectInput(d, ow, swa.your_event_mask & ~ColormapChangeMask);
                }
            }
        }
        free(old_list);
    }
}

void wm_colormap_install_for_client(WmState *st, const Client *c) {
    if (!st || !st->dpy) return;
    Display *d = st->dpy;
    Colormap target = DefaultColormap(d, st->screen);

    if (c) {
        int found = 0;
        /* ICCCM 4.1.8: WM_COLORMAP_WINDOWS is ordered highest-priority first. */
        if (c->cmap_windows && c->cmap_window_count > 0) {
            for (int i = 0; i < c->cmap_window_count; i++) {
                XWindowAttributes swa;
                if (XGetWindowAttributes(d, c->cmap_windows[i], &swa) &&
                    swa.colormap != None) {
                    target = swa.colormap;
                    found = 1;
                    break;
                }
            }
        }
        if (!found && c->colormap != None) {
            target = c->colormap;
        }
    }

    if (target != st->active_colormap) {
        XInstallColormap(d, target);
        st->active_colormap = target;
    }
}

void wm_colormap_handle_notify(WmState *st, const XColormapEvent *ev) {
    if (!st || !ev || !ev->new) return;
    for (Client *c = st->clients; c; c = c->next) {
        if (c->win == ev->window) {
            c->colormap = ev->colormap;
            if (c->is_focused) {
                wm_colormap_install_for_client(st, c);
            }
            return;
        }
        if (c->cmap_windows) {
            for (int i = 0; i < c->cmap_window_count; i++) {
                if (c->cmap_windows[i] == ev->window) {
                    if (c->is_focused) {
                        wm_colormap_install_for_client(st, c);
                    }
                    return;
                }
            }
        }
    }
}
