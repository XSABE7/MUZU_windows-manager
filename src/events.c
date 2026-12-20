// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/sync.h>
#include "events.h"
#include "actions.h"
#include "frame.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"

static unsigned long long monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)(ts.tv_nsec / 1000000L);
}

static Atom cached_wm_protocols(Display *dpy) {
    static Display *s_dpy = NULL;
    static Atom s_atom = None;
    if (s_dpy != dpy) {
        s_dpy = dpy;
        s_atom = dpy ? XInternAtom(dpy, "WM_PROTOCOLS", False) : None;
    }
    return s_atom;
}

static int client_advertises_protocol(Display *dpy, Window win, Atom target) {
    if (!dpy || win == None || target == None) return 0;
    Atom *protocols = NULL;
    int count = 0;
    int found = 0;
    if (XGetWMProtocols(dpy, win, &protocols, &count) && protocols) {
        found = client_protocols_contain(protocols, count, target);
        XFree(protocols);
    }
    return found;
}

static Client *find_focused_in_current_ws(WmState *st) {
    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_focused && !c->is_minimized &&
            (c->workspace == st->cfg.current_workspace || c->is_sticky)) {
            return c;
        }
    }
    return NULL;
}

static void handle_key_press(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xkey.time;

    if (st->alttab.is_visible) {
        KeySym sym = XLookupKeysym(&ev->xkey, 0);
        if (sym == XK_Escape) {
            XUngrabKeyboard(st->dpy, CurrentTime);
            alttab_hide(st->dpy, &st->alttab);
            return;
        }
        if (sym == XK_Tab) {
            if (ev->xkey.state & ShiftMask) alttab_select_prev(&st->alttab);
            else alttab_select_next(&st->alttab);
            alttab_render(st->dpy, &st->alttab);
            return;
        }
        if (sym == XK_grave || sym == XK_asciitilde) {
            if (ev->xkey.state & ShiftMask) alttab_select_prev_win(&st->alttab);
            else alttab_select_next_win(&st->alttab);
            alttab_render(st->dpy, &st->alttab);
            return;
        }
        if (sym == XK_Left) {
            alttab_select_prev(&st->alttab);
            alttab_render(st->dpy, &st->alttab);
            return;
        }
        if (sym == XK_Right) {
            alttab_select_next(&st->alttab);
            alttab_render(st->dpy, &st->alttab);
            return;
        }
        if (sym == XK_Return || sym == XK_KP_Enter) {
            XUngrabKeyboard(st->dpy, CurrentTime);
            Window sel_win = alttab_get_selected_window(&st->alttab);
            alttab_hide(st->dpy, &st->alttab);
            if (sel_win != None) {
                Client *target_c = client_find_by_any(st->clients, sel_win);
                wm_activate_client(st, target_c);
            }
            return;
        }
    }

    if (st->desktop_menu.is_visible) {
        KeySym sym = XLookupKeysym(&ev->xkey, 0);
        if (sym == XK_Escape) {
            wm_dismiss_desktop_menu(st);
            return;
        }
    }

    KeySym sym = XLookupKeysym(&ev->xkey, 0);
    unsigned int mods = ev->xkey.state & (Mod1Mask | Mod4Mask | ControlMask | ShiftMask);

    if (st->alttab_enabled && (ev->xkey.state & Mod1Mask) &&
        (sym == XK_Tab || sym == XK_grave || sym == XK_asciitilde)) {
        if (st->desktop_menu.is_visible) {
            wm_dismiss_desktop_menu(st);
        }
        int same_app = (sym == XK_grave || sym == XK_asciitilde);
        wm_start_alttab_switcher(st, same_app, (ev->xkey.state & ShiftMask) != 0);
        return;
    }

    // Super + 1..0: Call back / focus window slot 1-10
    if ((mods & Mod4Mask) && !(mods & (Mod1Mask | ControlMask | ShiftMask))) {
        int slot = 0;
        if (sym >= XK_1 && sym <= XK_9) {
            slot = (int)(sym - XK_1 + 1);
        } else if (sym == XK_0) {
            slot = 10;
        }
        if (slot > 0) {
            wm_client_call_back_slot(st, slot);
            return;
        }

        // Super + X / M / Z on focused window
        Client *focused_win = find_focused_in_current_ws(st);
        if (sym == XK_x || sym == XK_X) {
            if (focused_win) {
                client_close(st->dpy, focused_win->win);
                return;
            }
        } else if (sym == XK_m || sym == XK_M) {
            if (focused_win && focused_win->can_fullscreen && !focused_win->is_fullscreen) {
                wm_toggle_maximize_client(st, focused_win);
                return;
            }
        } else if (sym == XK_z || sym == XK_Z) {
            if (focused_win) {
                wm_minimize_client(st, focused_win);
                return;
            }
        }
    }

    if (st->tiling_mode_enabled && mods == ControlMask && (sym == XK_Left || sym == XK_Right)) {
        Client *focused_ctrl = find_focused_in_current_ws(st);
        if (focused_ctrl && focused_ctrl->can_fullscreen) {
            wm_bsp_place_client_snap(st, focused_ctrl, (sym == XK_Left) ? SNAP_LEFT : SNAP_RIGHT);
            wm_reflow_all(st);
        }
        return;
    }

    const ShortcutBinding *b = shortcuts_match_event(&st->sc, ev->xkey.state, sym);
    if (!b) return;
    Client *focused = find_focused_in_current_ws(st);

    switch (b->type) {
        case SHORTCUT_ACT_TILE_LEFT:
            if (focused && focused->can_fullscreen) {
                wm_bsp_place_client_snap(st, focused, SNAP_LEFT);
                wm_reflow_all(st);
            }
            break;
        case SHORTCUT_ACT_TILE_RIGHT:
            if (focused && focused->can_fullscreen) {
                wm_bsp_place_client_snap(st, focused, SNAP_RIGHT);
                wm_reflow_all(st);
            }
            break;
        case SHORTCUT_ACT_MAXIMIZE:
            if (focused && focused->can_fullscreen && !focused->is_fullscreen) {
                wm_toggle_maximize_client(st, focused);
            }
            break;
        case SHORTCUT_ACT_FULLSCREEN:
            if (focused && focused->can_fullscreen) {
                wm_apply_fullscreen_client(st, focused, !focused->is_fullscreen);
            }
            break;
        case SHORTCUT_ACT_FLOAT:
            if (focused) {
                wm_bsp_remove_client(st, focused);
                focused->mode = CLIENT_FLOATING;
                focused->snap_state = SNAP_NONE;
                wm_reflow_all(st);
            }
            break;
        case SHORTCUT_ACT_TOGGLE_TILING_MODE:
            wm_toggle_tiling_mode(st);
            break;
        case SHORTCUT_ACT_FREE_MOVE_LEFT:
            if (st->tiling_mode_enabled && focused) wm_free_move_client(st, focused, -32, 0);
            break;
        case SHORTCUT_ACT_FREE_MOVE_RIGHT:
            if (st->tiling_mode_enabled && focused) wm_free_move_client(st, focused, 32, 0);
            break;
        case SHORTCUT_ACT_FREE_MOVE_UP:
            if (st->tiling_mode_enabled && focused) wm_free_move_client(st, focused, 0, -32);
            break;
        case SHORTCUT_ACT_FREE_MOVE_DOWN:
            if (st->tiling_mode_enabled && focused) wm_free_move_client(st, focused, 0, 32);
            break;
        case SHORTCUT_ACT_CLOSE:
            if (focused) client_close(st->dpy, focused->win);
            break;
        case SHORTCUT_ACT_MINIMIZE:
            if (focused) wm_minimize_client(st, focused);
            break;
        case SHORTCUT_ACT_LOGOUT:
            st->should_quit = 1;
            break;
        case SHORTCUT_ACT_WS_SWITCH:
            wm_switch_to_workspace(st, b->target_ws);
            break;
        case SHORTCUT_ACT_WS_MOVE:
            if (focused) wm_move_client_to_workspace(st, focused, b->target_ws);
            break;
        case SHORTCUT_ACT_WS_NEXT:
            wm_switch_to_workspace(st, (st->cfg.current_workspace + 1) % st->num_workspaces);
            break;
        case SHORTCUT_ACT_WS_PREV:
            wm_switch_to_workspace(st, (st->cfg.current_workspace + st->num_workspaces - 1) % st->num_workspaces);
            break;
        case SHORTCUT_ACT_MON_FOCUS_NEXT:
            wm_focus_monitor_step(st, 1);
            break;
        case SHORTCUT_ACT_MON_FOCUS_PREV:
            wm_focus_monitor_step(st, -1);
            break;
        case SHORTCUT_ACT_MON_MOVE_NEXT:
            if (focused) wm_move_client_to_monitor_step(st, focused, 1);
            break;
        case SHORTCUT_ACT_MON_MOVE_PREV:
            if (focused) wm_move_client_to_monitor_step(st, focused, -1);
            break;
        case SHORTCUT_ACT_LAUNCHER:
            wm_spawn_launcher();
            break;
        case SHORTCUT_ACT_LAYOUT_NEXT:
            wm_cycle_global_xkb_group(st);
            break;
        case SHORTCUT_ACT_EXEC:
            if (strcmp(b->exec_cmd, "wezterm") == 0) {
                wm_spawn_terminal();
            } else {
                config_spawn_command(b->exec_cmd);
            }
            break;
        default:
            break;
    }
}

