// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY


#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/cursorfont.h>
#include "actions_internal.h"
#include "ewmh.h"
#include "moveresize.h"
#include "theme.h"
#include "workspace.h"

void wm_launch_settings_app(void) {
    char exe_path[1024];
    char local_py[1100] = {0};
    char local_bin[1100] = {0};
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len > 0) {
        exe_path[len] = '\0';
        char *slash = strrchr(exe_path, '/');
        if (slash) {
            *slash = '\0';
            snprintf(local_py, sizeof(local_py), "%s/Python/muzuwm_settings.py", exe_path);
            snprintf(local_bin, sizeof(local_bin), "%s/muzuwm-settings", exe_path);
        }
    }

    const char *candidates[] = {
        local_py[0] ? local_py : NULL,
        local_bin[0] ? local_bin : NULL,
        "/usr/local/bin/muzuwm-settings",
        "/usr/bin/muzuwm-settings",
        NULL
    };

    char settings_cmd[1200] = {0};
    wm_find_readable_path(candidates, sizeof(candidates) / sizeof(candidates[0]),
                          settings_cmd, sizeof(settings_cmd));

    pid_t pid = fork();
    if (pid != 0) return;
    setsid();
    signal(SIGCHLD, SIG_DFL);
    signal(SIGPIPE, SIG_DFL);

    if (settings_cmd[0] == '\0') {
        execlp("muzuwm-settings", "muzuwm-settings", (char *)NULL);
        _exit(127);
    }

    int is_exec = (access(settings_cmd, X_OK) == 0);
    if (is_exec) {
        execl(settings_cmd, settings_cmd, (char *)NULL);
    }
    execlp("python3", "python3", settings_cmd, (char *)NULL);
    _exit(127);
}

void wm_load_appearance_settings(WmState *st) {
    if (!st) return;
    st->focus_follows_mouse_enabled = config_is_focus_follows_mouse_enabled();
    st->desktop_menu_enabled = config_is_desktop_menu_enabled();
    st->min_window_w = config_get_min_window_width();
    st->min_window_h = config_get_min_window_height();
    st->window_gap = config_get_window_gap();

    char theme_mode[32];
    char theme_backend[32];
    config_get_theme_mode(theme_mode, sizeof(theme_mode));
    config_get_theme_backend(theme_backend, sizeof(theme_backend));
    theme_load(&st->theme, theme_mode, theme_backend);
    menu_set_theme(&st->desktop_menu, &st->theme);
    menu_set_theme(&st->window_menu, &st->theme);
    alttab_set_theme(&st->alttab, &st->theme);
    snap_preview_apply_theme(st->dpy, &st->snap_preview, &st->theme);

    beb4u_load(st->dpy, &st->beb4u);
    st->cfg.border_width = beb4u_effective_border_width(&st->beb4u, NULL);
}

void wm_apply_global_keyboard_layout(WmState *st, int force) {
    if (!st) return;
    char layouts[128];
    char option[128];
    config_get_keyboard_layouts(layouts, sizeof(layouts));
    config_get_layout_switch_option(option, sizeof(option));

    if (!force && st->has_applied_xkb &&
        strcmp(st->applied_xkb_layouts, layouts) == 0 &&
        strcmp(st->applied_xkb_option, option) == 0) {
        return;
    }

    snprintf(st->applied_xkb_layouts, sizeof(st->applied_xkb_layouts), "%s", layouts);
    snprintf(st->applied_xkb_option, sizeof(st->applied_xkb_option), "%s", option);
    st->has_applied_xkb = 1;

    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        signal(SIGCHLD, SIG_DFL);
        signal(SIGPIPE, SIG_DFL);
        if (option[0] != '\0') {
            execlp("setxkbmap", "setxkbmap", "-layout", layouts, "-option", "", "-option", option, (char *)NULL);
        } else {
            execlp("setxkbmap", "setxkbmap", "-layout", layouts, "-option", "", (char *)NULL);
        }
        _exit(127);
    }
}

void wm_cycle_global_xkb_group(WmState *st) {
    if (!st || !st->dpy) return;
    Display *d = st->dpy;
    int xkb_op = 0, xkb_ev = 0, xkb_err = 0, maj = XkbMajorVersion, min = XkbMinorVersion;
    if (!XkbQueryExtension(d, &xkb_op, &xkb_ev, &xkb_err, &maj, &min)) return;

    int num_groups = 2;
    XkbDescPtr desc = XkbGetKeyboard(d, XkbControlsMask, XkbUseCoreKbd);
    if (desc) {
        if (desc->ctrls && desc->ctrls->num_groups > 0) {
            num_groups = (int)desc->ctrls->num_groups;
        }
        XkbFreeKeyboard(desc, 0, True);
    }
    if (num_groups <= 1) return;

    XkbStateRec xst;
    if (XkbGetState(d, XkbUseCoreKbd, &xst) == Success) {
        unsigned int next = (unsigned int)((xst.locked_group + 1) % (unsigned int)num_groups);
        XkbLockGroup(d, XkbUseCoreKbd, next);
        XFlush(d);
    }
}

