// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include "ewmh.h"

typedef struct {
    Display *dpy;
    Atom net_wm_state;
    Atom net_wm_state_fs;
    Atom net_wm_state_max_h;
    Atom net_wm_state_max_v;
    Atom net_wm_state_hidden;
    Atom net_wm_state_focused;
    Atom net_wm_state_above;
    Atom net_wm_state_below;
    Atom net_wm_state_sticky;
    Atom net_wm_state_demands_attention;
    Atom net_wm_state_skip_taskbar;
    Atom net_wm_state_skip_pager;
    Atom net_frame_extents;
    Atom net_allowed_actions;
    Atom net_action_move;
    Atom net_action_resize;
    Atom net_action_min;
    Atom net_action_max_h;
    Atom net_action_max_v;
    Atom net_action_fs;
    Atom net_action_close;
    Atom net_action_desk;
    Atom wm_state;
    Atom net_active;
    Atom net_wm_desktop;
} EwmhAtoms;

static EwmhAtoms g_ewmh_atoms;

static const EwmhAtoms *ewmh_atoms(Display *dpy) {
    if (g_ewmh_atoms.dpy != dpy) {
        g_ewmh_atoms.dpy = dpy;
        g_ewmh_atoms.net_wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
        g_ewmh_atoms.net_wm_state_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
        g_ewmh_atoms.net_wm_state_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
        g_ewmh_atoms.net_wm_state_max_v = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
        g_ewmh_atoms.net_wm_state_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
        g_ewmh_atoms.net_wm_state_focused = XInternAtom(dpy, "_NET_WM_STATE_FOCUSED", False);
        g_ewmh_atoms.net_wm_state_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
        g_ewmh_atoms.net_wm_state_below = XInternAtom(dpy, "_NET_WM_STATE_BELOW", False);
        g_ewmh_atoms.net_wm_state_sticky = XInternAtom(dpy, "_NET_WM_STATE_STICKY", False);
        g_ewmh_atoms.net_wm_state_demands_attention = XInternAtom(dpy, "_NET_WM_STATE_DEMANDS_ATTENTION", False);
        g_ewmh_atoms.net_wm_state_skip_taskbar = XInternAtom(dpy, "_NET_WM_STATE_SKIP_TASKBAR", False);
        g_ewmh_atoms.net_wm_state_skip_pager = XInternAtom(dpy, "_NET_WM_STATE_SKIP_PAGER", False);
        g_ewmh_atoms.net_frame_extents = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
        g_ewmh_atoms.net_allowed_actions = XInternAtom(dpy, "_NET_WM_ALLOWED_ACTIONS", False);
        g_ewmh_atoms.net_action_move = XInternAtom(dpy, "_NET_WM_ACTION_MOVE", False);
        g_ewmh_atoms.net_action_resize = XInternAtom(dpy, "_NET_WM_ACTION_RESIZE", False);
        g_ewmh_atoms.net_action_min = XInternAtom(dpy, "_NET_WM_ACTION_MINIMIZE", False);
        g_ewmh_atoms.net_action_max_h = XInternAtom(dpy, "_NET_WM_ACTION_MAXIMIZE_HORZ", False);
        g_ewmh_atoms.net_action_max_v = XInternAtom(dpy, "_NET_WM_ACTION_MAXIMIZE_VERT", False);
        g_ewmh_atoms.net_action_fs = XInternAtom(dpy, "_NET_WM_ACTION_FULLSCREEN", False);
        g_ewmh_atoms.net_action_close = XInternAtom(dpy, "_NET_WM_ACTION_CLOSE", False);
        g_ewmh_atoms.net_action_desk = XInternAtom(dpy, "_NET_WM_ACTION_CHANGE_DESKTOP", False);
        g_ewmh_atoms.wm_state = XInternAtom(dpy, "WM_STATE", False);
        g_ewmh_atoms.net_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
        g_ewmh_atoms.net_wm_desktop = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
    }
    return &g_ewmh_atoms;
}

int ewmh_resolve_state_action(long action, int current_val) {
    if (action == 0) return 0; // _NET_WM_STATE_REMOVE
    if (action == 1) return 1; // _NET_WM_STATE_ADD
    if (action == 2) return current_val ? 0 : 1; // _NET_WM_STATE_TOGGLE
    return current_val;
}

EwmhStateFlags ewmh_parse_state_atoms(Atom prop1, Atom prop2,
                                      Atom a_fs, Atom a_max_h, Atom a_max_v, Atom a_hidden) {
    EwmhStateFlags flags = {0, 0, 0, 0};
    Atom props[2] = { prop1, prop2 };
    for (int i = 0; i < 2; i++) {
        Atom p = props[i];
        if (p == None) continue;
        if (a_fs != None && p == a_fs) flags.has_fullscreen = 1;
        if (a_max_h != None && p == a_max_h) flags.has_max_horz = 1;
        if (a_max_v != None && p == a_max_v) flags.has_max_vert = 1;
        if (a_hidden != None && p == a_hidden) flags.has_hidden = 1;
    }
    return flags;
}

