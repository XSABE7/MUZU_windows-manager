// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY


#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include "actions_internal.h"
#include "frame.h"
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"
#include "colormap.h"

void wm_sync_focus_state(WmState *st, Client *c) {
    if (!st || !st->dpy) return;
    Display *d = st->dpy;
    if (c) {
        st->focus_seq_counter++;
        c->focus_seq = st->focus_seq_counter;
    }
    for (Client *curr = st->clients; curr; curr = curr->next) {
        int was_focused = curr->is_focused;
        int had_attention = (curr->demands_attention || curr->is_urgent);
        curr->is_focused = (curr == c);
        if (curr == c && had_attention) {
            curr->demands_attention = 0;
            curr->is_urgent = 0;
        }
        int has_attention = (curr->demands_attention || curr->is_urgent);
        if (was_focused != curr->is_focused || had_attention != has_attention) {
            if (was_focused != curr->is_focused) {
                wm_update_client_focus_button_grabs(d, curr);
            }
            ewmh_sync_client_state_all(d, curr);
        }
        if (was_focused != curr->is_focused || curr == c) {
            wm_apply_client_border(st, curr, 0);
            wm_client_render_titlebar(st, curr);
        }
    }
    Window active_win = ewmh_resolve_active_window(c);
    ewmh_set_active_window(d, st->root, active_win);
    wm_colormap_install_for_client(st, c);
    if (active_win != st->last_broadcast_focus) {
        st->last_broadcast_focus = active_win;
        char payload[128];
        if (active_win != None) {
            snprintf(payload, sizeof(payload), "{\"window\":\"0x%lx\"}", (unsigned long)active_win);
        } else {
            snprintf(payload, sizeof(payload), "{\"window\":null}");
        }
        ipc_broadcast_event(st, IPC_EV_FOCUS, "focus", payload);
    }
}

void wm_update_x_time(WmState *st, Time t) {
    if (!st || t == CurrentTime) return;
    if (st->last_x_time == CurrentTime || (int)(t - st->last_x_time) > 0) {
        st->last_x_time = t;
    }
}

void wm_set_focused_client_at(WmState *st, Client *c, Time focus_time) {
    if (!st || !st->dpy) return;
    Display *d = st->dpy;
    if (c) {
        Client *modal = ewmh_find_active_modal_descendant(st->clients, c, st->cfg.current_workspace);
        if (modal) c = modal;
    }
    wm_sync_focus_state(st, c);
    Window active_win = ewmh_resolve_active_window(c);
    if (c && active_win != None) {
        int set_input = 1, send_take_focus = 0;
        client_get_focus_model(d, c->win, &set_input, &send_take_focus);
        if (set_input) {
            XSetInputFocus(d, c->win, RevertToPointerRoot, focus_time);
        }
        if (send_take_focus) {
            client_send_take_focus(d, c->win, focus_time);
        }
    } else {
        XSetInputFocus(d, st->root, RevertToPointerRoot, focus_time);
    }
}

void wm_set_focused_client(WmState *st, Client *c) {
    if (!st) return;
    wm_set_focused_client_at(st, c, st->last_x_time);
}

static int client_layer_rank(const Client *c) {
    if (!c) return 0;
    if (c->is_below) return -1;
    if (c->is_above) return 1;
    return 0;
}

