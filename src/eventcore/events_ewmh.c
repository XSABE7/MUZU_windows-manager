// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "events_internal.h"
#include "actions.h"
#include "frame.h"
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "ping.h"
#include "workspace.h"

void ev_handle_client_message(WmState *st, XEvent *ev) {
    XClientMessageEvent *cm = &ev->xclient;
    if (st->atoms.wm_protocols != None && st->atoms.net_wm_ping != None &&
        cm->format == 32 && cm->window == st->root &&
        cm->message_type == st->atoms.wm_protocols &&
        (Atom)cm->data.l[0] == st->atoms.net_wm_ping) {
        wm_ping_handle_reply(st, cm);
        return;
    }
    if (cm->message_type == st->atoms.net_active) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (c) wm_activate_client(st, c);
    } else if (cm->message_type == st->atoms.net_wm_state) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c) return;
        EwmhStateFlags flags = ewmh_parse_state_atoms(
            (Atom)cm->data.l[1], (Atom)cm->data.l[2],
            st->atoms.net_wm_state_fullscreen, st->atoms.net_wm_state_max_horz,
            st->atoms.net_wm_state_max_vert, st->atoms.net_wm_state_hidden);
        long action = cm->data.l[0];
        if (flags.has_fullscreen) {
            int want = ewmh_resolve_state_action(action, c->is_fullscreen);
            if (want != c->is_fullscreen) {
                wm_apply_fullscreen_client(st, c, want);
                c = client_find_by_any(st->clients, cm->window);
                if (!c) return;
            }
        }
        if ((flags.has_max_horz || flags.has_max_vert) &&
            c->can_fullscreen && !c->is_fullscreen) {
            int want = ewmh_resolve_state_action(action, c->is_maximized);
            if (want != c->is_maximized) {
                wm_toggle_maximize_client(st, c);
            }
        }
        if (flags.has_hidden) {
            int eff_hidden = (c->is_minimized || c->hidden_by_show_desktop) ? 1 : 0;
            int want = ewmh_resolve_state_action(action, eff_hidden);
            if (want != eff_hidden) {
                if (want) wm_minimize_client(st, c);
                else wm_activate_client(st, c);
                c = client_find_by_any(st->clients, cm->window);
                if (!c) return;
            }
        }
        EwmhExtStateFlags ext = ewmh_parse_ext_state_atoms_ex(
            (Atom)cm->data.l[1], (Atom)cm->data.l[2],
            st->atoms.net_wm_state_above, st->atoms.net_wm_state_below,
            st->atoms.net_wm_state_sticky, st->atoms.net_wm_state_demands_attention,
            st->atoms.net_wm_state_skip_taskbar, st->atoms.net_wm_state_skip_pager,
            st->atoms.net_wm_state_modal);
        int state_changed = 0;
        int restack_needed = 0;
        int reflow_needed = 0;
        if (ext.has_above || ext.has_below) {
            int want_above = ext.has_above ? ewmh_resolve_state_action(action, c->is_above) : (int)c->is_above;
            int want_below = ext.has_below ? ewmh_resolve_state_action(action, c->is_below) : (int)c->is_below;
            int prev_above = (int)c->is_above;
            int prev_below = (int)c->is_below;
            if (ext.has_above && want_above && !ext.has_below) want_below = 0;
            if (ext.has_below && want_below && !ext.has_above) want_above = 0;
            ewmh_apply_layer_state(c, want_above, want_below);
            if (prev_above != (int)c->is_above || prev_below != (int)c->is_below) {
                state_changed = 1;
                restack_needed = 1;
            }
        }
        if (ext.has_sticky) {
            int want = ewmh_resolve_state_action(action, c->is_sticky);
            if (want != (int)c->is_sticky) {
                c->is_sticky = (unsigned int)want;
                workspace_set_client_sticky(st->dpy, c->win, c->is_sticky, c->workspace);
                workspace_set_slide_hint(st->dpy, client_outer_win(c), NULL);
                if (c->is_sticky) {
                    int mon_idx = wm_client_monitor_idx(st, c);
                    int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                    if (c->mode == CLIENT_TILED &&
                        !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                        for (int ws = 0; ws < ws_limit; ws++) {
                            bsp_tree_remove(&st->bsp_trees[mon_idx][ws], c->win);
                            bsp_tree_insert(&st->bsp_trees[mon_idx][ws], c->win, None, BSP_PRESEL_NONE, 0.5);
                        }
                        reflow_needed = 1;
                        restack_needed = 1;
                    }
                    if (c->ws_hidden) {
                        c->ws_hidden = 0;
                        if (!c->is_minimized) {
                            if (c->frame != None && c->win != None) {
                                XMapWindow(st->dpy, c->win);
                            }
                            Window outer = client_outer_win(c);
                            if (outer != None) XMapWindow(st->dpy, outer);
                            restack_needed = 1;
                        }
                    }
                } else {
                    if (c->mode == CLIENT_TILED &&
                        !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                        int mon_idx = wm_client_monitor_idx(st, c);
                        wm_bsp_remove_client(st, c);
                        if (c->workspace >= 0 && c->workspace < MAX_WORKSPACE_COUNT) {
                            bsp_tree_insert(&st->bsp_trees[mon_idx][c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
                        }
                        reflow_needed = 1;
                        restack_needed = 1;
                    }
                    if (c->workspace != st->cfg.current_workspace) {
                        c->ws_hidden = 1;
                        if (!c->is_minimized) {
                            Window outer = client_outer_win(c);
                            if (outer != None) {
                                if (c->frame == None) c->ignore_unmap++;
                                XUnmapWindow(st->dpy, outer);
                            }
                        }
                        if (c->is_focused) {
                            Client *next_focus = NULL;
                            for (Client *curr = st->clients; curr; curr = curr->next) {
                                if (curr != c && !client_is_hidden(curr) &&
                                    (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
                                    next_focus = curr;
                                    break;
                                }
                            }
                            wm_set_focused_client(st, next_focus);
                        }
                        restack_needed = 1;
                    }
                }
                state_changed = 1;
            }
        }
        if (ext.has_demands_attention) {
            int cur_eff = (c->demands_attention || c->is_urgent);
            int raw_want = ewmh_resolve_state_action(action, cur_eff);
            int want = ewmh_should_mark_attention(c, raw_want);
            if (!want) {
                if (cur_eff) {
                    c->demands_attention = 0;
                    c->is_urgent = 0;
                    state_changed = 1;
                }
            } else if (!c->demands_attention) {
                c->demands_attention = 1;
                state_changed = 1;
            }
        }
        if (ext.has_skip_taskbar) {
            int want = ewmh_resolve_state_action(action, c->skip_taskbar);
            if (want != (int)c->skip_taskbar) {
                c->skip_taskbar = (unsigned int)want;
                state_changed = 1;
            }
        }
        if (ext.has_skip_pager) {
            int want = ewmh_resolve_state_action(action, c->skip_pager);
            if (want != (int)c->skip_pager) {
                c->skip_pager = (unsigned int)want;
                state_changed = 1;
            }
        }
        if (ext.has_modal) {
            int want = ewmh_resolve_state_action(action, c->is_modal);
            if (want != (int)c->is_modal) {
                c->is_modal = (unsigned int)want;
                state_changed = 1;
                restack_needed = 1;
            }
        }
        if (state_changed) {
            ewmh_sync_client_state_all(st->dpy, c);
        }
        if (reflow_needed) {
            wm_reflow_all(st);
        }
        if (restack_needed) {
            wm_restack_layers(st);
        }
        if (ext.has_modal && c->is_modal && !client_is_hidden(c)) {
            wm_set_focused_client(st, c);
        }
        if ((Atom)cm->data.l[1] == st->atoms.net_wm_state_shaded ||
            (Atom)cm->data.l[2] == st->atoms.net_wm_state_shaded) {
            int want_shade = ewmh_resolve_state_action(action, c->is_shaded);
            wm_set_client_shaded(st, c, want_shade);
        }
    } else if (cm->message_type == st->atoms.net_wm_fullscreen_monitors) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c) return;
        int idxs[4] = {
            ev_clamp_int_range(cm->data.l[0], -1, 1024),
            ev_clamp_int_range(cm->data.l[1], -1, 1024),
            ev_clamp_int_range(cm->data.l[2], -1, 1024),
            ev_clamp_int_range(cm->data.l[3], -1, 1024)
        };
        wm_apply_fullscreen_monitors(st, c, idxs);
    } else if (cm->message_type == st->atoms.net_showing_desktop) {
        wm_set_showing_desktop(st, cm->data.l[0] != 0);
    } else if (cm->message_type == st->atoms.net_restack_window) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c) return;
        Window sibling = (Window)cm->data.l[1];
        int detail = (int)cm->data.l[2];
        wm_restack_client_relative(st, c, sibling, detail);
    } else if (cm->message_type == st->atoms.wm_change_state) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (c) {
            long state_req = cm->data.l[0];
            if (state_req == IconicState && !c->is_minimized) {
                wm_minimize_client(st, c);
            } else if (state_req == NormalState && c->is_minimized) {
                wm_activate_client(st, c);
            }
        }
    } else if (cm->message_type == st->atoms.net_wm_moveresize) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c) return;
        int dir = (int)cm->data.l[2];
        if (dir == WM_MOVERESIZE_CANCEL) {
            if (wm_drag_should_cancel(&st->drag, c)) {
                wm_cancel_active_drag(st);
            }
        } else if (st->drag.client == NULL && ewmh_can_drag_client(c) &&
                   !c->is_minimized && !c->ws_hidden &&
                   (c->is_sticky || c->workspace == st->cfg.current_workspace)) {
            int sx = ev_clamp_int_range(cm->data.l[0], -32768, 32768);
            int sy = ev_clamp_int_range(cm->data.l[1], -32768, 32768);
            if (sx == 0 && sy == 0) {
                Window qrr = None, qcr = None;
                int qwx = 0, qwy = 0;
                unsigned int qmask = 0;
                XQueryPointer(st->dpy, st->root, &qrr, &qcr, &sx, &sy, &qwx, &qwy, &qmask);
            }
            if (dir == WM_MOVERESIZE_MOVE) {
                wm_set_focused_client(st, c);
                wm_raise_client_with_transients(st, c);
                muzu_client_move(st, c, ev);
            } else if (dir >= WM_MOVERESIZE_SIZE_TOPLEFT &&
                       dir <= WM_MOVERESIZE_SIZE_LEFT && c->can_resize && !c->is_shaded) {
                wm_set_focused_client(st, c);
                wm_raise_client_with_transients(st, c);
                wm_start_client_drag(st, c, 1, dir, sx, sy);
            }
        }
    } else if (cm->message_type == st->atoms.net_moveresize_window) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c || !ewmh_allows_client_configure(c)) return;
        long flags = cm->data.l[0];
        int req_x = (int)cm->data.l[1];
        int req_y = (int)cm->data.l[2];
        int req_w = (int)cm->data.l[3];
        int req_h = (int)cm->data.l[4];

        int win_gravity = NorthWestGravity;
        XSizeHints hints;
        long supplied = 0;
        if (XGetWMNormalHints(st->dpy, c->win, &hints, &supplied) &&
            (hints.flags & PWinGravity)) {
            win_gravity = hints.win_gravity;
        }
        SizeLimits lim;
        int wx = 0, wy = 0, ww = 0, wh = 0;
        ev_compute_client_size_limits_and_workarea(st, c, &wx, &wy, &ww, &wh, &lim);
        int fl = 0, fr = 0, ft = 0, fb = 0;
        ev_get_client_frame_extents_cached(st, c, &fl, &fr, &ft, &fb);
        int nx = c->x, ny = c->y, nw = c->width, nh = c->height;
        ewmh_resolve_moveresize_window_rect(flags, win_gravity,
                                            req_x, req_y, req_w, req_h,
                                            c->x, c->y, c->width, c->height,
                                            fl, fr, ft, fb,
                                            &lim, wx, wy, ww, wh,
                                            &nx, &ny, &nw, &nh);
        c->x = nx;
        c->y = ny;
        c->width = nw;
        if (!c->is_shaded) {
            c->height = nh;
        }
        wm_client_sync_geometry(st, c);
        wm_send_synthetic_configure_notify(st, c);
    } else if (cm->message_type == st->atoms.net_request_frame_extents) {
        Window target = cm->window;
        if (target == None) return;
        Client *c = client_find_by_any(st->clients, target);
        int fl = 0, fr = 0, ft = 0, fb = 0;
        if (c) {
            if (c->frame != None && !c->is_fullscreen) {
                ev_get_client_frame_extents_cached(st, c, &fl, &fr, &ft, &fb);
            }
            ewmh_set_frame_extents(st->dpy, c->win, fl, fr, ft, fb);
        } else {
            WindowType wt = client_get_window_type(st->dpy, target);
            if (client_should_manage_as_normal(wt)) {
                Client probe;
                memset(&probe, 0, sizeof(probe));
                probe.win = target;
                probe.is_csd = (unsigned int)client_is_csd(st->dpy, target);
                probe.is_splash = (wt == WIN_TYPE_SPLASH) ? 1U : 0U;
                beb4u_frame_extents(&st->beb4u, &probe, &fl, &fr, &ft, &fb);
            }
            ewmh_set_frame_extents(st->dpy, target, fl, fr, ft, fb);
        }
    } else if (cm->message_type == st->atoms.net_close_window) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (c) wm_close_client(st, c);
    } else if (cm->message_type == st->atoms.net_cur_desktop) {
        int target_ws = ewmh_parse_desktop_index(cm->data.l[0], st->num_workspaces);
        if (target_ws >= 0) wm_switch_to_workspace(st, target_ws);
    } else if (cm->message_type == st->atoms.net_wm_desktop) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (!c) return;
        if (ewmh_is_sticky_desktop_value(cm->data.l[0])) {
            if (!c->is_sticky) {
                c->is_sticky = 1;
                workspace_set_client_sticky(st->dpy, c->win, 1, c->workspace);
                workspace_set_slide_hint(st->dpy, client_outer_win(c), NULL);
                if (c->mode == CLIENT_TILED &&
                    !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                    int mon_idx = wm_client_monitor_idx(st, c);
                    int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                    for (int ws = 0; ws < ws_limit; ws++) {
                        bsp_tree_remove(&st->bsp_trees[mon_idx][ws], c->win);
                        bsp_tree_insert(&st->bsp_trees[mon_idx][ws], c->win, None, BSP_PRESEL_NONE, 0.5);
                    }
                }
                if (c->ws_hidden) {
                    c->ws_hidden = 0;
                    if (!c->is_minimized) {
                        if (c->frame != None && c->win != None) {
                            XMapWindow(st->dpy, c->win);
                        }
                        Window outer = client_outer_win(c);
                        if (outer != None) XMapWindow(st->dpy, outer);
                        wm_restack_layers(st);
                    }
                }
                wm_reflow_all(st);
                ewmh_sync_client_state_all(st->dpy, c);
            }
        } else {
            int target_ws = ewmh_parse_desktop_index(cm->data.l[0], st->num_workspaces);
            if (target_ws >= 0) {
                wm_move_client_to_workspace(st, c, target_ws);
            }
        }
    } else if (cm->message_type == st->atoms.net_startup_info_begin ||
               cm->message_type == st->atoms.net_startup_info) {
        sn_handle_client_message(st, cm);
    }
}

