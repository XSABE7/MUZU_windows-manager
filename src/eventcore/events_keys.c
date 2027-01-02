// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <string.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "events_internal.h"
#include "actions.h"
#include "client_props.h"

Client *wm_find_focused_client(const WmState *st) {
    if (!st) return NULL;
    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_focused && !c->is_minimized &&
            (c->workspace == st->cfg.current_workspace || c->is_sticky)) {
            return c;
        }
    }
    return NULL;
}

void ev_dispatch_shortcut_action(WmState *st, ShortcutActionType type,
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
        case SHORTCUT_ACT_TOGGLE_SHADE:
            if (focused) {
                wm_set_client_shaded(st, focused, !focused->is_shaded);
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
            if (focused) wm_close_client(st, focused);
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

void ev_handle_key_press(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xkey.time);
    if (ev->xkey.time != CurrentTime) {
        st->last_user_time = ev->xkey.time;
    }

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
        if (sym == XK_Up) {
            menu_select_step(st->dpy, &st->desktop_menu, -1);
            return;
        }
        if (sym == XK_Down) {
            menu_select_step(st->dpy, &st->desktop_menu, 1);
            return;
        }
        if (sym == XK_Return || sym == XK_KP_Enter) {
            menu_activate_hovered(st->dpy, &st->desktop_menu);
            return;
        }
        return;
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
    Client *focused = wm_find_focused_client(st);
    ev_dispatch_shortcut_action(st, b->type, b->target_ws, b->exec_cmd, focused, alttab_reverse);
}

void ev_handle_key_release(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xkey.time);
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