void wm_restack_layers(WmState *st) {
    if (!st || !st->dpy || st->root == None) return;

    int total = 0;
    for (Client *c = st->clients; c; c = c->next) {
        if (!c->is_minimized && !c->ws_hidden && !c->hidden_by_show_desktop) total++;
    }
    if (total <= 1) {
        for (Client *c = st->clients; c; c = c->next) {
            unsigned int new_top = (!c->is_minimized && !c->ws_hidden && !c->hidden_by_show_desktop) ? 1U : 0U;
            if (c->is_stack_top != new_top) {
                c->is_stack_top = new_top;
                if (c->is_focused) {
                    wm_update_client_focus_button_grabs(st->dpy, c);
                }
            }
        }
        wm_update_ewmh_client_list(st);
        return;
    }

    Client *stack_arr[64];
    Window stack_wins[64];
    Client **arr = (total <= 64) ? stack_arr : malloc((size_t)total * sizeof(Client *));
    Window *top_to_bottom = (total <= 64) ? stack_wins : malloc((size_t)total * sizeof(Window));
    if (!arr || !top_to_bottom) {
        if (arr && arr != stack_arr) free(arr);
        if (top_to_bottom && top_to_bottom != stack_wins) free(top_to_bottom);
        wm_update_ewmh_client_list(st);
        return;
    }

    int n = 0;
    Window qroot = None, qparent = None;
    Window *children = NULL;
    unsigned int nchildren = 0;
    if (XQueryTree(st->dpy, st->root, &qroot, &qparent, &children, &nchildren) && children) {
        for (unsigned int i = 0; i < nchildren; i++) {
            Client *c = client_find_by_any(st->clients, children[i]);
            if (!c || c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) continue;
            if (client_outer_win(c) != children[i]) continue;
            if (n < total) arr[n++] = c;
        }
        XFree(children);
    }
    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) continue;
        int seen = 0;
        for (int i = 0; i < n; i++) {
            if (arr[i] == c) { seen = 1; break; }
        }
        if (!seen && n < total) arr[n++] = c;
    }

    ewmh_sort_clients_with_transients(arr, n, st->clients);
    int saw_below = 0, saw_normal = 0, saw_above = 0;
    for (int i = n - 1; i >= 0; i--) {
        Client *c = arr[i];
        int lr = client_layer_rank(c);
        unsigned int new_top = 0U;
        if (lr < 0 && !saw_below) { new_top = 1U; saw_below = 1; }
        else if (lr == 0 && !saw_normal) { new_top = 1U; saw_normal = 1; }
        else if (lr > 0 && !saw_above) { new_top = 1U; saw_above = 1; }
        if (c->is_stack_top != new_top) {
            c->is_stack_top = new_top;
            if (c->is_focused) {
                wm_update_client_focus_button_grabs(st->dpy, c);
            }
        }
        top_to_bottom[n - 1 - i] = client_outer_win(c);
    }
    for (Client *c = st->clients; c; c = c->next) {
        if ((c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) && c->is_stack_top) {
            c->is_stack_top = 0U;
            if (c->is_focused) {
                wm_update_client_focus_button_grabs(st->dpy, c);
            }
        }
    }
    if (n > 1) {
        XRestackWindows(st->dpy, top_to_bottom, n);
    }

    if (arr != stack_arr) free(arr);
    if (top_to_bottom != stack_wins) free(top_to_bottom);
    wm_update_ewmh_client_list(st);
}

void wm_raise_client_with_transients(WmState *st, Client *target_c) {
    if (!st || !st->dpy || !target_c) return;

    int total = 0;
    for (Client *c = st->clients; c; c = c->next) total++;
    if (total <= 0) return;

    Client *stack_q[64];
    Client **queue = (total <= 64) ? stack_q : malloc((size_t)total * sizeof(Client *));
    if (!queue) {
        XRaiseWindow(st->dpy, client_outer_win(target_c));
        wm_restack_layers(st);
        return;
    }

    /* Iterative BFS with visited guard so arbitrary-depth Qt/GTK/Wine dialog chains
     * are raised strictly parent -> child -> grandchild without stack overflow or cycles. */
    int qhead = 0, qtail = 0;
    queue[qtail++] = target_c;
    while (qhead < qtail) {
        Client *cur = queue[qhead++];
        XRaiseWindow(st->dpy, client_outer_win(cur));
        for (Client *c = st->clients; c; c = c->next) {
            if (client_is_hidden(c)) continue;
            if (!c->is_sticky && c->workspace != target_c->workspace) continue;
            if (c->transient_for != cur->win) continue;
            int seen = 0;
            for (int i = 0; i < qtail; i++) {
                if (queue[i] == c) { seen = 1; break; }
            }
            if (!seen && qtail < total) {
                queue[qtail++] = c;
            }
        }
    }

    if (queue != stack_q) free(queue);
    wm_restack_layers(st);
}

