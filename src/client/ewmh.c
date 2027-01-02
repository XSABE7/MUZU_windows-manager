// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdint.h>
#include <string.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include "ewmh.h"
#include "client_props.h"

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
    Atom net_wm_state_modal;
    Atom net_wm_state_shaded;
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
    Atom net_action_shade;
    Atom net_action_above;
    Atom net_action_below;
    Atom net_action_stick;
    Atom net_wm_bypass_compositor;
    Atom net_wm_fullscreen_monitors;
    Atom wm_state;
    Atom net_active;
    Atom net_wm_desktop;
    Atom net_wm_user_time;
    Atom net_wm_user_time_window;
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
        g_ewmh_atoms.net_wm_state_modal = XInternAtom(dpy, "_NET_WM_STATE_MODAL", False);
        g_ewmh_atoms.net_wm_state_shaded = XInternAtom(dpy, "_NET_WM_STATE_SHADED", False);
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
        g_ewmh_atoms.net_action_shade = XInternAtom(dpy, "_NET_WM_ACTION_SHADE", False);
        g_ewmh_atoms.net_action_above = XInternAtom(dpy, "_NET_WM_ACTION_ABOVE", False);
        g_ewmh_atoms.net_action_below = XInternAtom(dpy, "_NET_WM_ACTION_BELOW", False);
        g_ewmh_atoms.net_action_stick = XInternAtom(dpy, "_NET_WM_ACTION_STICK", False);
        g_ewmh_atoms.net_wm_bypass_compositor = XInternAtom(dpy, "_NET_WM_BYPASS_COMPOSITOR", False);
        g_ewmh_atoms.net_wm_fullscreen_monitors = XInternAtom(dpy, "_NET_WM_FULLSCREEN_MONITORS", False);
        g_ewmh_atoms.wm_state = XInternAtom(dpy, "WM_STATE", False);
        g_ewmh_atoms.net_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
        g_ewmh_atoms.net_wm_desktop = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
        g_ewmh_atoms.net_wm_user_time = XInternAtom(dpy, "_NET_WM_USER_TIME", False);
        g_ewmh_atoms.net_wm_user_time_window = XInternAtom(dpy, "_NET_WM_USER_TIME_WINDOW", False);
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

EwmhExtStateFlags ewmh_parse_ext_state_atoms_ex2(Atom prop1, Atom prop2,
                                                 Atom a_above, Atom a_below, Atom a_sticky,
                                                 Atom a_attention, Atom a_skip_tb, Atom a_skip_pager,
                                                 Atom a_modal, Atom a_shaded) {
    EwmhExtStateFlags flags = {0, 0, 0, 0, 0, 0, 0, 0};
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
        if (a_modal != None && p == a_modal) flags.has_modal = 1;
        if (a_shaded != None && p == a_shaded) flags.has_shaded = 1;
    }
    return flags;
}

EwmhExtStateFlags ewmh_parse_ext_state_atoms_ex(Atom prop1, Atom prop2,
                                                Atom a_above, Atom a_below, Atom a_sticky,
                                                Atom a_attention, Atom a_skip_tb, Atom a_skip_pager,
                                                Atom a_modal) {
    return ewmh_parse_ext_state_atoms_ex2(prop1, prop2, a_above, a_below, a_sticky,
                                          a_attention, a_skip_tb, a_skip_pager,
                                          a_modal, None);
}