void wm_spawn_launcher(void) {
    config_spawn_command(WM_LAUNCHER_CMD);
}

void wm_spawn_terminal(void) {
    config_spawn_command(
        "if command -v x-terminal-emulator >/dev/null 2>&1; then "
        "  exec x-terminal-emulator; "
        "elif command -v xterm >/dev/null 2>&1; then "
        "  exec xterm; "
        "elif command -v alacritty >/dev/null 2>&1; then "
        "  exec alacritty; "
        "fi");
}

void wm_desktop_menu_callback(int action_id, void *userdata) {
    WmState *st = (WmState *)userdata;
    switch (action_id) {
        case DESKTOP_ACTION_TERMINAL:
            wm_spawn_terminal();
            break;
        case DESKTOP_ACTION_INTERNET:
            config_spawn_command("x-www-browser || firefox || google-chrome || chromium");
            break;
        case DESKTOP_ACTION_SETTINGS:
            wm_launch_settings_app();
            break;
        case DESKTOP_ACTION_LOGOUT:
            if (st) st->should_quit = 1;
            break;
        default:
            break;
    }
}

void wm_window_menu_callback(int action_id, void *userdata) {
    WmState *st = (WmState *)userdata;
    if (!st || !st->dpy || st->window_menu_target == None) return;
    Client *c = client_find(st->clients, st->window_menu_target);
    st->window_menu_target = None;
    if (!c) return;

    switch (action_id) {
        case WIN_ACTION_MINIMIZE:
            wm_minimize_client(st, c);
            break;
        case WIN_ACTION_MAXIMIZE:
            wm_toggle_maximize_client(st, c);
            break;
        case WIN_ACTION_SHADE:
            wm_set_client_shaded(st, c, !c->is_shaded);
            break;
        case WIN_ACTION_ABOVE:
            ewmh_apply_layer_state(c, !c->is_above, 0);
            ewmh_sync_client_state_all(st->dpy, c);
            wm_restack_layers(st);
            break;
        case WIN_ACTION_BELOW:
            ewmh_apply_layer_state(c, 0, !c->is_below);
            ewmh_sync_client_state_all(st->dpy, c);
            wm_restack_layers(st);
            break;
        case WIN_ACTION_STICKY: {
            c->is_sticky = c->is_sticky ? 0U : 1U;
            workspace_set_client_sticky(st->dpy, c->win, c->is_sticky, c->workspace);
            workspace_set_slide_hint(st->dpy, client_outer_win(c), NULL);
            if (c->is_sticky) {
                if (c->mode == CLIENT_TILED &&
                    !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                    int mon_idx = wm_client_monitor_idx(st, c);
                    int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT)
                        ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                    for (int ws = 0; ws < ws_limit; ws++) {
                        bsp_tree_remove(&st->bsp_trees[mon_idx][ws], c->win);
                        bsp_tree_insert(&st->bsp_trees[mon_idx][ws], c->win, None, BSP_PRESEL_NONE, 0.5);
                    }
                    wm_reflow_all(st);
                }
            } else {
                if (c->mode == CLIENT_TILED &&
                    !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                    int mon_idx = wm_client_monitor_idx(st, c);
                    wm_bsp_remove_client(st, c);
                    if (c->workspace >= 0 && c->workspace < MAX_WORKSPACE_COUNT) {
                        bsp_tree_insert(&st->bsp_trees[mon_idx][c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
                    }
                    wm_reflow_all(st);
                }
            }
            ewmh_sync_client_state_all(st->dpy, c);
            wm_restack_layers(st);
            break;
        }
        case WIN_ACTION_CLOSE:
            wm_close_client(st, c);
            break;
        default:
            break;
    }
}

void wm_grab_client_mod_buttons(WmState *st, Window w) {
    if (!st || !st->dpy || w == None) return;
    Display *d = st->dpy;
    const unsigned int mouse_locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    int limit = st->sc.mouse_count;
    if (limit > MAX_MOUSE_BINDINGS) limit = MAX_MOUSE_BINDINGS;

    for (int i = 0; i < limit; i++) {
        const MouseBinding *mb = &st->sc.mouse_bindings[i];
        if (mb->type == SHORTCUT_ACT_NONE || mb->button == 0) continue;
        int dup = 0;
        for (int j = 0; j < i; j++) {
            const MouseBinding *prev = &st->sc.mouse_bindings[j];
            if (prev->type != SHORTCUT_ACT_NONE &&
                prev->mod_mask == mb->mod_mask &&
                prev->button == mb->button) {
                dup = 1;
                break;
            }
        }
        if (dup) continue;
        for (int l = 0; l < 4; l++) {
            XGrabButton(d, mb->button, mb->mod_mask | mouse_locks[l], w, False,
                        ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                        GrabModeAsync, GrabModeAsync, None, None);
        }
    }
}

void wm_update_client_focus_button_grabs(Display *d, const Client *c) {
    if (!d || !c || c->win == None) return;
    const unsigned int mouse_locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int l = 0; l < 4; l++) {
        if (c->is_focused && c->is_stack_top) {
            XUngrabButton(d, Button1, mouse_locks[l], c->win);
            XUngrabButton(d, Button3, mouse_locks[l], c->win);
        } else {
            XGrabButton(d, Button1, mouse_locks[l], c->win, False,
                        ButtonPressMask, GrabModeSync, GrabModeAsync, None, None);
            XGrabButton(d, Button3, mouse_locks[l], c->win, False,
                        ButtonPressMask, GrabModeSync, GrabModeAsync, None, None);
        }
    }
}