EwmhExtStateFlags ewmh_parse_ext_state_atoms(Atom prop1, Atom prop2,
                                             Atom a_above, Atom a_below, Atom a_sticky,
                                             Atom a_attention, Atom a_skip_tb, Atom a_skip_pager) {
    EwmhExtStateFlags flags = {0, 0, 0, 0, 0, 0};
    Atom props[2] = { prop1, prop2 };
    for (int i = 0; i < 2; i++) {
        Atom p = props[i];
        if (p == None) continue;
        if (a_above != None && p == a_above) flags.has_above = 1;
        if (a_below != None && p == a_below) flags.has_below = 1;
        if (a_sticky != None && p == a_sticky) flags.has_sticky = 1;
        if (a_attention != None && p == a_attention) flags.has_demands_attention = 1;
        if (a_skip_tb != None && p == a_skip_tb) flags.has_skip_taskbar = 1;
        if (a_skip_pager != None && p == a_skip_pager) flags.has_skip_pager = 1;
    }
    return flags;
}

void ewmh_apply_layer_state(Client *c, int want_above, int want_below) {
    if (!c) return;
    if (want_above) {
        c->is_above = 1;
        c->is_below = 0;
    } else if (want_below) {
        c->is_above = 0;
        c->is_below = 1;
    } else {
        c->is_above = 0;
        c->is_below = 0;
    }
}

int ewmh_should_mark_attention(const Client *c, int urgent) {
    if (!c || !urgent || c->is_focused) return 0;
    return 1;
}

int ewmh_client_layer(const Client *c) {
    if (!c) return 1;
    if (c->is_fullscreen) return 3;
    if (c->is_above) return 2;
    if (c->is_below) return 0;
    return 1;
}

void ewmh_sort_clients_by_layer(Client **list, int count) {
    if (!list || count <= 1) return;
    for (int i = 1; i < count; i++) {
        Client *key = list[i];
        int key_layer = ewmh_client_layer(key);
        int j = i - 1;
        while (j >= 0 && ewmh_client_layer(list[j]) > key_layer) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
}

int ewmh_effective_client_layer(const Client *c, Client *all) {
    int best = ewmh_client_layer(c);
    if (!c || c->transient_for == None || !all) return best;
    Window parent_win = c->transient_for;
    for (int depth = 0; depth < 8 && parent_win != None; depth++) {
        Client *p = client_find(all, parent_win);
        if (!p || p == c) break;
        int pl = ewmh_client_layer(p);
        if (pl > best) best = pl;
        parent_win = p->transient_for;
    }
    return best;
}

void ewmh_sort_clients_by_effective_layer(Client **list, int count, Client *all) {
    if (!list || count <= 1) return;
    for (int i = 1; i < count; i++) {
        Client *key = list[i];
        int key_layer = ewmh_effective_client_layer(key, all);
        int j = i - 1;
        while (j >= 0 && ewmh_effective_client_layer(list[j], all) > key_layer) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
}

void ewmh_sync_client_state_all(Display *dpy, const Client *c) {
    if (!dpy || !c || c->win == None) return;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom atoms[11];
    int count = 0;

    if (c->is_fullscreen) atoms[count++] = at->net_wm_state_fs;
    if (c->is_maximized) {
        atoms[count++] = at->net_wm_state_max_h;
        atoms[count++] = at->net_wm_state_max_v;
    }
    if (c->is_minimized) atoms[count++] = at->net_wm_state_hidden;
    if (c->is_focused && !c->is_minimized) atoms[count++] = at->net_wm_state_focused;
    if (c->is_above) atoms[count++] = at->net_wm_state_above;
    if (c->is_below && !c->is_above) atoms[count++] = at->net_wm_state_below;
    if (c->is_sticky) atoms[count++] = at->net_wm_state_sticky;
    if (c->demands_attention || c->is_urgent) atoms[count++] = at->net_wm_state_demands_attention;
    if (c->skip_taskbar) atoms[count++] = at->net_wm_state_skip_taskbar;
    if (c->skip_pager) atoms[count++] = at->net_wm_state_skip_pager;

    if (count == 0) {
        XDeleteProperty(dpy, c->win, at->net_wm_state);
    } else {
        XChangeProperty(dpy, c->win, at->net_wm_state, XA_ATOM, 32, PropModeReplace,
                        (unsigned char *)atoms, count);
    }
}

int ewmh_window_has_urgency_hint(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;
    XWMHints *hints = XGetWMHints(dpy, win);
    if (!hints) return 0;
    int urgent = (hints->flags & XUrgencyHint) ? 1 : 0;
    XFree(hints);
    return urgent;
}

int ewmh_is_sticky_desktop_value(long raw) {
    return (raw == 0xFFFFFFFFL || raw == -1L) ? 1 : 0;
}

int ewmh_window_has_sticky_desktop(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int sticky = 0;

    if (XGetWindowProperty(dpy, win, at->net_wm_desktop, 0, 1L, False,
                           XA_CARDINAL, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 1) {
            sticky = ewmh_is_sticky_desktop_value(((const long *)prop)[0]);
        }
        XFree(prop);
    }
    return sticky;
}

void ewmh_read_initial_ext_states(Display *dpy, Client *c) {
    if (!dpy || !c || c->win == None) return;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int want_above = 0;
    int want_below = 0;

    if (XGetWindowProperty(dpy, c->win, at->net_wm_state, 0, 32L, False,
                           XA_ATOM, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_above)) {
            want_above = 1;
        }
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_below)) {
            want_below = 1;
        }
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_sticky)) {
            c->is_sticky = 1;
        }
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_demands_attention)) {
            c->demands_attention = (unsigned int)ewmh_should_mark_attention(c, 1);
        }
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_skip_taskbar)) {
            c->skip_taskbar = 1;
        }
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_skip_pager)) {
            c->skip_pager = 1;
        }
        XFree(prop);
    }

    ewmh_apply_layer_state(c, want_above, want_below);

    if (ewmh_window_has_sticky_desktop(dpy, c->win)) {
        c->is_sticky = 1;
    }
    if (ewmh_window_has_urgency_hint(dpy, c->win)) {
        c->is_urgent = (unsigned int)ewmh_should_mark_attention(c, 1);
    }
}

