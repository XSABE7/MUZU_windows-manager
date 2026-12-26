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
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"
#include "theme.h"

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

static void dispatch_shortcut_action(WmState *st, ShortcutActionType type,
                                   int target_ws, const char *exec_cmd,
                                   Client *focused, int alttab_reverse) {
    switch (type) {
        case SHORTCUT_ACT_ALTTAB_NEXT:
        case SHORTCUT_ACT_ALTTAB_SAME_APP:
            if (st->alttab_enabled) {
                if (st->desktop_menu.is_visible) {
                    wm_dismiss_desktop_menu(st);
                }
                wm_start_alttab_switcher(st,
                                         type == SHORTCUT_ACT_ALTTAB_SAME_APP,
                                         alttab_reverse);
            }
            break;
        case SHORTCUT_ACT_SLOT_RECALL:
            wm_client_call_back_slot(st, target_ws);
            break;
        case SHORTCUT_ACT_TILE_LEFT:
            wm_place_client_half_snap(st, focused, SNAP_LEFT);
            break;
        case SHORTCUT_ACT_TILE_RIGHT:
            wm_place_client_half_snap(st, focused, SNAP_RIGHT);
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
        case SHORTCUT_ACT_FOCUS_WEST:
            wm_bsp_focus_dir(st, focused, BSP_DIR_WEST);
            break;
        case SHORTCUT_ACT_FOCUS_EAST:
            wm_bsp_focus_dir(st, focused, BSP_DIR_EAST);
            break;
        case SHORTCUT_ACT_FOCUS_NORTH:
            wm_bsp_focus_dir(st, focused, BSP_DIR_NORTH);
            break;
        case SHORTCUT_ACT_FOCUS_SOUTH:
            wm_bsp_focus_dir(st, focused, BSP_DIR_SOUTH);
            break;
        case SHORTCUT_ACT_SWAP_WEST:
            wm_bsp_swap_dir(st, focused, BSP_DIR_WEST);
            break;
        case SHORTCUT_ACT_SWAP_EAST:
            wm_bsp_swap_dir(st, focused, BSP_DIR_EAST);
            break;
        case SHORTCUT_ACT_SWAP_NORTH:
            wm_bsp_swap_dir(st, focused, BSP_DIR_NORTH);
            break;
        case SHORTCUT_ACT_SWAP_SOUTH:
            wm_bsp_swap_dir(st, focused, BSP_DIR_SOUTH);
            break;
        case SHORTCUT_ACT_ROTATE_CW:
            wm_bsp_rotate(st, focused, 90);
            break;
        case SHORTCUT_ACT_ROTATE_CCW:
            wm_bsp_rotate(st, focused, 270);
            break;
        case SHORTCUT_ACT_FLIP_H:
            wm_bsp_flip(st, focused, BSP_FLIP_HORIZONTAL);
            break;
        case SHORTCUT_ACT_FLIP_V:
            wm_bsp_flip(st, focused, BSP_FLIP_VERTICAL);
            break;
        case SHORTCUT_ACT_BALANCE:
            wm_bsp_balance(st, focused);
            break;
        case SHORTCUT_ACT_EQUALIZE:
            wm_bsp_equalize(st, focused);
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
            wm_switch_to_workspace(st, target_ws);
            break;
        case SHORTCUT_ACT_WS_MOVE:
            if (focused) wm_move_client_to_workspace(st, focused, target_ws);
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
            if (exec_cmd && strcmp(exec_cmd, "wezterm") == 0) {
                wm_spawn_terminal();
            } else if (exec_cmd && exec_cmd[0] != '\0') {
                config_spawn_command(exec_cmd);
            }
            break;
        default:
            break;
    }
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

    /* Match configurable Alt+Tab / Alt+grave bindings (including Shift reverse). */
    const ShortcutBinding *b = shortcuts_match_event(&st->sc, ev->xkey.state, sym);
    int alttab_reverse = 0;
    if (!b && (mods & ShiftMask)) {
        const ShortcutBinding *base = shortcuts_match_event(&st->sc, ev->xkey.state & ~ShiftMask, sym);
        if (base && (base->type == SHORTCUT_ACT_ALTTAB_NEXT ||
                     base->type == SHORTCUT_ACT_ALTTAB_SAME_APP)) {
            b = base;
            alttab_reverse = 1;
        }
    }
    if (!b) return;
    Client *focused = find_focused_in_current_ws(st);
    dispatch_shortcut_action(st, b->type, b->target_ws, b->exec_cmd, focused, alttab_reverse);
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
    int th = (c->frame != None)
        ? ((c->frame_th > 0) ? c->frame_th : beb4u_effective_titlebar_height(&st->beb4u, c))
        : 0;
    int inner_work_h = (work_h > th) ? (work_h - th) : 1;
    client_get_size_limits_ex(st->dpy, c->win, work_w, inner_work_h, 0, def_min_w, def_min_h, out);
    if (out_wx) *out_wx = work_x;
    if (out_wy) *out_wy = work_y;
    if (out_ww) *out_ww = work_w;
    if (out_wh) *out_wh = work_h;
}