static void handle_key_release(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xkey.time;
    KeySym rsym = XLookupKeysym(&ev->xkey, 0);
    if (st->alttab.is_visible && (rsym == XK_Alt_L || rsym == XK_Alt_R ||
                                  rsym == XK_Meta_L || rsym == XK_Meta_R)) {
        XUngrabKeyboard(st->dpy, CurrentTime);
        Window sel_win = alttab_get_selected_window(&st->alttab);
        alttab_hide(st->dpy, &st->alttab);
        if (sel_win != None) {
            Client *target_c = client_find_by_any(st->clients, sel_win);
            wm_activate_client(st, target_c);
        }
    }
}

static void handle_map_request(WmState *st, XEvent *ev) {
    Window w = ev->xmaprequest.window;
    if (w == st->desktop_menu.win || w == st->snap_preview.win ||
        (st->alttab.win != None && w == st->alttab.win)) {
        XMapWindow(st->dpy, w);
        return;
    }
    StrutPartial sp;
    if (strut_read_window_property(st->dpy, w, &sp)) {
        strut_list_add_or_update(&st->strut_list, w, &sp);
        XSelectInput(st->dpy, w, PropertyChangeMask | StructureNotifyMask);
        wm_refresh_struts_and_workarea(st);
        XMapWindow(st->dpy, w);
        wm_reflow_all(st);
    } else {
        wm_client_manage(st, w);
    }
}