void wm_restack_client_relative(WmState *st, Client *c, Window sibling, int detail) {
    if (!st || !st->dpy || !c || !ewmh_restack_mode_valid(detail)) return;
    if (client_is_hidden(c)) return;

    XWindowChanges wc;
    unsigned int mask = CWStackMode;
    wc.stack_mode = detail;
    if (sibling != None) {
        Client *sib = client_find_by_any(st->clients, sibling);
        if (!sib || sib == c || client_is_hidden(sib)) {
            return;
        }
        wc.sibling = client_outer_win(sib);
        mask |= CWSibling;
    }
    XConfigureWindow(st->dpy, client_outer_win(c), mask, &wc);
    wm_restack_layers(st);
}

void wm_activate_client(WmState *st, Client *target_c) {
    if (!st || !st->dpy || !target_c) return;
    if (st->showing_desktop) {
        wm_set_showing_desktop(st, 0);
    }

    int switched = 0;
    if (!target_c->is_sticky && target_c->workspace != st->cfg.current_workspace) {
        switched = workspace_switch(st->dpy, st->root, st->clients, &st->cfg,
                                    target_c->workspace, st->num_workspaces, NULL);
        if (switched) {
            char payload[64];
            snprintf(payload, sizeof(payload), "{\"current\":%d,\"number\":%d}",
                     st->cfg.current_workspace, st->cfg.current_workspace + 1);
            ipc_broadcast_event(st, IPC_EV_WORKSPACE, "workspace", payload);
        }
    }

    if (target_c->is_minimized) {
        target_c->is_minimized = 0;
        wm_bsp_insert_if_eligible(st, target_c);
        ewmh_set_wm_state(st->dpy, target_c->win, NormalState);
        ewmh_set_allowed_actions_mwm(st->dpy, target_c->win, (int)target_c->can_fullscreen,
                                     ewmh_client_can_shade(target_c), target_c->mwm_funcs);
        ewmh_sync_client_state_all(st->dpy, target_c);
        if (target_c->frame != None && target_c->win != None) {
            XMapWindow(st->dpy, target_c->win);
        }
        Window outer = client_outer_win(target_c);
        if (outer != None) {
            workspace_set_slide_hint(st->dpy, outer, NULL);
            XMapWindow(st->dpy, outer);
        }
        wm_raise_client_with_transients(st, target_c);
        wm_set_focused_client(st, target_c);
        ewmh_sync_client_state_all(st->dpy, target_c);
        wm_reflow_all(st);
    } else {
        wm_raise_client_with_transients(st, target_c);
        wm_set_focused_client(st, target_c);
        if (switched) wm_reflow_all(st);
    }
}

void wm_switch_to_workspace(WmState *st, int target_ws) {
    if (!st) return;
    if (st->drag.client && st->drag.client->workspace != target_ws) {
        wm_cancel_active_drag(st);
    }
    Client *next_focus = NULL;
    if (workspace_switch(st->dpy, st->root, st->clients, &st->cfg,
                         target_ws, st->num_workspaces, &next_focus)) {
        if (st->showing_desktop) {
            for (Client *c = st->clients; c; c = c->next) {
                if (ewmh_should_show_desktop_hide(c, st->cfg.current_workspace)) {
                    c->hidden_by_show_desktop = 1;
                    Window outer = client_outer_win(c);
                    if (outer != None) {
                        workspace_set_slide_hint(st->dpy, outer, NULL);
                        if (c->frame == None) c->ignore_unmap++;
                        XUnmapWindow(st->dpy, outer);
                    }
                    ewmh_sync_client_state_all(st->dpy, c);
                }
            }
            next_focus = NULL;
        }
        wm_set_focused_client(st, next_focus);
        if (next_focus) wm_raise_client_with_transients(st, next_focus);
        wm_reflow_all(st);
        {
            char payload[64];
            snprintf(payload, sizeof(payload), "{\"current\":%d,\"number\":%d}",
                     st->cfg.current_workspace, st->cfg.current_workspace + 1);
            ipc_broadcast_event(st, IPC_EV_WORKSPACE, "workspace", payload);
        }
    }
}

