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
#include "client_props.h"
#include "ewmh.h"
#include "frame.h"
#include "framerender.h"
#include "moveresize.h"
#include "theme.h"
#include "workspace.h"

void wm_launch_settings_app(void) {
    char exe_path[1024];
    char local_bin[1100] = {0};
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len > 0) {
        exe_path[len] = '\0';
        char *slash = strrchr(exe_path, '/');
        if (slash) {
            *slash = '\0';
            snprintf(local_bin, sizeof(local_bin), "%s/muzuwm-settings", exe_path);
        }
    }

    const char *candidates[] = {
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

    if (settings_cmd[0] != '\0' && access(settings_cmd, X_OK) == 0) {
        execl(settings_cmd, settings_cmd, (char *)NULL);
    }
    execlp("muzuwm-settings", "muzuwm-settings", (char *)NULL);
    _exit(127);
}

void wm_load_appearance_settings(WmState *st) {
    if (!st) return;
    st->focus_follows_mouse_enabled = config_is_focus_follows_mouse_enabled();
    st->desktop_menu_enabled = config_is_desktop_menu_enabled();
    st->ssd_enabled = config_is_ssd_enabled();
    st->min_window_w = config_get_min_window_width();
    st->min_window_h = config_get_min_window_height();
    st->window_gap = config_get_window_gap();

    char theme_mode[32];
    config_get_theme_mode(theme_mode, sizeof(theme_mode));
    GtkTheme reloaded;
    if (theme_load(&reloaded, theme_mode)) {
        st->theme = reloaded;
    } else if (st->debug_enabled) {
        fprintf(stderr, "muzuwm: debug: theme reload failed, keeping previous theme\n");
    }
    menu_set_theme(&st->desktop_menu, &st->theme);
    alttab_set_theme(&st->alttab, &st->theme);
    snap_preview_apply_theme(st->dpy, &st->snap_preview, &st->theme);

    if (st->rr_inst) {
        char ob_name[128];
        config_get_ob_theme(ob_name, sizeof(ob_name));
        config_get_title_layout(st->title_layout, sizeof(st->title_layout));
        RrTheme *reloaded_ob = RrThemeNew(st->rr_inst, ob_name, FALSE,
                                          st->ob_font_active, st->ob_font_inactive,
                                          st->ob_font_active, st->ob_font_inactive,
                                          st->ob_font_active, st->ob_font_inactive);
        if (reloaded_ob) {
            if (st->ob_theme) RrThemeFree(st->ob_theme);
            st->ob_theme = reloaded_ob;
            menu_set_ob_theme(&st->desktop_menu, st->ob_theme);
            alttab_set_ob_theme(&st->alttab, st->ob_theme);
            prompt_set_ob_theme(&st->close_prompt, st->ob_theme);
        } else if (st->debug_enabled) {
            fprintf(stderr, "muzuwm: debug: Openbox theme '%s' reload failed, keeping previous theme\n", ob_name);
        }
        for (Client *c = st->clients; c; c = c->next) {
            int mwm_decor = client_get_motif_decorations(st->dpy, c->win);
            int shaped = client_is_shaped(st->dpy, c->win);
            int want_dec = st->ssd_enabled && (st->ob_theme != NULL) &&
                           client_should_decorate((int)c->is_csd, (int)c->is_splash,
                                                  (int)c->is_borderless, mwm_decor, shaped);
            c->is_undecorated = want_dec ? 0U : 1U;
            if (!want_dec && c->frame != None) {
                if (c->mode == CLIENT_FLOATING && !c->is_fullscreen && !c->is_maximized) {
                    int ix = c->x, iy = c->y, iw = c->width, ih = c->height;
                    frame_outer_to_inner(c->x, c->y, c->width, c->height,
                                         c->frame_l, c->frame_r, c->frame_t, c->frame_b,
                                         &ix, &iy, &iw, &ih);
                    c->x = ix; c->y = iy; c->width = iw; c->height = ih;
                }
                frame_destroy(st, c, !client_is_hidden(c));
                ewmh_set_frame_extents(st->dpy, c->win, 0, 0, 0, 0);
                wm_client_sync_geometry(st, c);
                wm_send_synthetic_configure_notify(st, c);
            } else if (want_dec && c->frame == None && !c->is_fullscreen) {
                if (c->mode == CLIENT_FLOATING && !c->is_maximized) {
                    int fl = 0, fr = 0, ft = 0, fb = 0;
                    frame_compute_extents(st->ob_theme, (int)c->can_resize, 0, 0, 1,
                                          &fl, &fr, &ft, &fb);
                    int ox = c->x, oy = c->y, ow = c->width, oh = c->height;
                    frame_inner_to_outer(c->x, c->y, c->width, c->height,
                                         fl, fr, ft, fb, &ox, &oy, &ow, &oh);
                    c->x = ox; c->y = oy; c->width = ow; c->height = oh;
                }
                frame_create(st, c);
                if (c->frame != None) {
                    ewmh_set_frame_extents(st->dpy, c->win, c->frame_l, c->frame_r, c->frame_t, c->frame_b);
                    if (!client_is_hidden(c)) XMapWindow(st->dpy, c->frame);
                    frame_render(st, c);
                    wm_client_sync_geometry(st, c);
                    wm_send_synthetic_configure_notify(st, c);
                }
            } else if (c->frame != None) {
                int ol = c->frame_l, or_e = c->frame_r, ot = c->frame_t, ob = c->frame_b;
                frame_layout_subwindows(st, c);
                ewmh_set_frame_extents(st->dpy, c->win, c->frame_l, c->frame_r, c->frame_t, c->frame_b);
                frame_render(st, c);
                if (c->frame_l != ol || c->frame_r != or_e ||
                    c->frame_t != ot || c->frame_b != ob) {
                    wm_send_synthetic_configure_notify(st, c);
                }
            }
        }
        wm_reflow_all(st);
        wm_restack_layers(st);
    }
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
    if (is_resize && c->is_shaded) return;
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
    workspace_set_anim_hint(st->dpy, client_outer_win(c), NULL);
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
    menu_hide(st->dpy, &st->desktop_menu);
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