static void compute_client_size_limits_and_workarea(WmState *st, const Client *c,
                                                    int *out_wx, int *out_wy,
                                                    int *out_ww, int *out_wh,
                                                    SizeLimits *out) {
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    int bw = (mon_cfg.border_width > 0) ? mon_cfg.border_width : 0;
    int work_x = mon_cfg.mon_x + mon_cfg.left_inset;
    int work_y = mon_cfg.mon_y + mon_cfg.top_inset;
    int work_w = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset - 2 * bw;
    int work_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * bw;
    if (work_w < 100) work_w = 100;
    if (work_h < 100) work_h = 100;
    int def_min_w = (st->min_window_w > 0) ? st->min_window_w : 100;
    int def_min_h = (st->min_window_h > 0) ? st->min_window_h : 100;
    client_get_size_limits_ex(st->dpy, c->win, work_w, work_h, 0, def_min_w, def_min_h, out);
    if (out_wx) *out_wx = work_x;
    if (out_wy) *out_wy = work_y;
    if (out_ww) *out_ww = work_w;
    if (out_wh) *out_wh = work_h;
}

static void handle_configure_request(WmState *st, XEvent *ev) {
    XConfigureRequestEvent *cre = &ev->xconfigurerequest;
    Client *c = client_find(st->clients, cre->window);
    if (ewmh_allows_client_configure(c)) {
        SizeLimits lim;
        int work_x = 0, work_y = 0, work_w = 0, work_h = 0;
        compute_client_size_limits_and_workarea(st, c, &work_x, &work_y, &work_w, &work_h, &lim);
        if (cre->value_mask & CWX) c->x = cre->x;
        if (cre->value_mask & CWY) c->y = cre->y;
        if (cre->value_mask & CWWidth) {
            int req_w = cre->width;
            int max_w = lim.max_w;
            if (work_w > 0 && c->x + max_w > work_x + work_w) {
                int edge_w = (work_x + work_w) - c->x;
                if (edge_w < lim.min_w) edge_w = lim.min_w;
                if (edge_w < max_w) max_w = edge_w;
            }
            if (req_w < lim.min_w) req_w = lim.min_w;
            if (req_w > max_w) req_w = max_w;
            c->width = req_w;
        }
        if (cre->value_mask & CWHeight) {
            int req_h = cre->height;
            int max_h = lim.max_h;
            if (work_h > 0 && c->y + max_h > work_y + work_h) {
                int edge_h = (work_y + work_h) - c->y;
                if (edge_h < lim.min_h) edge_h = lim.min_h;
                if (edge_h < max_h) max_h = edge_h;
            }
            if (req_h < lim.min_h) req_h = lim.min_h;
            if (req_h > max_h) req_h = max_h;
            c->height = req_h;
        }
        wm_client_sync_geometry(st, c);
        if (c->frame != None) {
            wm_send_synthetic_configure_notify(st, c);
        }
    } else if (c) {
        wm_send_synthetic_configure_notify(st, c);
    } else {
        XWindowChanges wc;
        wc.x = cre->x; wc.y = cre->y;
        wc.width = cre->width; wc.height = cre->height;
        wc.border_width = cre->border_width;
        wc.sibling = cre->above;
        wc.stack_mode = cre->detail;
        XConfigureWindow(st->dpy, cre->window, cre->value_mask, &wc);
    }
}