EwmhExtStateFlags ewmh_parse_ext_state_atoms(Atom prop1, Atom prop2,
                                             Atom a_above, Atom a_below, Atom a_sticky,
                                             Atom a_attention, Atom a_skip_tb, Atom a_skip_pager) {
    return ewmh_parse_ext_state_atoms_ex(prop1, prop2, a_above, a_below, a_sticky,
                                         a_attention, a_skip_tb, a_skip_pager, None);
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

int ewmh_client_is_group_transient(Window win, Window transient_for, Window root, Window client_leader) {
    if (transient_for == None || transient_for == win) return 0;
    if (root != None && transient_for == root) return 1;
    if (client_leader != None && transient_for == client_leader) return 1;
    return 0;
}

int ewmh_is_same_group_transient(const Client *candidate, const Client *target) {
    if (!candidate || !target || candidate == target) return 0;
    if (!candidate->is_group_transient) return 0;
    if (candidate->client_leader == None) return 0;
    if (target->is_group_transient) return 0;
    return (target->client_leader == candidate->client_leader ||
            target->win == candidate->client_leader) ? 1 : 0;
}

int ewmh_effective_client_layer(const Client *c, Client *all) {
    int best = ewmh_client_layer(c);
    if (!c || !all) return best;
    if (c->transient_for == None && !c->is_group_transient) return best;
    const Client *queue[64];
    int qhead = 0, qtail = 0;
    queue[qtail++] = c;
    while (qhead < qtail) {
        const Client *cur = queue[qhead++];
        if (cur->transient_for != None) {
            Client *p = client_find(all, cur->transient_for);
            if (p) {
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail++] = p;
                    int pl = ewmh_client_layer(p);
                    if (pl > best) best = pl;
                }
            }
        }
        if (cur->is_group_transient) {
            for (Client *p = all; p; p = p->next) {
                if (!ewmh_is_same_group_transient(cur, p)) continue;
                if (!p->is_sticky && !cur->is_sticky && p->workspace != cur->workspace) continue;
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail++] = p;
                    int pl = ewmh_client_layer(p);
                    if (pl > best) best = pl;
                }
            }
        }
    }
    return best;
}

int ewmh_is_transient_descendant(const Client *child, const Client *ancestor, Client *all) {
    if (!child || !ancestor || child == ancestor || !all) return 0;
    const Client *queue[64];
    int qhead = 0, qtail = 0;
    queue[qtail++] = child;
    while (qhead < qtail) {
        const Client *cur = queue[qhead++];
        if (cur->transient_for != None) {
            if (cur->transient_for == ancestor->win) return 1;
            Client *p = client_find(all, cur->transient_for);
            if (p) {
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail++] = p;
                }
            }
        }
        if (cur->is_group_transient) {
            if (ewmh_is_same_group_transient(cur, ancestor) &&
                (ancestor->is_sticky || cur->is_sticky || ancestor->workspace == cur->workspace)) {
                return 1;
            }
            for (Client *p = all; p; p = p->next) {
                if (!ewmh_is_same_group_transient(cur, p)) continue;
                if (!p->is_sticky && !cur->is_sticky && p->workspace != cur->workspace) continue;
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail++] = p;
                }
            }
        }
    }
    return 0;
}

static int transient_ancestor_depth(const Client *c, const Client *root, Client *all) {
    if (!c || !root || !all || c == root) return -1;
    const Client *queue[64];
    int depths[64];
    int qhead = 0, qtail = 0;
    queue[qtail] = c;
    depths[qtail] = 0;
    qtail++;
    while (qhead < qtail) {
        const Client *cur = queue[qhead];
        int cur_d = depths[qhead];
        qhead++;
        if (cur->transient_for != None) {
            if (cur->transient_for == root->win) return cur_d + 1;
            Client *p = client_find(all, cur->transient_for);
            if (p) {
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail] = p;
                    depths[qtail] = cur_d + 1;
                    qtail++;
                }
            }
        }
        if (cur->is_group_transient) {
            if (ewmh_is_same_group_transient(cur, root) &&
                (root->is_sticky || cur->is_sticky || root->workspace == cur->workspace)) {
                return cur_d + 1;
            }
            for (Client *p = all; p; p = p->next) {
                if (!ewmh_is_same_group_transient(cur, p)) continue;
                if (!p->is_sticky && !cur->is_sticky && p->workspace != cur->workspace) continue;
                int seen = 0;
                for (int i = 0; i < qtail; i++) {
                    if (queue[i] == p) { seen = 1; break; }
                }
                if (!seen && qtail < 64) {
                    queue[qtail] = p;
                    depths[qtail] = cur_d + 1;
                    qtail++;
                }
            }
        }
    }
    return -1;
}