void wm_cancel_active_drag(WmState *st) {
    if (!st || !st->drag.client) return;
    wm_drag_reset(&st->drag);
    if (st->dpy) {
        XUngrabPointer(st->dpy, CurrentTime);
        snap_preview_hide(st->dpy, &st->snap_preview);
    }
}

static BspDir pick_resize_fence_dir(const BspTree *tree, Window win,
                                    BspDir pref, BspDir alt) {
    if (bsp_tree_find_fence(tree, win, pref) != NULL) return pref;
    if (bsp_tree_find_fence(tree, win, alt) != NULL) return alt;
    return (BspDir)-1;
}

static unsigned int resize_dir_cursor_shape(int dir) {
    switch (dir) {
        case WM_MOVERESIZE_SIZE_TOPLEFT:     return XC_top_left_corner;
        case WM_MOVERESIZE_SIZE_TOP:         return XC_top_side;
        case WM_MOVERESIZE_SIZE_TOPRIGHT:    return XC_top_right_corner;
        case WM_MOVERESIZE_SIZE_RIGHT:       return XC_right_side;
        case WM_MOVERESIZE_SIZE_BOTTOMRIGHT: return XC_bottom_right_corner;
        case WM_MOVERESIZE_SIZE_BOTTOM:      return XC_bottom_side;
        case WM_MOVERESIZE_SIZE_BOTTOMLEFT:  return XC_bottom_left_corner;
        case WM_MOVERESIZE_SIZE_LEFT:        return XC_left_side;
        default:                             return XC_sizing;
    }
}

void wm_start_client_drag(WmState *st, Client *c, int is_resize, int resize_dir,
                          int start_x, int start_y) {
    if (!st || !st->dpy || !c || !ewmh_can_drag_client(c)) return;
    if (!is_resize) {
        muzu_client_move(st, c, NULL);
        return;
    }
    if (!c->can_fullscreen) return;
    Cursor cur = XCreateFontCursor(st->dpy, resize_dir_cursor_shape(resize_dir));
    int gs = XGrabPointer(st->dpy, st->root, False,
                          ButtonReleaseMask | PointerMotionMask,
                          GrabModeAsync, GrabModeAsync,
                          None, cur, CurrentTime);
    if (cur != None) {
        XFreeCursor(st->dpy, cur);
    }
    if (!wm_drag_commit_with_dir(&st->drag, c, is_resize, resize_dir, start_x, start_y, gs)) {
        return;
    }
    int mon_idx = wm_client_monitor_idx(st, c);
    st->drag.orig_mon_idx = mon_idx;
    if (is_resize &&
        c->mode == CLIENT_TILED && !c->is_maximized && !c->is_fullscreen &&
        bsp_ws_valid(c->is_sticky ? st->cfg.current_workspace : c->workspace)) {
        int ws = c->is_sticky ? st->cfg.current_workspace : c->workspace;
        BspTree *tree = &st->bsp_trees[mon_idx][ws];
        BspDir h_pref = (start_x < c->x + c->width / 2) ? BSP_DIR_WEST : BSP_DIR_EAST;
        BspDir h_alt = (h_pref == BSP_DIR_WEST) ? BSP_DIR_EAST : BSP_DIR_WEST;
        BspDir v_pref = (start_y < c->y + c->height / 2) ? BSP_DIR_NORTH : BSP_DIR_SOUTH;
        BspDir v_alt = (v_pref == BSP_DIR_NORTH) ? BSP_DIR_SOUTH : BSP_DIR_NORTH;
        st->drag.fence_h_dir = (int)pick_resize_fence_dir(tree, c->win, h_pref, h_alt);
        st->drag.fence_v_dir = (int)pick_resize_fence_dir(tree, c->win, v_pref, v_alt);
    }
}