static void handle_unmap_or_destroy(WmState *st, XEvent *ev) {
    Window w = (ev->type == DestroyNotify) ? ev->xdestroywindow.window : ev->xunmap.window;
    if (w == st->desktop_menu.win || w == st->snap_preview.win ||
        (st->alttab.win != None && w == st->alttab.win)) {
        return;
    }
    Client *c = client_find_by_any(st->clients, w);
    if (c) {
        if (c->frame != None && w == c->frame) {
            return;
        }
        if (ev->type == UnmapNotify) {
            if (!ev->xunmap.send_event && ev->xunmap.event != c->win) {
                return;
            }
            if (!ev->xunmap.send_event && c->ignore_unmap > 0) {
                c->ignore_unmap--;
                return;
            }
            if (c->is_minimized || c->ws_hidden ||
                (!c->is_sticky && c->workspace != st->cfg.current_workspace)) {
                return;
            }
        }
        wm_client_teardown(st, c->win);
        if (st->alttab.is_visible) {
            alttab_populate_workspace(st->dpy, &st->alttab, st->clients, st->cfg.current_workspace);
            if (st->alttab.app_count == 0) {
                XUngrabKeyboard(st->dpy, CurrentTime);
                alttab_hide(st->dpy, &st->alttab);
            } else {
                if (st->alttab.selected_idx >= st->alttab.app_count) {
                    st->alttab.selected_idx = st->alttab.app_count - 1;
                }
                alttab_render(st->dpy, &st->alttab);
            }
        }
    } else {
        strut_list_remove(&st->strut_list, w);
        wm_refresh_struts_and_workarea(st);
        wm_reflow_all(st);
    }
}

static void apply_settings_reload(WmState *st) {
    st->cfg.master_count = config_get_master_count();
    int new_ws_count = config_get_workspace_count();
    if (new_ws_count != st->num_workspaces) {
        st->num_workspaces = new_ws_count;
        for (Client *curr = st->clients; curr; curr = curr->next) {
            if (curr->workspace >= st->num_workspaces) {
                int old_ws = curr->workspace;
                curr->workspace = st->num_workspaces - 1;
                if (old_ws >= 0 && old_ws < MAX_WORKSPACE_COUNT) {
                    bsp_tree_remove(&st->bsp_trees[old_ws], curr->win);
                }
                if (st->tiling_mode_enabled && curr->mode == CLIENT_TILED &&
                    !curr->is_minimized && !curr->is_fullscreen && !curr->is_maximized &&
                    curr->workspace >= 0 && curr->workspace < MAX_WORKSPACE_COUNT) {
                    bsp_tree_insert(&st->bsp_trees[curr->workspace], curr->win, None, BSP_PRESEL_NONE, 0.5);
                }
                workspace_set_client_sticky(st->dpy, curr->win, curr->is_sticky, curr->workspace);
                if (curr->workspace == st->cfg.current_workspace && curr->ws_hidden) {
                    curr->ws_hidden = 0;
                    if (!curr->is_minimized) {
                        if (curr->frame != None && curr->win != None) {
                            XMapWindow(st->dpy, curr->win);
                        }
                        if (client_outer_win(curr) != None) {
                            workspace_set_slide_hint(st->dpy, client_outer_win(curr), NULL);
                            XMapWindow(st->dpy, client_outer_win(curr));
                        }
                    }
                }
            }
        }
        if (st->cfg.current_workspace >= st->num_workspaces) {
            wm_switch_to_workspace(st, st->num_workspaces - 1);
        } else {
            workspace_publish_ewmh(st->dpy, st->root, st->num_workspaces, st->cfg.current_workspace);
        }
        wm_refresh_struts_and_workarea(st);
    }
    int new_alttab = config_is_alttab_enabled();
    if (new_alttab != st->alttab_enabled) {
        st->alttab_enabled = new_alttab;
        wm_grab_alttab_keys(st, st->alttab_enabled);
        if (!st->alttab_enabled && st->alttab.is_visible) {
            XUngrabKeyboard(st->dpy, CurrentTime);
            alttab_hide(st->dpy, &st->alttab);
        }
    }
    wm_load_appearance_settings(st);
    st->new_window_behavior = config_get_new_window_behavior();
    config_rules_load_window_rules(&st->rules);
    if (st->tiling_mode_enabled) {
        wm_grab_tiling_mode_keys(st, 0);
    }
    XUngrabKey(st->dpy, AnyKey, AnyModifier, st->root);
    shortcuts_load(&st->sc);
    shortcuts_grab_keys(st->dpy, st->root, &st->sc);
    if (st->alttab_enabled) {
        wm_grab_alttab_keys(st, 1);
    }
    if (st->tiling_mode_enabled) {
        wm_grab_tiling_mode_keys(st, 1);
    }
    wm_apply_global_keyboard_layout(st, 0);
    for (Client *curr = st->clients; curr; curr = curr->next) {
        wm_apply_client_border(st, curr, st->cfg.border_width);
    }
    wm_reflow_all(st);
}

int wm_next_reload_timeout_ms(const WmState *st) {
    if (!st || !st->pending_settings_reload) {
        return -1;
    }
    unsigned long long now_ms = monotonic_ms();
    int rem = 0;
    if (st->last_settings_reload_ms != 0 && now_ms >= st->last_settings_reload_ms &&
        (now_ms - st->last_settings_reload_ms) < 100ULL) {
        rem = (int)(100ULL - (now_ms - st->last_settings_reload_ms));
    }
    return rem;
}