void wm_move_client_to_workspace(WmState *st, Client *c, int target_ws) {
    if (!st || !c) return;
    if (wm_drag_should_cancel(&st->drag, c) && target_ws != st->cfg.current_workspace) {
        wm_cancel_active_drag(st);
    }
    int old_ws = c->workspace;
    Client *next_focus = NULL;
    if (workspace_move_client(st->dpy, c, st->clients, &st->cfg,
                              target_ws, st->num_workspaces, &next_focus)) {
        if (old_ws != c->workspace) {
            wm_bsp_remove_client(st, c);
            wm_bsp_insert_if_eligible(st, c);
        }
        if (!c->is_sticky && c->workspace != st->cfg.current_workspace) {
            wm_set_focused_client(st, next_focus);
        } else {
            wm_set_focused_client(st, c);
            wm_raise_client_with_transients(st, c);
        }
        wm_reflow_all(st);
    }
}

void wm_focus_monitor_step(WmState *st, int delta) {
    if (!st || !st->dpy || st->monitor_count <= 1) return;

    Client *focused = NULL;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr->is_focused && !client_is_hidden(curr) &&
            (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
            focused = curr;
            break;
        }
    }
    int cur_mon = focused
        ? monitor_find_for_rect(st->monitors, st->monitor_count,
                                focused->x, focused->y, focused->width, focused->height)
        : wm_get_pointer_monitor(st, NULL, NULL);
    int dst_mon = monitor_step_index(cur_mon, delta, st->monitor_count);
    if (dst_mon < 0 || dst_mon == cur_mon) return;

    Client *target = NULL;
    if (st->root != None) {
        Window qroot = None, qparent = None;
        Window *children = NULL;
        unsigned int nchildren = 0;
        if (XQueryTree(st->dpy, st->root, &qroot, &qparent, &children, &nchildren) && children) {
            for (unsigned int i = nchildren; i > 0; i--) {
                Window w = children[i - 1];
                Client *c = client_find_by_any(st->clients, w);
                if (!c || client_is_hidden(c)) continue;
                if (!c->is_sticky && c->workspace != st->cfg.current_workspace) continue;
                if (client_outer_win(c) != w) continue;
                if (monitor_find_for_rect(st->monitors, st->monitor_count,
                                          c->x, c->y, c->width, c->height) == dst_mon) {
                    target = c;
                    break;
                }
            }
            XFree(children);
        }
    }
    if (!target) {
        for (Client *c = st->clients; c; c = c->next) {
            if (client_is_hidden(c)) continue;
            if (!c->is_sticky && c->workspace != st->cfg.current_workspace) continue;
            if (monitor_find_for_rect(st->monitors, st->monitor_count,
                                      c->x, c->y, c->width, c->height) == dst_mon) {
                target = c;
                break;
            }
        }
    }

    if (target) {
        wm_raise_client_with_transients(st, target);
        wm_set_focused_client(st, target);
    } else if (st->root != None) {
        int cx = st->monitors[dst_mon].x + st->monitors[dst_mon].width / 2;
        int cy = st->monitors[dst_mon].y + st->monitors[dst_mon].height / 2;
        XWarpPointer(st->dpy, None, st->root, 0, 0, 0, 0, cx, cy);
        wm_set_focused_client(st, NULL);
        XFlush(st->dpy);
    }
}