void ewmh_sync_client_state_ex(Display *dpy, Window win, int is_fullscreen, int is_maximized,
                               int is_minimized, int is_focused) {
    if (!dpy || win == None) return;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom atoms[5];
    int count = 0;

    if (is_fullscreen) {
        atoms[count++] = at->net_wm_state_fs;
    }
    if (is_maximized) {
        atoms[count++] = at->net_wm_state_max_h;
        atoms[count++] = at->net_wm_state_max_v;
    }
    if (is_minimized) {
        atoms[count++] = at->net_wm_state_hidden;
    }
    if (is_focused && !is_minimized) {
        atoms[count++] = at->net_wm_state_focused;
    }

    if (count == 0) {
        XDeleteProperty(dpy, win, at->net_wm_state);
    } else {
        XChangeProperty(dpy, win, at->net_wm_state, XA_ATOM, 32, PropModeReplace,
                        (unsigned char *)atoms, count);
    }
}

void ewmh_sync_client_state(Display *dpy, Window win, int is_fullscreen, int is_maximized, int is_minimized) {
    ewmh_sync_client_state_ex(dpy, win, is_fullscreen, is_maximized, is_minimized, 0);
}

void ewmh_set_frame_extents(Display *dpy, Window win, int left, int right, int top, int bottom) {
    if (!dpy || win == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    unsigned long extents[4] = {
        (unsigned long)(left > 0 ? left : 0),
        (unsigned long)(right > 0 ? right : 0),
        (unsigned long)(top > 0 ? top : 0),
        (unsigned long)(bottom > 0 ? bottom : 0)
    };
    XChangeProperty(dpy, win, at->net_frame_extents, XA_CARDINAL, 32, PropModeReplace,
                    (unsigned char *)extents, 4);
}

void ewmh_set_allowed_actions(Display *dpy, Window win, int can_fullscreen) {
    if (!dpy || win == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom atoms[8];
    int count = 0;
    atoms[count++] = at->net_action_move;
    atoms[count++] = at->net_action_min;
    atoms[count++] = at->net_action_close;
    atoms[count++] = at->net_action_desk;
    if (can_fullscreen) {
        atoms[count++] = at->net_action_resize;
        atoms[count++] = at->net_action_max_h;
        atoms[count++] = at->net_action_max_v;
        atoms[count++] = at->net_action_fs;
    }
    XChangeProperty(dpy, win, at->net_allowed_actions, XA_ATOM, 32, PropModeReplace,
                    (unsigned char *)atoms, count);
}

void ewmh_set_wm_state(Display *dpy, Window win, long state) {
    if (!dpy || win == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    unsigned long data[2] = { (unsigned long)state, (unsigned long)None };
    XChangeProperty(dpy, win, at->wm_state, at->wm_state, 32, PropModeReplace,
                    (unsigned char *)data, 2);
}

int ewmh_window_has_maximized_state(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int found = 0;

    if (XGetWindowProperty(dpy, win, at->net_wm_state, 0, 32L, False,
                           XA_ATOM, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_max_h) ||
            ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_max_v)) {
            found = 1;
        }
        XFree(prop);
    }
    return found;
}

int ewmh_atoms_contain(const unsigned char *prop, unsigned long nitems,
                       Atom actual_type, int actual_format, Atom target) {
    if (!prop || nitems == 0 || target == None) return 0;
    if (actual_type != XA_ATOM || actual_format != 32) return 0;

    const Atom *atoms = (const Atom *)prop;
    for (unsigned long i = 0; i < nitems; i++) {
        if (atoms[i] == target) return 1;
    }
    return 0;
}

int ewmh_parse_desktop_index(long raw, int num_workspaces) {
    if (num_workspaces <= 0 || raw < 0 || raw >= (long)num_workspaces) return -1;
    return (int)raw;
}

int ewmh_allows_client_configure(const Client *c) {
    if (!c) return 0;
    return (c->mode == CLIENT_FLOATING && !c->is_maximized && !c->is_fullscreen) ? 1 : 0;
}

int ewmh_can_drag_client(const Client *c) {
    if (!c || c->is_fullscreen) return 0;
    return 1;
}

int ewmh_begin_move_clears_maximized(Client *c) {
    if (!c || !c->is_maximized) return 0;
    c->is_maximized = 0;
    return 1;
}

int ewmh_window_has_fullscreen_state(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int found = 0;

    if (XGetWindowProperty(dpy, win, at->net_wm_state, 0, 32L, False,
                           XA_ATOM, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        found = ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_fs);
        XFree(prop);
    }
    return found;
}

void ewmh_apply_fullscreen(Display *dpy, Client *c, LayoutConfig *cfg, int enable) {
    if (!c || !cfg) return;

    if (enable && !c->is_fullscreen) {
        c->saved_fs_x = c->x;
        c->saved_fs_y = c->y;
        c->saved_fs_w = c->width;
        c->saved_fs_h = c->height;
        c->saved_fs_mode = c->mode;
        c->saved_fs_snap = c->snap_state;
        c->saved_fs_maximized = c->is_maximized;

        c->is_fullscreen = 1;
        c->mode = CLIENT_FLOATING;
        c->snap_state = SNAP_NONE;
        c->x = cfg->mon_x;
        c->y = cfg->mon_y;
        c->width = cfg->screen_width;
        c->height = cfg->screen_height;

        if (dpy && c->win != None) {
            Window outer = client_outer_win(c);
            unsigned int fw = (unsigned int)((c->width > 0) ? c->width : 1);
            unsigned int fh = (unsigned int)((c->height > 0) ? c->height : 1);
            XSetWindowBorderWidth(dpy, outer, 0);
            XMoveResizeWindow(dpy, outer, c->x, c->y, fw, fh);
            if (c->frame != None) {
                XMoveResizeWindow(dpy, c->win, 0, 0, fw, fh);
                ewmh_set_frame_extents(dpy, c->win, 0, 0, 0, 0);
            }
            XRaiseWindow(dpy, outer);
            ewmh_sync_client_state_all(dpy, c);
        }
    } else if (!enable && c->is_fullscreen) {
        c->is_fullscreen = 0;
        c->x = c->saved_fs_x;
        c->y = c->saved_fs_y;
        c->width = (c->saved_fs_w > 10) ? c->saved_fs_w : 600;
        c->height = (c->saved_fs_h > 10) ? c->saved_fs_h : 400;
        c->mode = c->saved_fs_mode;
        c->snap_state = c->saved_fs_snap;
        c->is_maximized = c->saved_fs_maximized;

        if (dpy && c->win != None) {
            Window outer = client_outer_win(c);
            int bw = (cfg->border_width > 0) ? cfg->border_width : 0;
            unsigned int fw = (unsigned int)((c->width > 0) ? c->width : 1);
            unsigned int fh = (unsigned int)((c->height > 0) ? c->height : 1);
            XSetWindowBorderWidth(dpy, outer, (unsigned int)bw);
            XMoveResizeWindow(dpy, outer, c->x, c->y, fw, fh);
            if (c->frame != None) {
                XMoveResizeWindow(dpy, c->win, 0, 0, fw, fh);
                ewmh_set_frame_extents(dpy, c->win, 0, 0, 0, 0);
            }
            ewmh_sync_client_state_all(dpy, c);
        }
    }
}

Window ewmh_resolve_active_window(const Client *c) {
    if (!c || c->is_minimized || c->ws_hidden) return None;
    return c->win;
}

void ewmh_set_active_window(Display *dpy, Window root, Window win) {
    if (!dpy || root == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    XChangeProperty(dpy, root, at->net_active, XA_WINDOW, 32, PropModeReplace,
                    (unsigned char *)&win, 1);
}