void wm_flush_pending_reloads(WmState *st) {
    if (!st || !st->pending_settings_reload) {
        return;
    }
    unsigned long long now_ms = monotonic_ms();
    if (st->last_settings_reload_ms == 0 || now_ms < st->last_settings_reload_ms ||
        (now_ms - st->last_settings_reload_ms) >= 100ULL) {
        st->pending_settings_reload = 0;
        st->last_settings_reload_ms = now_ms;
        apply_settings_reload(st);
    }
}

static void handle_property_notify(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xproperty.time;
    Atom atom = ev->xproperty.atom;
    Window w = ev->xproperty.window;

    if (w == st->root && atom == st->atoms.muzu_reload_settings) {
        unsigned long long now_ms = monotonic_ms();
        if (st->last_settings_reload_ms != 0 && now_ms >= st->last_settings_reload_ms &&
            (now_ms - st->last_settings_reload_ms) < 100ULL) {
            st->pending_settings_reload = 1;
            return;
        }
        st->pending_settings_reload = 0;
        st->last_settings_reload_ms = now_ms;
        apply_settings_reload(st);
    } else if (atom == st->atoms.net_wm_strut || atom == st->atoms.net_wm_strut_partial) {
        StrutPartial sp;
        if (strut_read_window_property(st->dpy, w, &sp)) {
            strut_list_add_or_update(&st->strut_list, w, &sp);
        } else {
            strut_list_remove(&st->strut_list, w);
        }
        wm_refresh_struts_and_workarea(st);
        wm_reflow_all(st);
    } else {
        Client *c = client_find_by_any(st->clients, w);
        if (c) {
            if (atom == XA_WM_NAME || atom == st->atoms.net_wm_name) {
                client_get_title(st->dpy, c->win, c->title, sizeof(c->title));
            } else if (atom == XA_WM_NORMAL_HINTS) {
                c->can_fullscreen = client_supports_fullscreen(st->dpy, c->win);
            } else if (w == c->win && atom == XA_WM_HINTS) {
                int urgent = ewmh_window_has_urgency_hint(st->dpy, c->win);
                int want = ewmh_should_mark_attention(c, urgent);
                if (want != (int)c->is_urgent) {
                    int prev_eff = (c->demands_attention || c->is_urgent);
                    c->is_urgent = (unsigned int)want;
                    int next_eff = (c->demands_attention || c->is_urgent);
                    if (prev_eff != next_eff) {
                        ewmh_sync_client_state_all(st->dpy, c);
                    }
                }
            } else if (w == c->win &&
                       (atom == st->atoms.motif_wm_hints || atom == st->atoms.gtk_frame_extents)) {
                c->is_csd = client_is_csd(st->dpy, c->win);
            } else if (w == c->win && atom == st->atoms.net_wm_sync_request_counter &&
                       st->has_xsync) {
                wm_sync_client_attach(st->dpy, c, st->atoms.net_wm_sync_request_counter);
            }
        }
    }
}

static void show_desktop_menu_at(WmState *st, int x_root, int y_root, int dismiss_on_fail) {
    int m = monitor_find_for_point(st->monitors, st->monitor_count, x_root, y_root);
    int mx_end = (st->monitor_count > 0) ? (st->monitors[m].x + st->monitors[m].width) : st->total_screen_w;
    int my_end = (st->monitor_count > 0) ? (st->monitors[m].y + st->monitors[m].height) : st->total_screen_h;
    menu_show(st->dpy, &st->desktop_menu, x_root, y_root, mx_end, my_end);
    if (XGrabPointer(st->dpy, st->root, True, ButtonPressMask | PointerMotionMask,
                     GrabModeAsync, GrabModeAsync, None, None, CurrentTime) != GrabSuccess) {
        if (dismiss_on_fail) {
            wm_dismiss_desktop_menu(st);
        } else {
            menu_hide(st->dpy, &st->desktop_menu);
        }
    }
}