Client *ewmh_find_active_modal_descendant(Client *all, const Client *parent, int current_ws) {
    if (!all || !parent) return NULL;
    Client *best = NULL;
    int best_depth = 0;
    for (Client *c = all; c; c = c->next) {
        if (c == parent || !c->is_modal || client_is_hidden(c)) continue;
        if (!c->is_sticky && c->workspace != current_ws) continue;
        int d = transient_ancestor_depth(c, parent, all);
        if (d > best_depth) {
            best_depth = d;
            best = c;
        }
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

void ewmh_sort_clients_with_transients(Client **list, int count, Client *all) {
    if (!list || count <= 1) return;
    ewmh_sort_clients_by_effective_layer(list, count, all);
    /* Bounded passes moving any transient parent placed above its same-layer child below it. */
    int max_passes = (count < 64) ? count : 64;
    for (int pass = 0; pass < max_passes; pass++) {
        int moved = 0;
        for (int i = 0; i < count; i++) {
            int li = ewmh_effective_client_layer(list[i], all);
            for (int j = i + 1; j < count; j++) {
                if (ewmh_effective_client_layer(list[j], all) != li) break;
                if (ewmh_is_transient_descendant(list[i], list[j], all)) {
                    /* list[j] is an ancestor of list[i] placed higher; pull list[j] below list[i]. */
                    Client *anc = list[j];
                    for (int k = j; k > i; k--) {
                        list[k] = list[k - 1];
                    }
                    list[i] = anc;
                    moved = 1;
                    break;
                }
            }
            if (moved) break;
        }
        if (!moved) break;
    }
}

int ewmh_timestamp_is_older(Time a, Time b) {
    return ((int32_t)((uint32_t)a - (uint32_t)b) < 0) ? 1 : 0;
}

int ewmh_should_focus_on_map(int rule_allows, int has_user_time, Time user_time,
                             Time last_user_time, int has_focused_client) {
    if (!rule_allows) return 0;
    if (has_user_time && user_time == 0) return 0;
    if (has_focused_client && has_user_time &&
        last_user_time != CurrentTime &&
        ewmh_timestamp_is_older(user_time, last_user_time)) {
        return 0;
    }
    return 1;
}

int ewmh_window_read_user_time(Display *dpy, Window win, Time *out_time) {
    if (!dpy || win == None) return 0;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    int ok = 0;
    if (XGetWindowProperty(dpy, win, at->net_wm_user_time, 0, 1L, False,
                           XA_CARDINAL, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 1) {
            if (out_time) {
                *out_time = (Time)((const unsigned long *)prop)[0];
            }
            ok = 1;
        }
        XFree(prop);
    }
    return ok;
}

Window ewmh_window_read_user_time_window(Display *dpy, Window win) {
    if (!dpy || win == None) return None;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    Window tw = None;
    if (XGetWindowProperty(dpy, win, at->net_wm_user_time_window, 0, 1L, False,
                           XA_WINDOW, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_WINDOW && actual_format == 32 && nitems >= 1) {
            tw = ((const Window *)prop)[0];
        }
        XFree(prop);
    }
    return tw;
}

static int clamp_mr_int(long v, int lo, int hi) {
    if (v < (long)lo) return lo;
    if (v > (long)hi) return hi;
    return (int)v;
}

void ewmh_resolve_moveresize_window_rect(long flags, int win_gravity,
                                         int req_x, int req_y, int req_w, int req_h,
                                         int cur_x, int cur_y, int cur_w, int cur_h,
                                         int fl, int fr, int ft, int fb,
                                         const SizeLimits *limits,
                                         int work_x, int work_y, int work_w, int work_h,
                                         int *out_x, int *out_y, int *out_w, int *out_h) {
    int gravity = (int)(flags & 0xFFL);
    if (gravity == 0) gravity = win_gravity;
    if (gravity < NorthWestGravity || gravity > StaticGravity) gravity = NorthWestGravity;

    int has_x = (flags & (1L << 8)) != 0;
    int has_y = (flags & (1L << 9)) != 0;
    int has_w = (flags & (1L << 10)) != 0;
    int has_h = (flags & (1L << 11)) != 0;

    if (fl < 0) fl = 0;
    if (fr < 0) fr = 0;
    if (ft < 0) ft = 0;
    if (fb < 0) fb = 0;
    int fw = fl + fr;
    int fh = ft + fb;
    if (fw > 256) fw = 256;
    if (fh > 256) fh = 256;

    long nw = has_w ? ((long)clamp_mr_int(req_w, 1, 16384) + fw) : (long)cur_w;
    long nh = has_h ? ((long)clamp_mr_int(req_h, 1, 16384) + fh) : (long)cur_h;

    if (limits) {
        long min_w = (long)((limits->min_w > 0) ? limits->min_w : 1) + fw;
        long max_w = (limits->max_w > 0 && limits->max_w < 16384) ? ((long)limits->max_w + fw) : 16384L;
        long min_h = (long)((limits->min_h > 0) ? limits->min_h : 1) + fh;
        long max_h = (limits->max_h > 0 && limits->max_h < 16384) ? ((long)limits->max_h + fh) : 16384L;
        if (max_w < min_w) max_w = min_w;
        if (max_h < min_h) max_h = min_h;
        if (nw < min_w) nw = min_w;
        if (nw > max_w) nw = max_w;
        if (nh < min_h) nh = min_h;
        if (nh > max_h) nh = max_h;
    }
    if (work_w > 0 && nw > work_w) nw = (work_w > 1) ? work_w : 1;
    if (work_h > 0 && nh > work_h) nh = (work_h > 1) ? work_h : 1;

    long nx = (long)cur_x;
    long ny = (long)cur_y;
    if (has_x) {
        long rx = (long)clamp_mr_int(req_x, -32768, 32768);
        switch (gravity) {
            case NorthGravity:
            case CenterGravity:
            case SouthGravity:
                nx = rx - nw / 2;
                break;
            case NorthEastGravity:
            case EastGravity:
            case SouthEastGravity:
                nx = rx - nw;
                break;
            case StaticGravity:
                nx = rx - fl;
                break;
            default:
                nx = rx;
                break;
        }
    }
    if (has_y) {
        long ry = (long)clamp_mr_int(req_y, -32768, 32768);
        switch (gravity) {
            case WestGravity:
            case CenterGravity:
            case EastGravity:
                ny = ry - nh / 2;
                break;
            case SouthWestGravity:
            case SouthGravity:
            case SouthEastGravity:
                ny = ry - nh;
                break;
            case StaticGravity:
                ny = ry - ft;
                break;
            default:
                ny = ry;
                break;
        }
    }

    if (work_w > 0) {
        if (nx + nw > (long)work_x + work_w) nx = (long)work_x + work_w - nw;
        if (nx < work_x) nx = work_x;
    }
    if (work_h > 0) {
        if (ny + nh > (long)work_y + work_h) ny = (long)work_y + work_h - nh;
        if (ny < work_y) ny = work_y;
    }

    if (out_x) *out_x = clamp_mr_int(nx, -32768, 32768);
    if (out_y) *out_y = clamp_mr_int(ny, -32768, 32768);
    if (out_w) *out_w = clamp_mr_int(nw, 1, 16384);
    if (out_h) *out_h = clamp_mr_int(nh, 1, 16384);
}

void ewmh_sync_client_state_all(Display *dpy, const Client *c) {
    if (!dpy || !c || c->win == None) return;

    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom atoms[14];
    int count = 0;

    if (c->is_fullscreen) atoms[count++] = at->net_wm_state_fs;
    if (c->is_maximized) {
        atoms[count++] = at->net_wm_state_max_h;
        atoms[count++] = at->net_wm_state_max_v;
    }
    if (c->is_minimized || c->hidden_by_show_desktop) atoms[count++] = at->net_wm_state_hidden;
    if (c->is_focused && !c->is_minimized && !c->hidden_by_show_desktop) atoms[count++] = at->net_wm_state_focused;
    if (c->is_above) atoms[count++] = at->net_wm_state_above;
    if (c->is_below && !c->is_above) atoms[count++] = at->net_wm_state_below;
    if (c->is_sticky) atoms[count++] = at->net_wm_state_sticky;
    if (c->demands_attention || c->is_urgent) atoms[count++] = at->net_wm_state_demands_attention;
    if (c->skip_taskbar) atoms[count++] = at->net_wm_state_skip_taskbar;
    if (c->skip_pager) atoms[count++] = at->net_wm_state_skip_pager;
    if (c->is_modal) atoms[count++] = at->net_wm_state_modal;
    if (c->is_shaded) atoms[count++] = at->net_wm_state_shaded;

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
        if (ewmh_atoms_contain(prop, nitems, actual_type, actual_format, at->net_wm_state_modal)) {
            c->is_modal = 1;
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

void ewmh_set_allowed_actions_mwm(Display *dpy, Window win, int can_fullscreen,
                                  unsigned int mwm_funcs) {
    if (!dpy || win == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    Atom atoms[12];
    int count = 0;
    if (mwm_funcs & MWM_ALLOW_MOVE) atoms[count++] = at->net_action_move;
    if (mwm_funcs & MWM_ALLOW_MIN) atoms[count++] = at->net_action_min;
    if (mwm_funcs & MWM_ALLOW_CLOSE) atoms[count++] = at->net_action_close;
    atoms[count++] = at->net_action_desk;
    atoms[count++] = at->net_action_shade;
    atoms[count++] = at->net_action_above;
    atoms[count++] = at->net_action_below;
    atoms[count++] = at->net_action_stick;
    if (can_fullscreen) {
        if (mwm_funcs & MWM_ALLOW_RESIZE) atoms[count++] = at->net_action_resize;
        if (mwm_funcs & MWM_ALLOW_MAX) {
            atoms[count++] = at->net_action_max_h;
            atoms[count++] = at->net_action_max_v;
        }
        atoms[count++] = at->net_action_fs;
    }
    XChangeProperty(dpy, win, at->net_allowed_actions, XA_ATOM, 32, PropModeReplace,
                    (unsigned char *)atoms, count);
}

void ewmh_set_allowed_actions_ex(Display *dpy, Window win, int can_fullscreen) {
    ewmh_set_allowed_actions_mwm(dpy, win, can_fullscreen, MWM_ALLOW_ALL);
}

int ewmh_parse_bypass_compositor(long val) {
    if (val == 1 || val == 2) return (int)val;
    return 0;
}

int ewmh_compute_fullscreen_monitors_rect(const Monitor *mons, int mon_count,
                                          const int indices[4],
                                          int *out_x, int *out_y, int *out_w, int *out_h) {
    if (!mons || mon_count <= 0 || !indices) return 0;
    for (int i = 0; i < 4; i++) {
        if (indices[i] < 0 || indices[i] >= mon_count) return 0;
    }
    const Monitor *m_top = &mons[indices[0]];
    const Monitor *m_bot = &mons[indices[1]];
    const Monitor *m_left = &mons[indices[2]];
    const Monitor *m_right = &mons[indices[3]];

    int x1 = m_left->x;
    int y1 = m_top->y;
    int x2 = m_right->x + m_right->width;
    int y2 = m_bot->y + m_bot->height;
    if (x2 <= x1 || y2 <= y1) return 0;

    if (out_x) *out_x = x1;
    if (out_y) *out_y = y1;
    if (out_w) *out_w = x2 - x1;
    if (out_h) *out_h = y2 - y1;
    return 1;
}

int ewmh_should_show_desktop_hide(const Client *c, int current_ws) {
    if (!c) return 0;
    if (c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) return 0;
    return (c->is_sticky || c->workspace == current_ws) ? 1 : 0;
}

int ewmh_restack_mode_valid(int detail) {
    return (detail == Above || detail == Below || detail == TopIf ||
            detail == BottomIf || detail == Opposite) ? 1 : 0;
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
            unsigned int fw = (unsigned int)((c->width > 0) ? c->width : 1);
            unsigned int fh = (unsigned int)((c->height > 0) ? c->height : 1);
            XSetWindowBorderWidth(dpy, outer, 0);
            XMoveResizeWindow(dpy, outer, c->x, c->y, fw, fh);
            ewmh_sync_client_state_all(dpy, c);
        }
    }
}

Window ewmh_resolve_active_window(const Client *c) {
    if (!c || c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) return None;
    return c->win;
}

void ewmh_set_active_window(Display *dpy, Window root, Window win) {
    if (!dpy || root == None) return;
    const EwmhAtoms *at = ewmh_atoms(dpy);
    XChangeProperty(dpy, root, at->net_active, XA_WINDOW, 32, PropModeReplace,
                    (unsigned char *)&win, 1);
}

int ewmh_parse_desktop_layout(const long *vals, unsigned long nitems, DesktopLayout *out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!vals || nitems < 3) return 0;

    long ori = vals[0];
    long cols = vals[1];
    long rows = vals[2];
    long corner = (nitems >= 4) ? vals[3] : EWMH_CORNER_TOPLEFT;

    if (ori != EWMH_ORIENTATION_HORZ && ori != EWMH_ORIENTATION_VERT) return 0;
    if (cols < 0 || rows < 0 || cols > 1024 || rows > 1024) return 0;
    if (cols == 0 && rows == 0) return 0;
    if (corner < EWMH_CORNER_TOPLEFT || corner > EWMH_CORNER_BOTTOMLEFT) return 0;

    out->orientation = (int)ori;
    out->cols = (int)cols;
    out->rows = (int)rows;
    out->starting_corner = (int)corner;
    out->valid = 1;
    return 1;
}

int ewmh_desktop_layout_coords(const DesktopLayout *layout, int num_desktops, int ws,
                               int *out_col, int *out_row) {
    if (!layout || !layout->valid || num_desktops <= 0 || ws < 0 || ws >= num_desktops) return 0;

    int cols = layout->cols;
    int rows = layout->rows;
    if (cols < 0 || rows < 0 || (cols == 0 && rows == 0)) return 0;
    if (cols == 0) cols = (num_desktops + rows - 1) / rows;
    if (rows == 0) rows = (num_desktops + cols - 1) / cols;
    if (cols <= 0 || rows <= 0) return 0;

    int col = 0;
    int row = 0;
    if (layout->orientation == EWMH_ORIENTATION_VERT) {
        col = ws / rows;
        row = ws % rows;
    } else {
        row = ws / cols;
        col = ws % cols;
    }

    switch (layout->starting_corner) {
        case EWMH_CORNER_TOPLEFT:
            break;
        case EWMH_CORNER_TOPRIGHT:
            col = cols - 1 - col;
            break;
        case EWMH_CORNER_BOTTOMRIGHT:
            col = cols - 1 - col;
            row = rows - 1 - row;
            break;
        case EWMH_CORNER_BOTTOMLEFT:
            row = rows - 1 - row;
            break;
        default:
            return 0;
    }

    if (col < 0 || col >= cols || row < 0 || row >= rows) return 0;
    if (out_col) *out_col = col;
    if (out_row) *out_row = row;
    return 1;
}

int ewmh_parse_icon_geometry(const long *vals, unsigned long nitems,
                             int *ox, int *oy, int *ow, int *oh) {
    if (!vals || nitems < 4) return 0;
    long x = vals[0];
    long y = vals[1];
    long w = vals[2];
    long h = vals[3];
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384) return 0;
    if (x < -32768 || x > 32768 || y < -32768 || y > 32768) return 0;

    if (ox) *ox = (int)x;
    if (oy) *oy = (int)y;
    if (ow) *ow = (int)w;
    if (oh) *oh = (int)h;
    return 1;
}

int ewmh_should_publish_visible_name(const char *raw_net_wm_name, const char *displayed_title) {
    if (!displayed_title || displayed_title[0] == '\0') return 0;
    if (!raw_net_wm_name || raw_net_wm_name[0] == '\0') return 1;
    return (strcmp(raw_net_wm_name, displayed_title) != 0) ? 1 : 0;
}

void ewmh_sync_visible_name(Display *dpy, Window win, Atom visible_atom, Atom utf8_atom,
                            const char *raw_net_wm_name, const char *displayed_title) {
    if (!dpy || win == None || visible_atom == None) return;
    if (ewmh_should_publish_visible_name(raw_net_wm_name, displayed_title)) {
        if (utf8_atom == None) return;
        XChangeProperty(dpy, win, visible_atom, utf8_atom, 8, PropModeReplace,
                        (const unsigned char *)displayed_title, (int)strlen(displayed_title));
    } else {
        XDeleteProperty(dpy, win, visible_atom);
    }
}

void ewmh_read_desktop_layout(Display *dpy, Window root, Atom atom, DesktopLayout *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!dpy || root == None || atom == None) return;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, root, atom, 0, 4L, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 3) {
            ewmh_parse_desktop_layout((const long *)prop, nitems, out);
        }
        XFree(prop);
    }
}

void ewmh_read_icon_geometry(Display *dpy, Client *c, Atom atom) {
    if (!c) return;
    c->has_icon_geom = 0;
    c->icon_geom_x = 0;
    c->icon_geom_y = 0;
    c->icon_geom_w = 0;
    c->icon_geom_h = 0;
    if (!dpy || c->win == None || atom == None) return;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, c->win, atom, 0, 4L, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 4) {
            int gx = 0, gy = 0, gw = 0, gh = 0;
            if (ewmh_parse_icon_geometry((const long *)prop, nitems, &gx, &gy, &gw, &gh)) {
                c->icon_geom_x = gx;
                c->icon_geom_y = gy;
                c->icon_geom_w = gw;
                c->icon_geom_h = gh;
                c->has_icon_geom = 1;
            }
        }
        XFree(prop);
    }
}