static int clamp_int_range(long v, int lo, int hi) {
    if (v < (long)lo) return lo;
    if (v > (long)hi) return hi;
    return (int)v;
}

static void handle_configure_request(WmState *st, XEvent *ev) {
    XConfigureRequestEvent *cre = &ev->xconfigurerequest;
    Client *c = client_find(st->clients, cre->window);
    if (ewmh_allows_client_configure(c)) {
        SizeLimits lim;
        int work_x = 0, work_y = 0, work_w = 0, work_h = 0;
        compute_client_size_limits_and_workarea(st, c, &work_x, &work_y, &work_w, &work_h, &lim);
        int th = (c->frame != None)
            ? ((c->frame_th > 0) ? c->frame_th : beb4u_effective_titlebar_height(&st->beb4u, c))
            : 0;
        if (th < 0) th = 0;
        if (th > 256) th = 256;
        if (cre->value_mask & CWX) c->x = clamp_int_range(cre->x, -32768, 32768);
        if (cre->value_mask & CWY) c->y = clamp_int_range(cre->y, -32768, 32768);
        if (cre->value_mask & CWWidth) {
            long req_w = clamp_int_range(cre->width, 1, 16384);
            long min_w = (lim.min_w > 0) ? (long)lim.min_w : 1L;
            long max_w = (lim.max_w > 0 && lim.max_w <= 16384) ? (long)lim.max_w : 16384L;
            if (max_w < min_w) max_w = min_w;
            if (work_w > 0 && (long)c->x + max_w > (long)work_x + (long)work_w) {
                long edge_w = ((long)work_x + (long)work_w) - (long)c->x;
                if (edge_w < min_w) edge_w = min_w;
                if (edge_w < max_w) max_w = edge_w;
            }
            if (req_w < min_w) req_w = min_w;
            if (req_w > max_w) req_w = max_w;
            c->width = clamp_int_range(req_w, 1, 16384);
        }
        if (cre->value_mask & CWHeight) {
            long req_h = (long)clamp_int_range(cre->height, 1, 16384) + (long)th;
            long min_h = (long)((lim.min_h > 0) ? lim.min_h : 1) + (long)th;
            long max_h = (lim.max_h > 0 && lim.max_h < 16384) ? ((long)lim.max_h + (long)th) : 16384L;
            if (max_h < min_h) max_h = min_h;
            if (work_h > 0 && (long)c->y + max_h > (long)work_y + (long)work_h) {
                long edge_h = ((long)work_y + (long)work_h) - (long)c->y;
                if (edge_h < min_h) edge_h = min_h;
                if (edge_h < max_h) max_h = edge_h;
            }
            if (req_h < min_h) req_h = min_h;
            if (req_h > max_h) req_h = max_h;
            c->height = clamp_int_range(req_h, 1, 16384);
        }
        wm_client_sync_geometry(st, c);
        if (c->frame != None) {
            wm_send_synthetic_configure_notify(st, c);
        }
    } else if (c) {
        wm_send_synthetic_configure_notify(st, c);
    } else {
        XWindowChanges wc;
        wc.x = clamp_int_range(cre->x, -32768, 32768);
        wc.y = clamp_int_range(cre->y, -32768, 32768);
        wc.width = (cre->value_mask & CWWidth) ? clamp_int_range(cre->width, 1, 16384) : cre->width;
        wc.height = (cre->value_mask & CWHeight) ? clamp_int_range(cre->height, 1, 16384) : cre->height;
        wc.border_width = (cre->value_mask & CWBorderWidth) ? clamp_int_range(cre->border_width, 0, 64) : cre->border_width;
        wc.sibling = cre->above;
        wc.stack_mode = cre->detail;
        XConfigureWindow(st->dpy, cre->window, (unsigned int)cre->value_mask, &wc);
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
                    for (int m = 0; m < MAX_MONITORS; m++) {
                        if (st->bsp_trees[m][old_ws].root != NULL) {
                            bsp_tree_remove(&st->bsp_trees[m][old_ws], curr->win);
                        }
                    }
                }
                if (curr->mode == CLIENT_TILED &&
                    !curr->is_minimized && !curr->is_fullscreen && !curr->is_maximized &&
                    curr->workspace >= 0 && curr->workspace < MAX_WORKSPACE_COUNT) {
                    int mon_idx = wm_client_monitor_idx(st, curr);
                    if (curr->is_sticky) {
                        int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                        for (int ws = 0; ws < ws_limit; ws++) {
                            bsp_tree_remove(&st->bsp_trees[mon_idx][ws], curr->win);
                            bsp_tree_insert(&st->bsp_trees[mon_idx][ws], curr->win, None, BSP_PRESEL_NONE, 0.5);
                        }
                    } else {
                        bsp_tree_insert(&st->bsp_trees[mon_idx][curr->workspace], curr->win, None, BSP_PRESEL_NONE, 0.5);
                    }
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
            } else if (curr->is_sticky &&
                       curr->mode == CLIENT_TILED && !curr->is_minimized &&
                       !curr->is_fullscreen && !curr->is_maximized) {
                int mon_idx = wm_client_monitor_idx(st, curr);
                int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                for (int ws = 0; ws < ws_limit; ws++) {
                    bsp_tree_insert(&st->bsp_trees[mon_idx][ws], curr->win, None, BSP_PRESEL_NONE, 0.5);
                }
            }
        }
        for (int m = 0; m < MAX_MONITORS; m++) {
            for (int ws = st->num_workspaces; ws < MAX_WORKSPACE_COUNT; ws++) {
                bsp_tree_free(&st->bsp_trees[m][ws]);
                bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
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
    ClientMode next_behavior = config_get_new_window_behavior();
    int behavior_changed = (next_behavior != st->new_window_behavior);
    st->new_window_behavior = next_behavior;
    config_rules_load_window_rules(&st->rules);
    XUngrabKey(st->dpy, AnyKey, AnyModifier, st->root);
    shortcuts_load(&st->sc);
    shortcuts_grab_keys(st->dpy, st->root, &st->sc);
    if (st->alttab_enabled) {
        wm_grab_alttab_keys(st, 1);
    }
    if (behavior_changed) {
        wm_apply_new_window_behavior_change(st, next_behavior);
    }
    wm_apply_global_keyboard_layout(st, 0);
    for (Client *curr = st->clients; curr; curr = curr->next) {
        wm_sync_client_deco_frame(st, curr, 1);
        XUngrabButton(st->dpy, AnyButton, AnyModifier, curr->win);
        wm_grab_client_mod_buttons(st, curr->win);
        wm_update_client_focus_button_grabs(st->dpy, curr);
        if (curr->frame != None) {
            XUngrabButton(st->dpy, AnyButton, AnyModifier, curr->frame);
            wm_grab_client_mod_buttons(st, curr->frame);
        }
        wm_apply_client_border(st, curr, 0);
        wm_client_render_titlebar(st, curr);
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
        if (st->drag.client != NULL) {
            st->pending_settings_reload = 1;
            return;
        }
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
                wm_client_render_titlebar(st, c);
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
                wm_sync_client_deco_frame(st, c, 1);
                wm_client_sync_geometry(st, c);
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
    if (st->desktop_menu.gtk_menu != NULL) {
        return;
    }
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

    const MouseBinding *mb = shortcuts_match_mouse(&st->sc, ev->xbutton.state, ev->xbutton.button);
    if (mb && mb->type != SHORTCUT_ACT_NONE) {
        if (mb->type == SHORTCUT_ACT_MOVE_WINDOW) {
            if (ewmh_can_drag_client(c)) {
                muzu_client_move(st, c, ev);
            }
        } else if (mb->type == SHORTCUT_ACT_RESIZE_WINDOW) {
            if (ewmh_can_drag_client(c) && c->can_fullscreen) {
                wm_start_client_drag(st, c, 1, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            }
        } else {
            dispatch_shortcut_action(st, mb->type, 0, mb->exec_cmd, c, 0);
        }
        return;
    }

    if (c->frame != None && ev->xbutton.window == c->frame) {
        int th = beb4u_effective_titlebar_height(&st->beb4u, c);
        if (th > 0 && ev->xbutton.y >= 0 && ev->xbutton.y < th) {
            if (ev->xbutton.button == Button1) {
                Beb4uButton btn = beb4u_hit_test_button(&st->beb4u, c->width,
                                                        ev->xbutton.x, ev->xbutton.y);
                if (btn == BEB4U_BTN_CLOSE) {
                    client_close(st->dpy, c->win);
                } else if (btn == BEB4U_BTN_MAXIMIZE) {
                    wm_toggle_maximize_client(st, c);
                } else if (btn == BEB4U_BTN_MINIMIZE) {
                    wm_minimize_client(st, c);
                } else if (ewmh_can_drag_client(c)) {
                    muzu_client_move(st, c, ev);
                }
            }
        }
    } else if (ev->xbutton.window == c->win) {
        XAllowEvents(st->dpy, ReplayPointer, ev->xbutton.time);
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

static int bsp_node_rect(const BspNode *cur, BspRect rect,
                         const BspNode *target, BspRect *out) {
    if (!cur || !target || !out) return 0;
    if (cur == target) {
        *out = rect;
        return 1;
    }
    if (!cur->first_child && !cur->second_child) return 0;
    BspRect r1 = rect, r2 = rect;
    if (cur->split_type == BSP_SPLIT_VERTICAL) {
        int split = (int)(rect.width * cur->split_ratio + 0.5);
        if (split < 0) split = 0;
        if (split > rect.width) split = rect.width;
        r1.width = split;
        r2.x = rect.x + split;
        r2.width = rect.width - split;
    } else {
        int split = (int)(rect.height * cur->split_ratio + 0.5);
        if (split < 0) split = 0;
        if (split > rect.height) split = rect.height;
        r1.height = split;
        r2.y = rect.y + split;
        r2.height = rect.height - split;
    }
    return bsp_node_rect(cur->first_child, r1, target, out) ||
           bsp_node_rect(cur->second_child, r2, target, out);
}

static BspPreselDir compute_drop_presel(BspRect leaf_r, int px, int py) {
    if (leaf_r.width <= 0 || leaf_r.height <= 0) return BSP_PRESEL_NONE;
    double dl = ((double)px - (double)leaf_r.x) / (double)leaf_r.width;
    double dr = ((double)leaf_r.x + (double)leaf_r.width - (double)px) / (double)leaf_r.width;
    double dt = ((double)py - (double)leaf_r.y) / (double)leaf_r.height;
    double db = ((double)leaf_r.y + (double)leaf_r.height - (double)py) / (double)leaf_r.height;
    double best = dl;
    BspPreselDir dir = BSP_PRESEL_WEST;
    if (dr < best) { best = dr; dir = BSP_PRESEL_EAST; }
    if (dt < best) { best = dt; dir = BSP_PRESEL_NORTH; }
    if (db < best) { dir = BSP_PRESEL_SOUTH; }
    return dir;
}

static void show_bsp_drop_preview(WmState *st, BspRect r) {
    if (!st || !st->dpy || r.width <= 0 || r.height <= 0) return;
    SnapPreview *p = &st->snap_preview;
    if (p->win == None) {
        unsigned long bg_px = theme_color_to_xpixel(st->dpy, st->theme.accent_color, 0x4a4a4aUL);
        unsigned long border_px = theme_color_to_xpixel(st->dpy, st->theme.border_color, 0xd0d0d0UL);
        XSetWindowAttributes attrs;
        memset(&attrs, 0, sizeof(attrs));
        attrs.override_redirect = True;
        attrs.background_pixel = bg_px;
        attrs.border_pixel = border_px;
        p->win = XCreateWindow(st->dpy, st->root, r.x, r.y,
                               (unsigned int)r.width, (unsigned int)r.height, 2,
                               CopyFromParent, InputOutput, CopyFromParent,
                               CWOverrideRedirect | CWBackPixel | CWBorderPixel, &attrs);
        if (p->win == None) return;
        Atom net_wm_opacity = XInternAtom(st->dpy, "_NET_WM_WINDOW_OPACITY", False);
        unsigned long opacity = (unsigned long)(0.40 * 0xFFFFFFFF);
        XChangeProperty(st->dpy, p->win, net_wm_opacity, XA_CARDINAL, 32,
                        PropModeReplace, (unsigned char *)&opacity, 1);
    }
    p->current_snap = SNAP_NONE;
    p->x = r.x;
    p->y = r.y;
    p->width = r.width;
    p->height = r.height;
    XMoveResizeWindow(st->dpy, p->win, r.x, r.y, (unsigned int)r.width, (unsigned int)r.height);
    if (!p->is_visible) {
        XMapRaised(st->dpy, p->win);
        p->is_visible = 1;
    } else {
        XRaiseWindow(st->dpy, p->win);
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
        int dx = clamp_int_range((long)ev->xmotion.x_root - (long)st->drag.start_x, -32768, 32768);
        int dy = clamp_int_range((long)ev->xmotion.y_root - (long)st->drag.start_y, -32768, 32768);
        if (st->drag.is_resize) {
            Client *rc = st->drag.client;
            int rws = rc->is_sticky ? st->cfg.current_workspace : rc->workspace;
            if (rc->mode == CLIENT_TILED && !rc->is_maximized && !rc->is_fullscreen &&
                rws >= 0 && rws < MAX_WORKSPACE_COUNT) {
                int mon_idx = wm_clamp_monitor_index(
                    (st->drag.orig_mon_idx >= 0) ? st->drag.orig_mon_idx : wm_client_monitor_idx(st, rc),
                    MAX_MONITORS);
                BspTree *tree = &st->bsp_trees[mon_idx][rws];
                LayoutConfig mon_cfg = st->cfg;
                if (st->monitor_count > 0 && mon_idx < st->monitor_count) {
                    monitor_to_layout_config(&st->monitors[mon_idx], st->cfg.master_count,
                                             rws, &mon_cfg);
                    mon_cfg.border_width = st->cfg.border_width;
                }
                BspRect bounds = { 0, 0, 34, 34 };
                wm_layout_workarea_bounds(&mon_cfg, &bounds.x, &bounds.y, &bounds.width, &bounds.height);
                int ddx = clamp_int_range((long)ev->xmotion.x_root - (long)st->drag.last_x, -32768, 32768);
                int ddy = clamp_int_range((long)ev->xmotion.y_root - (long)st->drag.last_y, -32768, 32768);
                st->drag.last_x = ev->xmotion.x_root;
                st->drag.last_y = ev->xmotion.y_root;

                int changed = 0;
                if (ddx != 0 && st->drag.fence_h_dir >= 0) {
                    BspDir hd = (BspDir)st->drag.fence_h_dir;
                    BspNode *fence = bsp_tree_find_fence(tree, rc->win, hd);
                    BspRect fence_r = bounds;
                    if (!fence || !bsp_node_rect(tree->root, bounds, fence, &fence_r) || fence_r.width <= 0) {
                        fence_r = bounds;
                    }
                    double delta = (hd == BSP_DIR_EAST ? (double)ddx : -(double)ddx) / (double)fence_r.width;
                    changed |= bsp_tree_resize_fence(tree, rc->win, hd, delta);
                }
                if (ddy != 0 && st->drag.fence_v_dir >= 0) {
                    BspDir vd = (BspDir)st->drag.fence_v_dir;
                    BspNode *fence = bsp_tree_find_fence(tree, rc->win, vd);
                    BspRect fence_r = bounds;
                    if (!fence || !bsp_node_rect(tree->root, bounds, fence, &fence_r) || fence_r.height <= 0) {
                        fence_r = bounds;
                    }
                    double delta = (vd == BSP_DIR_SOUTH ? (double)ddy : -(double)ddy) / (double)fence_r.height;
                    changed |= bsp_tree_resize_fence(tree, rc->win, vd, delta);
                }
                if (changed) {
                    wm_reflow_all(st);
                    if (rc->frame != None) {
                        wm_send_synthetic_configure_notify(st, rc);
                    }
                }
                return;
            }
            if (wm_drag_prepare_resize(rc)) {
                wm_bsp_remove_client(st, rc);
                ewmh_sync_client_state_all(st->dpy, rc);
                wm_reflow_all(st);
            }
            SizeLimits lim;
            int work_x = 0, work_y = 0, work_w = 0, work_h = 0;
            compute_client_size_limits_and_workarea(st, rc,
                                                    &work_x, &work_y, &work_w, &work_h, &lim);
            int th = (rc->frame != None)
                ? ((rc->frame_th > 0) ? rc->frame_th : beb4u_effective_titlebar_height(&st->beb4u, rc))
                : 0;
            if (lim.min_h < 1000000) lim.min_h += th;
            if (lim.max_h > 0 && lim.max_h < 1000000) lim.max_h += th;
            if (lim.base_h > 0 && lim.base_h < 1000000) lim.base_h += th;
            int nx = rc->x, ny = rc->y;
            int nw = rc->width, nh = rc->height;
            wm_compute_resize_rect_in_bounds(st->drag.orig_x, st->drag.orig_y,
                                             st->drag.orig_w, st->drag.orig_h,
                                             dx, dy, st->drag.resize_dir, &lim,
                                             work_x, work_y, work_w, work_h,
                                             &nx, &ny, &nw, &nh);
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
            Client *dc = st->drag.client;
            if (ewmh_begin_move_clears_maximized(dc)) {
                ewmh_sync_client_state_all(st->dpy, dc);
            }
            if (dc->mode == CLIENT_TILED) {
                wm_bsp_remove_client(st, dc);
                dc->mode = CLIENT_FLOATING;
                dc->snap_state = SNAP_NONE;
                wm_reflow_all(st);
            }
            dc->x = clamp_int_range((long)st->drag.orig_x + (long)dx, -32768, 32768);
            dc->y = clamp_int_range((long)st->drag.orig_y + (long)dy, -32768, 32768);
            XMoveWindow(st->dpy, client_outer_win(dc), dc->x, dc->y);
            if (dc->frame != None) {
                wm_send_synthetic_configure_notify(st, dc);
            }

            st->drag.drop_target_win = None;
            st->drag.drop_presel = (int)BSP_PRESEL_NONE;

            if (dc->can_fullscreen) {
                int m = monitor_find_for_point(st->monitors, st->monitor_count,
                                               ev->xmotion.x_root, ev->xmotion.y_root);
                int clamped_m = wm_clamp_monitor_index(m, MAX_MONITORS);
                Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
                    : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                                 st->cfg.left_inset, st->cfg.right_inset,
                                 st->cfg.top_inset, st->cfg.bottom_inset, 1 };
                SnapState snap = snap_preview_detect_zone_fine_in_monitor(
                    ev->xmotion.x_root, ev->xmotion.y_root,
                    mon.x, mon.y, mon.width, mon.height,
                    mon.top_inset, mon.bottom_inset, SNAP_THRESHOLD);
                if (snap != SNAP_NONE) {
                    snap_preview_update_in_monitor(
                        st->dpy, &st->snap_preview, snap,
                        mon.x, mon.y, mon.width, mon.height,
                        mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset);
                } else if (st->new_window_behavior == CLIENT_TILED &&
                           (dc->is_sticky ? st->cfg.current_workspace : dc->workspace) >= 0 &&
                           (dc->is_sticky ? st->cfg.current_workspace : dc->workspace) < MAX_WORKSPACE_COUNT) {
                    int dws = dc->is_sticky ? st->cfg.current_workspace : dc->workspace;
                    BspTree *tree = &st->bsp_trees[clamped_m][dws];
                    BspRect bounds = {
                        mon.x + mon.left_inset,
                        mon.y + mon.top_inset,
                        mon.width - mon.left_inset - mon.right_inset,
                        mon.height - mon.top_inset - mon.bottom_inset
                    };
                    if (bounds.width < 34) bounds.width = 34;
                    if (bounds.height < 34) bounds.height = 34;
                    Window target_win = bsp_tree_leaf_at_point(tree, bounds,
                                                               ev->xmotion.x_root,
                                                               ev->xmotion.y_root);
                    if (target_win != None && target_win != dc->win) {
                        Client *tc = client_find(st->clients, target_win);
                        BspRect leaf_r = tc ? (BspRect){ tc->x, tc->y, tc->width, tc->height } : bounds;
                        BspPreselDir presel = compute_drop_presel(leaf_r,
                                                                  ev->xmotion.x_root,
                                                                  ev->xmotion.y_root);
                        BspRect prev_r;
                        if (bsp_tree_preview_next_rect(tree, bounds, target_win, presel, 0.5, &prev_r)) {
                            st->drag.drop_target_win = target_win;
                            st->drag.drop_presel = (int)presel;
                            show_bsp_drop_preview(st, prev_r);
                        } else {
                            snap_preview_hide(st->dpy, &st->snap_preview);
                        }
                    } else {
                        snap_preview_hide(st->dpy, &st->snap_preview);
                    }
                } else {
                    snap_preview_hide(st->dpy, &st->snap_preview);
                }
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
    if (!st->drag.is_resize) {
        SnapState snap = st->snap_preview.current_snap;
        Window drop_target = st->drag.drop_target_win;
        BspPreselDir drop_presel = (BspPreselDir)st->drag.drop_presel;
        snap_preview_hide(st->dpy, &st->snap_preview);

        Client *dc = st->drag.client;
        if (dc->can_fullscreen) {
            int m = monitor_find_for_point(st->monitors, st->monitor_count,
                                           ev->xbutton.x_root, ev->xbutton.y_root);
            Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
                : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                             st->cfg.left_inset, st->cfg.right_inset,
                             st->cfg.top_inset, st->cfg.bottom_inset, 1 };
            if (snap == SNAP_TOP) {
                wm_toggle_maximize_client(st, dc);
            } else if (snap == SNAP_LEFT || snap == SNAP_RIGHT) {
                if (st->new_window_behavior == CLIENT_TILED) {
                    if (st->monitor_count > 0) {
                        dc->x = mon.x + mon.left_inset;
                        dc->y = mon.y + mon.top_inset;
                        dc->width = 100;
                        dc->height = 100;
                    }
                    wm_bsp_place_client_snap(st, dc, snap);
                    wm_reflow_all(st);
                } else {
                    int sx = 0, sy = 0, sw = 0, sh = 0;
                    snap_preview_calculate_rect_in_monitor(
                        snap, mon.x, mon.y, mon.width, mon.height,
                        mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset,
                        &sx, &sy, &sw, &sh);
                    int cbw = beb4u_effective_border_width(&st->beb4u, dc);
                    wm_bsp_remove_client(st, dc);
                    dc->mode = CLIENT_FLOATING;
                    dc->snap_state = snap;
                    dc->x = sx;
                    dc->y = sy;
                    dc->width = sw - 2 * cbw;
                    dc->height = sh - 2 * cbw;
                    if (dc->width < 10) dc->width = 10;
                    if (dc->height < 10) dc->height = 10;
                    wm_client_sync_geometry(st, dc);
                    if (dc->frame != None) {
                        wm_send_synthetic_configure_notify(st, dc);
                    }
                }
            } else if (snap == SNAP_BOTTOM || snap == SNAP_TOP_LEFT ||
                       snap == SNAP_TOP_RIGHT || snap == SNAP_BOTTOM_LEFT ||
                       snap == SNAP_BOTTOM_RIGHT) {
                int sx = 0, sy = 0, sw = 0, sh = 0;
                snap_preview_calculate_rect_in_monitor(
                    snap, mon.x, mon.y, mon.width, mon.height,
                    mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset,
                    &sx, &sy, &sw, &sh);
                int cbw = beb4u_effective_border_width(&st->beb4u, dc);
                wm_bsp_remove_client(st, dc);
                dc->mode = CLIENT_FLOATING;
                dc->snap_state = snap;
                dc->x = sx;
                dc->y = sy;
                dc->width = sw - 2 * cbw;
                dc->height = sh - 2 * cbw;
                if (dc->width < 10) dc->width = 10;
                if (dc->height < 10) dc->height = 10;
                wm_client_sync_geometry(st, dc);
                wm_reflow_all(st);
            } else if (st->new_window_behavior == CLIENT_TILED &&
                       drop_target != None && drop_target != dc->win &&
                       (dc->is_sticky ? st->cfg.current_workspace : dc->workspace) >= 0 &&
                       (dc->is_sticky ? st->cfg.current_workspace : dc->workspace) < MAX_WORKSPACE_COUNT) {
                Client *tc = client_find(st->clients, drop_target);
                if (tc && !tc->is_minimized && !tc->is_fullscreen) {
                    int dws = dc->is_sticky ? st->cfg.current_workspace : dc->workspace;
                    int tmon = wm_client_monitor_idx(st, tc);
                    wm_bsp_remove_client(st, dc);
                    dc->mode = CLIENT_TILED;
                    dc->snap_state = SNAP_NONE;
                    dc->x = tc->x;
                    dc->y = tc->y;
                    if (dc->is_sticky) {
                        int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                        for (int ws = 0; ws < ws_limit; ws++) {
                            if (ws == dws) {
                                bsp_tree_insert(&st->bsp_trees[tmon][ws], dc->win, drop_target, drop_presel, 0.5);
                            } else {
                                bsp_tree_insert(&st->bsp_trees[tmon][ws], dc->win, None, BSP_PRESEL_NONE, 0.5);
                            }
                        }
                    } else {
                        bsp_tree_insert(&st->bsp_trees[tmon][dws],
                                        dc->win, drop_target, drop_presel, 0.5);
                    }
                    wm_reflow_all(st);
                }
            }
        }
    }
    wm_drag_reset(&st->drag);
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
    Client *c = client_find_by_any(st->clients, ev->xexpose.window);
    if (c && c->frame != None && ev->xexpose.window == c->frame) {
        wm_client_render_titlebar(st, c);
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
        if (reflow_needed) {
            wm_reflow_all(st);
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
        } else if (st->drag.client == NULL && ewmh_can_drag_client(c) &&
                   !c->is_minimized && !c->ws_hidden &&
                   (c->is_sticky || c->workspace == st->cfg.current_workspace)) {
            int sx = clamp_int_range(cm->data.l[0], -32768, 32768);
            int sy = clamp_int_range(cm->data.l[1], -32768, 32768);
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
    }
}

static void handle_randr_event(WmState *st, XEvent *ev) {
    XRRUpdateConfiguration(ev);
    st->total_screen_w = DisplayWidth(st->dpy, st->screen);
    st->total_screen_h = DisplayHeight(st->dpy, st->screen);
    st->monitor_count = monitors_query_xrandr(st->dpy, st->root, st->monitors, MAX_MONITORS);
    wm_refresh_struts_and_workarea(st);
    wm_migrate_disconnected_monitors(st);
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