static void handle_button_press(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xbutton.time;
    if (st->alttab.is_visible) {
        XUngrabKeyboard(st->dpy, CurrentTime);
        alttab_hide(st->dpy, &st->alttab);
    }

    if (st->desktop_menu.is_visible) {
        if (ev->xbutton.window == st->desktop_menu.win) {
            menu_handle_click(st->dpy, &st->desktop_menu, ev->xbutton.button, ev->xbutton.x, ev->xbutton.y);
            wm_dismiss_desktop_menu(st);
        } else {
            wm_dismiss_desktop_menu(st);
            if (ev->xbutton.button == Button3 && st->desktop_menu_enabled) {
                show_desktop_menu_at(st, ev->xbutton.x_root, ev->xbutton.y_root, 1);
            }
        }
        return;
    }

    if (ev->xbutton.window == st->root && ev->xbutton.button == Button3) {
        if (st->desktop_menu_enabled) {
            show_desktop_menu_at(st, ev->xbutton.x_root, ev->xbutton.y_root, 0);
        }
        return;
    }

    Client *c = client_find_by_any(st->clients, ev->xbutton.window);
    if (!c) return;

    wm_set_focused_client(st, c);
    wm_raise_client_with_transients(st, c);

    if (c->frame != None && ev->xbutton.window == c->frame) {
        if ((ev->xbutton.state & Mod4Mask) && ewmh_can_drag_client(c)) {
            if (ev->xbutton.button == Button1) {
                wm_start_client_drag(st, c, 0, WM_MOVERESIZE_MOVE,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            } else if (ev->xbutton.button == Button3 && c->can_fullscreen) {
                wm_start_client_drag(st, c, 1, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            }
        }
    } else if (ev->xbutton.window == c->win) {
        if ((ev->xbutton.state & Mod4Mask) && ewmh_can_drag_client(c)) {
            if (ev->xbutton.button == Button1) {
                wm_start_client_drag(st, c, 0, WM_MOVERESIZE_MOVE,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            } else if (ev->xbutton.button == Button3 && c->can_fullscreen) {
                wm_start_client_drag(st, c, 1, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            }
        } else {
            XAllowEvents(st->dpy, ReplayPointer, ev->xbutton.time);
        }
    }
}

static void handle_leave_notify(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xcrossing.time;
}

static void handle_enter_notify(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xcrossing.time;
    Client *c = client_find_by_any(st->clients, ev->xcrossing.window);
    if (wm_should_focus_on_enter(st->focus_follows_mouse_enabled,
                                 ev->xcrossing.mode,
                                 ev->xcrossing.detail,
                                 st->drag.client != NULL,
                                 st->desktop_menu.is_visible,
                                 st->alttab.is_visible,
                                 c,
                                 st->cfg.current_workspace)) {
        wm_set_focused_client(st, c);
    }
}

static void handle_motion_notify(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xmotion.time;
    if (st->desktop_menu.is_visible) {
        if (ev->xmotion.window == st->desktop_menu.win) {
            menu_handle_motion(st->dpy, &st->desktop_menu, ev->xmotion.x, ev->xmotion.y);
        } else if (st->desktop_menu.hover_idx != -1) {
            st->desktop_menu.hover_idx = -1;
            menu_render(st->dpy, &st->desktop_menu);
        }
        return;
    }

    if (st->drag.client) {
        int dx = ev->xmotion.x_root - st->drag.start_x;
        int dy = ev->xmotion.y_root - st->drag.start_y;
        if (st->drag.is_resize) {
            if (wm_drag_prepare_resize(st->drag.client)) {
                wm_bsp_remove_client(st, st->drag.client);
                ewmh_sync_client_state_all(st->dpy, st->drag.client);
                wm_reflow_all(st);
            }
            SizeLimits lim;
            int work_x = 0, work_y = 0, work_w = 0, work_h = 0;
            compute_client_size_limits_and_workarea(st, st->drag.client,
                                                    &work_x, &work_y, &work_w, &work_h, &lim);
            int nx = st->drag.client->x, ny = st->drag.client->y;
            int nw = st->drag.client->width, nh = st->drag.client->height;
            wm_compute_resize_rect_in_bounds(st->drag.orig_x, st->drag.orig_y,
                                             st->drag.orig_w, st->drag.orig_h,
                                             dx, dy, st->drag.resize_dir, &lim,
                                             work_x, work_y, work_w, work_h,
                                             &nx, &ny, &nw, &nh);
            Client *rc = st->drag.client;
            int geom_changed = (nx != rc->x || ny != rc->y || nw != rc->width || nh != rc->height);
            rc->x = nx;
            rc->y = ny;
            rc->width = nw;
            rc->height = nh;
            if (geom_changed && st->has_xsync && rc->sync_counter != None && rc->sync_alarm != None) {
                unsigned long long now_ms = monotonic_ms();
                if ((!rc->sync_pending || wm_sync_is_timed_out(now_ms, rc->sync_deadline_ms)) &&
                    client_advertises_protocol(st->dpy, rc->win, st->atoms.net_wm_sync_request)) {
                    wm_sync_client_send_request(st->dpy, rc,
                                                cached_wm_protocols(st->dpy),
                                                st->atoms.net_wm_sync_request,
                                                ev->xmotion.time,
                                                now_ms, WM_SYNC_TIMEOUT_MS);
                }
            }
            wm_client_sync_geometry(st, rc);
            if (rc->frame != None) {
                wm_send_synthetic_configure_notify(st, rc);
            }
        } else if (abs(dx) > 4 || abs(dy) > 4) {
            if (ewmh_begin_move_clears_maximized(st->drag.client)) {
                ewmh_sync_client_state_all(st->dpy, st->drag.client);
            }
            if (st->drag.client->mode == CLIENT_TILED) {
                wm_bsp_remove_client(st, st->drag.client);
                st->drag.client->mode = CLIENT_FLOATING;
                st->drag.client->snap_state = SNAP_NONE;
                wm_reflow_all(st);
            }
            st->drag.client->x = st->drag.orig_x + dx;
            st->drag.client->y = st->drag.orig_y + dy;
            XMoveWindow(st->dpy, client_outer_win(st->drag.client),
                        st->drag.client->x, st->drag.client->y);
            if (st->drag.client->frame != None) {
                wm_send_synthetic_configure_notify(st, st->drag.client);
            }

            if (st->drag.client->can_fullscreen) {
                int m = monitor_find_for_point(st->monitors, st->monitor_count,
                                               ev->xmotion.x_root, ev->xmotion.y_root);
                Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
                    : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                                 st->cfg.left_inset, st->cfg.right_inset,
                                 st->cfg.top_inset, st->cfg.bottom_inset, 1 };
                int fine_mode = ((ev->xmotion.state & ShiftMask) != 0);
                SnapState snap = fine_mode
                    ? snap_preview_detect_zone_fine_in_monitor(
                        ev->xmotion.x_root, ev->xmotion.y_root,
                        mon.x, mon.y, mon.width, mon.height,
                        mon.top_inset, mon.bottom_inset, SNAP_THRESHOLD)
                    : snap_preview_detect_zone_in_monitor(
                        ev->xmotion.x_root, ev->xmotion.y_root,
                        mon.x, mon.y, mon.width, mon.height,
                        mon.top_inset, SNAP_THRESHOLD);
                snap_preview_update_in_monitor(
                    st->dpy, &st->snap_preview, snap,
                    mon.x, mon.y, mon.width, mon.height,
                    mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset);
            } else {
                snap_preview_hide(st->dpy, &st->snap_preview);
            }
        }
    }
}

static void handle_button_release(WmState *st, XEvent *ev) {
    st->last_x_time = ev->xbutton.time;
    if (st->desktop_menu.is_visible) return;
    if (!st->drag.client) return;

    XUngrabPointer(st->dpy, CurrentTime);
    if (st->drag.is_resize) {
        st->drag.is_resize = 0;
    } else {
        SnapState snap = st->snap_preview.current_snap;
        snap_preview_hide(st->dpy, &st->snap_preview);

        if (st->drag.client->can_fullscreen) {
            int m = monitor_find_for_point(st->monitors, st->monitor_count,
                                           ev->xbutton.x_root, ev->xbutton.y_root);
            Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
                : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                             st->cfg.left_inset, st->cfg.right_inset,
                             st->cfg.top_inset, st->cfg.bottom_inset, 1 };
            if (snap == SNAP_TOP) {
                wm_toggle_maximize_client(st, st->drag.client);
            } else if (snap == SNAP_LEFT || snap == SNAP_RIGHT) {
                if (st->monitor_count > 0) {
                    st->drag.client->x = mon.x + mon.left_inset;
                    st->drag.client->y = mon.y + mon.top_inset;
                    st->drag.client->width = 100;
                    st->drag.client->height = 100;
                }
                wm_bsp_place_client_snap(st, st->drag.client, snap);
                wm_reflow_all(st);
            } else if (snap == SNAP_BOTTOM || snap == SNAP_TOP_LEFT ||
                       snap == SNAP_TOP_RIGHT || snap == SNAP_BOTTOM_LEFT ||
                       snap == SNAP_BOTTOM_RIGHT) {
                int sx = 0, sy = 0, sw = 0, sh = 0;
                snap_preview_calculate_rect_in_monitor(
                    snap, mon.x, mon.y, mon.width, mon.height,
                    mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset,
                    &sx, &sy, &sw, &sh);
                Client *dc = st->drag.client;
                int bw = (!dc->is_borderless && st->cfg.border_width > 0) ? st->cfg.border_width : 0;
                wm_bsp_remove_client(st, dc);
                dc->mode = CLIENT_FLOATING;
                dc->snap_state = snap;
                dc->x = sx;
                dc->y = sy;
                dc->width = sw - 2 * bw;
                dc->height = sh - 2 * bw;
                if (dc->width < 10) dc->width = 10;
                if (dc->height < 10) dc->height = 10;
                wm_client_sync_geometry(st, dc);
                wm_reflow_all(st);
            }
        }
    }
    st->drag.client = NULL;
    st->drag.is_resize = 0;
}

static void handle_expose(WmState *st, XEvent *ev) {
    if (st->alttab.is_visible && ev->xexpose.window == st->alttab.win) {
        alttab_render(st->dpy, &st->alttab);
        return;
    }
    if (st->desktop_menu.is_visible && ev->xexpose.window == st->desktop_menu.win) {
        menu_render(st->dpy, &st->desktop_menu);
        return;
    }
}

static void handle_client_message(WmState *st, XEvent *ev) {
    XClientMessageEvent *cm = &ev->xclient;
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
            int want = ewmh_resolve_state_action(action, c->is_minimized);
            if (want != c->is_minimized) {
                if (want) wm_minimize_client(st, c);
                else wm_activate_client(st, c);
                c = client_find_by_any(st->clients, cm->window);
                if (!c) return;
            }
        }
        EwmhExtStateFlags ext = ewmh_parse_ext_state_atoms(
            (Atom)cm->data.l[1], (Atom)cm->data.l[2],
            st->atoms.net_wm_state_above, st->atoms.net_wm_state_below,
            st->atoms.net_wm_state_sticky, st->atoms.net_wm_state_demands_attention,
            st->atoms.net_wm_state_skip_taskbar, st->atoms.net_wm_state_skip_pager);
        int state_changed = 0;
        int restack_needed = 0;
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
                if (c->is_sticky && c->ws_hidden) {
                    c->ws_hidden = 0;
                    if (!c->is_minimized) {
                        if (c->frame != None && c->win != None) {
                            XMapWindow(st->dpy, c->win);
                        }
                        Window outer = client_outer_win(c);
                        if (outer != None) XMapWindow(st->dpy, outer);
                        restack_needed = 1;
                    }
                } else if (!c->is_sticky && c->workspace != st->cfg.current_workspace) {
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
                            if (curr != c && !curr->is_minimized &&
                                (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
                                next_focus = curr;
                                break;
                            }
                        }
                        wm_set_focused_client(st, next_focus);
                    }
                    restack_needed = 1;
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
        if (state_changed) {
            ewmh_sync_client_state_all(st->dpy, c);
        }
        if (restack_needed) {
            wm_restack_layers(st);
        }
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
        } else if (ewmh_can_drag_client(c)) {
            int sx = (int)cm->data.l[0];
            int sy = (int)cm->data.l[1];
            if (sx == 0 && sy == 0) {
                Window qrr = None, qcr = None;
                int qwx = 0, qwy = 0;
                unsigned int qmask = 0;
                XQueryPointer(st->dpy, st->root, &qrr, &qcr, &sx, &sy, &qwx, &qwy, &qmask);
            }
            if (dir == WM_MOVERESIZE_MOVE) {
                wm_set_focused_client(st, c);
                wm_raise_client_with_transients(st, c);
                wm_start_client_drag(st, c, 0, WM_MOVERESIZE_MOVE, sx, sy);
            } else if (dir >= WM_MOVERESIZE_SIZE_TOPLEFT &&
                       dir <= WM_MOVERESIZE_SIZE_LEFT && c->can_fullscreen) {
                wm_set_focused_client(st, c);
                wm_raise_client_with_transients(st, c);
                wm_start_client_drag(st, c, 1, dir, sx, sy);
            }
        }
    } else if (cm->message_type == st->atoms.net_close_window) {
        Client *c = client_find_by_any(st->clients, cm->window);
        if (c) client_close(st->dpy, c->win);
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
                ewmh_sync_client_state_all(st->dpy, c);
            }
        } else {
            int target_ws = ewmh_parse_desktop_index(cm->data.l[0], st->num_workspaces);
            if (target_ws >= 0) {
                wm_move_client_to_workspace(st, c, target_ws);
            }
        }
    }
}