void wm_move_client_to_monitor_step(WmState *st, Client *c, int delta) {
    if (!st || !st->dpy || !c || st->monitor_count <= 1) return;

    int src_mon = monitor_find_for_rect(st->monitors, st->monitor_count,
                                        c->x, c->y, c->width, c->height);
    int dst_mon = monitor_step_index(src_mon, delta, st->monitor_count);
    if (dst_mon < 0 || dst_mon == src_mon) return;

    if (wm_drag_should_cancel(&st->drag, c)) {
        wm_cancel_active_drag(st);
    }

    const Monitor *src = &st->monitors[src_mon];
    const Monitor *dst = &st->monitors[dst_mon];
    LayoutConfig dst_cfg;
    monitor_to_layout_config(dst, st->cfg.master_count, st->cfg.current_workspace, &dst_cfg);
    dst_cfg.border_width = st->cfg.border_width;

    if (c->is_fullscreen) {
        if (c->has_fullscreen_monitors) {
            c->has_fullscreen_monitors = 0;
            if (st->atoms.net_wm_fullscreen_monitors != None) {
                XDeleteProperty(st->dpy, c->win, st->atoms.net_wm_fullscreen_monitors);
            }
        }
        int orig_sx = c->saved_fs_x, orig_sy = c->saved_fs_y;
        int orig_sw = c->saved_fs_w, orig_sh = c->saved_fs_h;
        ClientMode orig_fs_mode = c->saved_fs_mode;
        SnapState orig_fs_snap = c->saved_fs_snap;
        unsigned int orig_fs_max = c->saved_fs_maximized;
        monitor_map_rect_relative(src, dst, orig_sx, orig_sy, orig_sw, orig_sh,
                                  &orig_sx, &orig_sy, &orig_sw, &orig_sh);
        if (orig_fs_max) {
            monitor_map_rect_relative(src, dst,
                                      c->saved_x, c->saved_y, c->saved_width, c->saved_height,
                                      &c->saved_x, &c->saved_y, &c->saved_width, &c->saved_height);
        }
        c->is_fullscreen = 0;
        ewmh_apply_fullscreen(st->dpy, c, &dst_cfg, 1);
        c->saved_fs_x = orig_sx;
        c->saved_fs_y = orig_sy;
        c->saved_fs_w = orig_sw;
        c->saved_fs_h = orig_sh;
        c->saved_fs_mode = orig_fs_mode;
        c->saved_fs_snap = orig_fs_snap;
        c->saved_fs_maximized = orig_fs_max;
    } else if (c->is_maximized) {
        int sx = c->saved_x, sy = c->saved_y, sw = c->saved_width, sh = c->saved_height;
        ClientMode sm = c->saved_mode;
        monitor_map_rect_relative(src, dst, sx, sy, sw, sh, &sx, &sy, &sw, &sh);
        c->is_maximized = 0;
        client_toggle_maximize(st->dpy, c, &dst_cfg, &st->beb4u);
        c->saved_x = sx;
        c->saved_y = sy;
        c->saved_width = sw;
        c->saved_height = sh;
        c->saved_mode = sm;
        ewmh_sync_client_state_all(st->dpy, c);
    } else {
        int nx = c->x, ny = c->y, nw = c->width, nh = c->height;
        monitor_map_rect_relative(src, dst, c->x, c->y, c->width, c->height,
                                  &nx, &ny, &nw, &nh);
        int bw = (dst_cfg.border_width > 0) ? dst_cfg.border_width : 0;
        int dwx = dst_cfg.mon_x + dst_cfg.left_inset;
        int dwy = dst_cfg.mon_y + dst_cfg.top_inset;
        int dww = dst_cfg.screen_width - dst_cfg.left_inset - dst_cfg.right_inset - 2 * bw;
        int dwh = dst_cfg.screen_height - dst_cfg.top_inset - dst_cfg.bottom_inset - 2 * bw;
        if (dww < 10) dww = 10;
        if (dwh < 10) dwh = 10;
        if (nw > dww) nw = dww;
        if (nh > dwh) nh = dwh;
        if (nx < dwx) nx = dwx;
        if (ny < dwy) ny = dwy;
        if (nx + nw > dwx + dww) nx = dwx + dww - nw;
        if (ny + nh > dwy + dwh) ny = dwy + dwh - nh;
        int def_min_w = (st->min_window_w > 0) ? st->min_window_w : 100;
        int def_min_h = (st->min_window_h > 0) ? st->min_window_h : 100;
        int fl = 0, fr = 0, ft = 0, fb = 0;
        if (c->frame != None) {
            fl = c->frame_left;
            fr = c->frame_right;
            ft = c->frame_th;
            fb = c->frame_bottom;
            if (fl <= 0 && fr <= 0 && ft <= 0 && fb <= 0) {
                beb4u_frame_extents(&st->beb4u, c, &fl, &fr, &ft, &fb);
            }
        }
        int fw = fl + fr;
        int fh = ft + fb;
        SizeLimits lim;
        client_get_size_limits_ex(st->dpy, c->win, (dww > fw ? dww - fw : 1), (dwh > fh ? dwh - fh : 1), 0, def_min_w, def_min_h, &lim);
        if (lim.min_w < 1000000) lim.min_w += fw;
        if (lim.max_w > 0 && lim.max_w < 1000000) lim.max_w += fw;
        if ((lim.base_w > 0 || lim.has_aspect) && lim.base_w < 1000000) lim.base_w += fw;
        if (lim.min_h < 1000000) lim.min_h += fh;
        if (lim.max_h > 0 && lim.max_h < 1000000) lim.max_h += fh;
        if ((lim.base_h > 0 || lim.has_aspect) && lim.base_h < 1000000) lim.base_h += fh;
        wm_compute_resize_rect_in_bounds(nx, ny, nw, nh, 0, 0,
                                         WM_MOVERESIZE_SIZE_BOTTOMRIGHT, &lim,
                                         dwx, dwy, dww, dwh,
                                         &nx, &ny, &nw, &nh);
        c->x = nx;
        c->y = ny;
        c->width = nw;
        c->height = nh;
        wm_client_sync_geometry(st, c);
        if (c->frame != None) {
            wm_send_synthetic_configure_notify(st, c);
        }
    }

    if (c->is_sticky) {
        workspace_set_client_sticky(st->dpy, c->win, 1, c->workspace);
    }
    if (c->mode == CLIENT_TILED &&
        !c->is_minimized && !c->is_fullscreen && !c->is_maximized &&
        bsp_ws_valid(c->workspace)) {
        wm_bsp_insert_on_monitor(st, c, dst_mon);
    }
    wm_reflow_all(st);
    if (!c->is_minimized && !c->ws_hidden) {
        wm_raise_client_with_transients(st, c);
        wm_set_focused_client(st, c);
    }
}