void wm_dismiss_desktop_menu(WmState *st) {
    if (!st || !st->dpy) return;
    int had_gtk_menu = (st->desktop_menu.gtk_menu != NULL);
    menu_hide(st->dpy, &st->desktop_menu);
    if (!had_gtk_menu) {
        XUngrabPointer(st->dpy, CurrentTime);
    }
    Client *refocus = NULL;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr->is_focused && !curr->is_minimized &&
            (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
            refocus = curr;
            break;
        }
    }
    wm_set_focused_client(st, refocus);
}

void wm_dismiss_window_menu(WmState *st) {
    if (!st || !st->dpy) return;
    int had_gtk_menu = (st->window_menu.gtk_menu != NULL);
    menu_hide(st->dpy, &st->window_menu);
    st->window_menu_target = None;
    if (!had_gtk_menu) {
        XUngrabPointer(st->dpy, CurrentTime);
    }
    Client *refocus = NULL;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr->is_focused && !curr->is_minimized &&
            (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
            refocus = curr;
            break;
        }
    }
    wm_set_focused_client(st, refocus);
}

void wm_grab_alttab_keys(WmState *st, int enable) {
    if (!st || !st->dpy || st->root == None) return;
    const unsigned int locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int i = 0; i < st->sc.count; i++) {
        ShortcutActionType t = st->sc.bindings[i].type;
        if (t != SHORTCUT_ACT_ALTTAB_NEXT && t != SHORTCUT_ACT_ALTTAB_SAME_APP) continue;
        KeyCode kc = XKeysymToKeycode(st->dpy, st->sc.bindings[i].keysym);
        if (kc == 0) continue;
        unsigned int m = st->sc.bindings[i].mod_mask;
        for (int l = 0; l < 4; l++) {
            if (enable) {
                XGrabKey(st->dpy, kc, m | locks[l], st->root, True, GrabModeAsync, GrabModeAsync);
                XGrabKey(st->dpy, kc, m | ShiftMask | locks[l], st->root, True, GrabModeAsync, GrabModeAsync);
            } else {
                XUngrabKey(st->dpy, kc, m | locks[l], st->root);
                XUngrabKey(st->dpy, kc, m | ShiftMask | locks[l], st->root);
            }
        }
    }
}

void wm_start_alttab_switcher(WmState *st, int same_app_only, int reverse) {
    if (!st || !st->dpy) return;
    AltTab *at = &st->alttab;
    Client *focused_win = NULL;
    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_focused && !c->is_minimized &&
            (c->workspace == st->cfg.current_workspace || c->is_sticky)) {
            focused_win = c;
            break;
        }
    }
    alttab_populate_workspace(st->dpy, at, st->clients, st->cfg.current_workspace);
    if (at->app_count <= 0) return;

    if (focused_win) {
        alttab_select_window(at, focused_win->win);
    }

    int m = wm_get_pointer_monitor(st, NULL, NULL);
    int mw = (st->monitor_count > 0) ? st->monitors[m].width : st->total_screen_w;
    int mh = (st->monitor_count > 0) ? st->monitors[m].height : st->total_screen_h;
    alttab_show(st->dpy, at, mw, mh);
    if (!at->is_visible || at->win == None) {
        alttab_hide(st->dpy, at);
        return;
    }
    if (st->monitor_count > 0 && at->win != None) {
        XMoveWindow(st->dpy, at->win, st->monitors[m].x + at->x, st->monitors[m].y + at->y);
    }

    if (same_app_only) {
        if (reverse) alttab_select_prev_win(at);
        else alttab_select_next_win(at);
    } else if (at->app_count > 1) {
        if (reverse) alttab_select_prev(at);
        else alttab_select_next(at);
    }

    alttab_render(st->dpy, at);
    if (XGrabKeyboard(st->dpy, st->root, True, GrabModeAsync, GrabModeAsync, CurrentTime) != GrabSuccess) {
        alttab_hide(st->dpy, at);
        return;
    }
    XRaiseWindow(st->dpy, at->win);
}