static void handle_randr_event(WmState *st, XEvent *ev) {
    XRRUpdateConfiguration(ev);
    st->total_screen_w = DisplayWidth(st->dpy, st->screen);
    st->total_screen_h = DisplayHeight(st->dpy, st->screen);
    st->monitor_count = monitors_query_xrandr(st->dpy, st->root, st->monitors, MAX_MONITORS);
    wm_refresh_struts_and_workarea(st);
    wm_reflow_all(st);
}

void wm_handle_event(WmState *st, XEvent *ev) {
    if (!st || !ev) return;
    switch (ev->type) {
        case KeyPress:         handle_key_press(st, ev); break;
        case KeyRelease:       handle_key_release(st, ev); break;
        case MapRequest:       handle_map_request(st, ev); break;
        case ConfigureRequest: handle_configure_request(st, ev); break;
        case DestroyNotify:
        case UnmapNotify:      handle_unmap_or_destroy(st, ev); break;
        case PropertyNotify:   handle_property_notify(st, ev); break;
        case ButtonPress:      handle_button_press(st, ev); break;
        case LeaveNotify:      handle_leave_notify(st, ev); break;
        case EnterNotify:      handle_enter_notify(st, ev); break;
        case MotionNotify:     handle_motion_notify(st, ev); break;
        case ButtonRelease:    handle_button_release(st, ev); break;
        case Expose:           handle_expose(st, ev); break;
        case ClientMessage:    handle_client_message(st, ev); break;
        default:
            if (st->has_xrandr && ev->type == st->rr_event_base + RRScreenChangeNotify) {
                handle_randr_event(st, ev);
            } else if (st->has_xsync && ev->type == st->xsync_event_base + XSyncAlarmNotify) {
                wm_sync_handle_alarm(st, ev);
            }
            break;
    }
}