void wm_update_ewmh_client_list(WmState *st) {
    if (!st || !st->dpy || st->root == None || st->atoms.net_client_list == None) return;
    int count = 0;
    for (Client *c = st->clients; c; c = c->next) count++;
    if (count == 0) {
        XDeleteProperty(st->dpy, st->root, st->atoms.net_client_list);
        if (st->atoms.net_client_list_stacking != None) {
            XDeleteProperty(st->dpy, st->root, st->atoms.net_client_list_stacking);
        }
        return;
    }
    Window stack_wins[64];
    Window *wins = (count <= 64) ? stack_wins : malloc((size_t)count * sizeof(Window));
    if (!wins) return;
    int i = 0;
    for (Client *c = st->clients; c; c = c->next) {
        wins[i++] = c->win;
    }
    XChangeProperty(st->dpy, st->root, st->atoms.net_client_list, XA_WINDOW, 32, PropModeReplace,
                    (unsigned char *)wins, count);

    if (st->atoms.net_client_list_stacking != None) {
        int s = 0;
        Window qroot = None, qparent = None;
        Window *children = NULL;
        unsigned int nchildren = 0;
        if (XQueryTree(st->dpy, st->root, &qroot, &qparent, &children, &nchildren) && children) {
            for (unsigned int k = 0; k < nchildren; k++) {
                Client *c = client_find_by_any(st->clients, children[k]);
                if (!c || client_outer_win(c) != children[k]) continue;
                int dup = 0;
                for (int j = 0; j < s; j++) {
                    if (wins[j] == c->win) { dup = 1; break; }
                }
                if (!dup && s < count) wins[s++] = c->win;
            }
            XFree(children);
        }
        for (Client *c = st->clients; c; c = c->next) {
            int seen = 0;
            for (int j = 0; j < s; j++) {
                if (wins[j] == c->win) { seen = 1; break; }
            }
            if (!seen && s < count) wins[s++] = c->win;
        }
        XChangeProperty(st->dpy, st->root, st->atoms.net_client_list_stacking,
                        XA_WINDOW, 32, PropModeReplace, (unsigned char *)wins, s);
    }

    if (wins != stack_wins) {
        free(wins);
    }
}
