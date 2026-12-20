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
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include "actions.h"
#include "frame.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"

static unsigned long alloc_hex_pixel(Display *d, const char *hex, unsigned long fallback_px) {
    if (!d) return fallback_px;
    unsigned short r16 = 0, g16 = 0, b16 = 0;
    if (!config_parse_hex_color(hex, &r16, &g16, &b16)) {
        return fallback_px;
    }
    XColor xc;
    memset(&xc, 0, sizeof(xc));
    xc.red = r16;
    xc.green = g16;
    xc.blue = b16;
    xc.flags = DoRed | DoGreen | DoBlue;
    Colormap cmap = DefaultColormap(d, DefaultScreen(d));
    if (XAllocColor(d, cmap, &xc)) {
        return xc.pixel;
    }
    return fallback_px;
}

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
        execlp("sh", "sh", "-c",
               "if command -v muzuwm-settings >/dev/null 2>&1; then "
               "  exec wezterm start --always-new-process -- muzuwm-settings || exec x-terminal-emulator -e muzuwm-settings; "
               "fi",
               (char *)NULL);
        _exit(127);
    }

    int is_exec = (access(settings_cmd, X_OK) == 0);
    if (is_exec) {
        execlp("wezterm", "wezterm", "start", "--always-new-process", "--class", "muzuwm-settings", "--", settings_cmd, (char *)NULL);
        execlp("alacritty", "alacritty", "-e", settings_cmd, (char *)NULL);
        execlp("xterm", "xterm", "-bg", "black", "-fg", "white", "-T", "MUZUwm Settings", "-e", settings_cmd, (char *)NULL);
        execlp("x-terminal-emulator", "x-terminal-emulator", "-e", settings_cmd, (char *)NULL);
    } else {
        execlp("wezterm", "wezterm", "start", "--always-new-process", "--class", "muzuwm-settings", "--", "python3", settings_cmd, (char *)NULL);
        execlp("alacritty", "alacritty", "-e", "python3", settings_cmd, (char *)NULL);
        execlp("xterm", "xterm", "-bg", "black", "-fg", "white", "-T", "MUZUwm Settings", "-e", "python3", settings_cmd, (char *)NULL);
        execlp("x-terminal-emulator", "x-terminal-emulator", "-e", "python3", settings_cmd, (char *)NULL);
    }
    _exit(127);
}

void wm_load_appearance_settings(WmState *st) {
    if (!st) return;
    st->focus_follows_mouse_enabled = config_is_focus_follows_mouse_enabled();
    st->desktop_menu_enabled = config_is_desktop_menu_enabled();
    st->current_border_width = config_get_border_width();
    st->min_window_w = config_get_min_window_width();
    st->min_window_h = config_get_min_window_height();
    st->cfg.border_width = st->current_border_width;

    if (st->dpy) {
        int scr = DefaultScreen(st->dpy);
        char focus_hex[32], unfocus_hex[32];
        config_get_focus_border_color(focus_hex, sizeof(focus_hex));
        config_get_unfocus_border_color(unfocus_hex, sizeof(unfocus_hex));
        st->focus_border_pixel = alloc_hex_pixel(st->dpy, focus_hex, WhitePixel(st->dpy, scr));
        st->unfocus_border_pixel = alloc_hex_pixel(st->dpy, unfocus_hex, BlackPixel(st->dpy, scr));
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
    config_spawn_command(
        "if command -v mzshell >/dev/null 2>&1; then exec mzshell; "
        "elif command -v rofi >/dev/null 2>&1; then exec rofi -show drun; fi");
}

void wm_spawn_terminal(void) {
    config_spawn_command(
        "if command -v wezterm >/dev/null 2>&1; then "
        "  exec wezterm start --always-new-process; "
        "elif command -v alacritty >/dev/null 2>&1; then "
        "  exec alacritty; "
        "elif command -v xterm >/dev/null 2>&1; then "
        "  exec xterm; "
        "else "
        "  exec x-terminal-emulator; "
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

void wm_grab_client_mod_buttons(Display *d, Window w) {
    if (!d || w == None) return;
    const unsigned int mouse_locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int l = 0; l < 4; l++) {
        XGrabButton(d, Button1, Mod4Mask | mouse_locks[l], w, False,
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                    GrabModeAsync, GrabModeAsync, None, None);
        XGrabButton(d, Button1, Mod4Mask | ShiftMask | mouse_locks[l], w, False,
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                    GrabModeAsync, GrabModeAsync, None, None);
        XGrabButton(d, Button3, Mod4Mask | mouse_locks[l], w, False,
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                    GrabModeAsync, GrabModeAsync, None, None);
        XGrabButton(d, Button3, Mod4Mask | ShiftMask | mouse_locks[l], w, False,
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                    GrabModeAsync, GrabModeAsync, None, None);
    }
}

void wm_update_client_focus_button_grabs(Display *d, const Client *c) {
    if (!d || !c || c->win == None) return;
    const unsigned int mouse_locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int l = 0; l < 4; l++) {
        if (c->is_focused) {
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

void wm_start_client_drag(WmState *st, Client *c, int is_resize, int resize_dir,
                          int start_x, int start_y) {
    if (!st || !st->dpy || !c || !ewmh_can_drag_client(c)) return;
    if (is_resize && !c->can_fullscreen) return;
    int gs = XGrabPointer(st->dpy, st->root, False,
                          ButtonReleaseMask | PointerMotionMask,
                          GrabModeAsync, GrabModeAsync,
                          None, None, CurrentTime);
    wm_drag_commit_with_dir(&st->drag, c, is_resize, resize_dir, start_x, start_y, gs);
}

void wm_set_focused_client(WmState *st, Client *c) {
    if (!st || !st->dpy) return;
    Display *d = st->dpy;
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
            wm_apply_client_border(st, curr, st->current_border_width);
        }
    }
    Window active_win = ewmh_resolve_active_window(c);
    if (c && active_win != None) {
        int set_input = 1, send_take_focus = 0;
        client_get_focus_model(d, c->win, &set_input, &send_take_focus);
        if (set_input) {
            XSetInputFocus(d, c->win, RevertToPointerRoot, CurrentTime);
        }
        if (send_take_focus) {
            client_send_take_focus(d, c->win, st->last_x_time);
        }
    } else {
        XSetInputFocus(d, st->root, RevertToPointerRoot, CurrentTime);
    }
    ewmh_set_active_window(d, st->root, active_win);
}

void wm_dismiss_desktop_menu(WmState *st) {
    if (!st || !st->dpy) return;
    menu_hide(st->dpy, &st->desktop_menu);
    XUngrabPointer(st->dpy, CurrentTime);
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

void wm_refresh_struts_and_workarea(WmState *st) {
    if (!st || !st->dpy) return;
    if (st->monitor_count > 0) {
        monitor_apply_struts(st->monitors, st->monitor_count, st->strut_list,
                             st->total_screen_w, st->total_screen_h);
        int prim = 0;
        for (int i = 0; i < st->monitor_count; i++) {
            if (st->monitors[i].primary) { prim = i; break; }
        }
        int saved_bw = st->cfg.border_width;
        monitor_to_layout_config(&st->monitors[prim], st->cfg.master_count,
                                 st->cfg.current_workspace, &st->cfg);
        st->cfg.border_width = saved_bw;
        int wa_x = 0, wa_y = 0, wa_w = st->total_screen_w, wa_h = st->total_screen_h;
        monitor_calculate_global_workarea(st->monitors, st->monitor_count, st->strut_list,
                                          st->total_screen_w, st->total_screen_h,
                                          &wa_x, &wa_y, &wa_w, &wa_h);
        strut_apply_workarea_rect_desktops(st->dpy, st->root, wa_x, wa_y, wa_w, wa_h,
                                           st->num_workspaces);
    } else {
        int l = 0, r = 0, t = 0, b = 0;
        strut_calculate_insets(st->strut_list, st->total_screen_w, st->total_screen_h, &l, &r, &t, &b);
        st->cfg.top_inset = t;
        st->cfg.bottom_inset = b;
        strut_apply_workarea_rect_desktops(st->dpy, st->root, l, t,
                                           st->total_screen_w - l - r,
                                           st->total_screen_h - t - b,
                                           st->num_workspaces);
    }
}

int wm_get_pointer_monitor(WmState *st, int *out_px, int *out_py) {
    int rx = 0, ry = 0, wx = 0, wy = 0;
    Window rr = None, cr = None;
    unsigned int mask = 0;
    if (st && st->dpy && st->root != None &&
        XQueryPointer(st->dpy, st->root, &rr, &cr, &rx, &ry, &wx, &wy, &mask)) {
        if (out_px) *out_px = rx;
        if (out_py) *out_py = ry;
        return monitor_find_for_point(st->monitors, st->monitor_count, rx, ry);
    }
    if (out_px) *out_px = 0;
    if (out_py) *out_py = 0;
    return 0;
}

void wm_monitor_layout_for_client(WmState *st, const Client *c, LayoutConfig *out_cfg) {
    if (!st || !out_cfg) return;
    if (c && st->monitor_count > 0) {
        int m = monitor_find_for_rect(st->monitors, st->monitor_count, c->x, c->y, c->width, c->height);
        monitor_to_layout_config(&st->monitors[m], st->cfg.master_count, st->cfg.current_workspace, out_cfg);
        out_cfg->border_width = st->cfg.border_width;
    } else {
        *out_cfg = st->cfg;
    }
}

static int bsp_ws_valid(int ws) {
    return (ws >= 0 && ws < MAX_WORKSPACE_COUNT);
}

static void wm_apply_bsp_rect_to_client(Client *c, BspRect r, int bw) {
    if (!c) return;
    c->x = r.x;
    c->y = r.y;
    c->width = r.width - 2 * bw;
    c->height = r.height - 2 * bw;
    if (c->width < 10) c->width = 10;
    if (c->height < 10) c->height = 10;
}

static BspRect mon_cfg_bsp_bounds(const LayoutConfig *mon_cfg) {
    BspRect b = {
        .x = mon_cfg->mon_x + mon_cfg->left_inset,
        .y = mon_cfg->mon_y + mon_cfg->top_inset,
        .width = mon_cfg->screen_width - mon_cfg->left_inset - mon_cfg->right_inset,
        .height = mon_cfg->screen_height - mon_cfg->top_inset - mon_cfg->bottom_inset
    };
    if (b.width < 34) b.width = 34;
    if (b.height < 34) b.height = 34;
    return b;
}

static void wm_apply_single_bsp_snap(Client *c, BspRect bounds, int bw) {
    BspRect r = bounds;
    if (c->snap_state == SNAP_LEFT) {
        r.width = bounds.width / 2;
    } else if (c->snap_state == SNAP_RIGHT) {
        int half = bounds.width / 2;
        r.x = bounds.x + half;
        r.width = bounds.width - half;
    }
    wm_apply_bsp_rect_to_client(c, r, bw);
}

void wm_bsp_remove_client(WmState *st, Client *c) {
    if (!st || !c || !bsp_ws_valid(c->workspace)) return;
    bsp_tree_remove(&st->bsp_trees[c->workspace], c->win);
}

static void wm_bsp_insert_if_eligible(WmState *st, Client *c) {
    if (!st || !c || !st->tiling_mode_enabled || !bsp_ws_valid(c->workspace)) return;
    if (c->mode != CLIENT_TILED || c->is_minimized || c->is_fullscreen || c->is_maximized) return;
    bsp_tree_insert(&st->bsp_trees[c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
}

void wm_bsp_place_client_snap(WmState *st, Client *c, SnapState snap) {
    if (!st || !c || !bsp_ws_valid(c->workspace)) return;
    if (c->is_minimized || c->is_fullscreen || c->is_maximized) return;
    c->mode = CLIENT_TILED;
    c->snap_state = snap;
    if (!st->tiling_mode_enabled) return;

    BspTree *tree = &st->bsp_trees[c->workspace];
    bsp_tree_remove(tree, c->win);
    BspPreselDir presel = BSP_PRESEL_NONE;
    if (snap == SNAP_LEFT) presel = BSP_PRESEL_WEST;
    else if (snap == SNAP_RIGHT) presel = BSP_PRESEL_EAST;

    /* For SNAP_LEFT anchor on leftmost leaf; for SNAP_RIGHT leave anchor None
     * so bsp_tree_insert() targets the rightmost leaf. */
    Window anchor = None;
    if (snap == SNAP_LEFT && tree->root) {
        Window first_leaf = None;
        if (bsp_tree_compute_rects(tree, (BspRect){0, 0, 100, 100}, &first_leaf, NULL, 1) == 1) {
            anchor = first_leaf;
        }
    }
    bsp_tree_insert(tree, c->win, anchor, presel, 0.5);
}

static int bsp_preview_float_slot(WmState *st, int ws, const LayoutConfig *mon_cfg,
                                  int mon_idx, const Client *exclude, BspRect *out_rect) {
    if (!st || !bsp_ws_valid(ws) || !mon_cfg || !out_rect) return 0;
    BspRect bounds = mon_cfg_bsp_bounds(mon_cfg);
    if (st->bsp_trees[ws].root != NULL) {
        return bsp_tree_preview_next_rect(&st->bsp_trees[ws], bounds, None,
                                          BSP_PRESEL_NONE, 0.5, out_rect);
    }

    int cap = 0;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr == exclude || curr->is_minimized || curr->is_fullscreen ||
            curr->is_splash || curr->transient_for != None) continue;
        if (!curr->is_sticky && curr->workspace != ws) continue;
        if (st->monitor_count > 0 &&
            monitor_find_for_rect(st->monitors, st->monitor_count,
                                  curr->x, curr->y, curr->width, curr->height) != mon_idx) continue;
        cap++;
    }

    BspTree tmp;
    bsp_tree_init(&tmp, st->bsp_trees[ws].scheme);
    if (cap > 0) {
        Client *stack_arr[64];
        Client **arr = (cap <= 64) ? stack_arr : malloc((size_t)cap * sizeof(*arr));
        if (arr) {
            int n = 0;
            for (Client *curr = st->clients; curr && n < cap; curr = curr->next) {
                if (curr == exclude || curr->is_minimized || curr->is_fullscreen ||
                    curr->is_splash || curr->transient_for != None) continue;
                if (!curr->is_sticky && curr->workspace != ws) continue;
                if (st->monitor_count > 0 &&
                    monitor_find_for_rect(st->monitors, st->monitor_count,
                                          curr->x, curr->y, curr->width, curr->height) != mon_idx) continue;
                arr[n++] = curr;
            }
            for (int i = n - 1; i >= 0; i--) {
                bsp_tree_insert(&tmp, arr[i]->win, None, BSP_PRESEL_NONE, 0.5);
            }
            if (arr != stack_arr) free(arr);
        }
    }
    int ok = bsp_tree_preview_next_rect(&tmp, bounds, None, BSP_PRESEL_NONE, 0.5, out_rect);
    bsp_tree_free(&tmp);
    return ok;
}

static void wm_reflow_bsp_monitor(WmState *st, int mon_idx, const LayoutConfig *mon_cfg, int ws) {
    if (!bsp_ws_valid(ws)) return;
    BspTree *tree = &st->bsp_trees[ws];
    if (!tree->root) return;

    int total = 0;
    for (Client *c = st->clients; c; c = c->next) total++;
    if (total <= 0) return;

    Window stack_wins[64];
    BspRect stack_rects[64];
    Window *wins = (total <= 64) ? stack_wins : malloc((size_t)total * sizeof(*wins));
    BspRect *rects = (total <= 64) ? stack_rects : malloc((size_t)total * sizeof(*rects));
    if (!wins || !rects) {
        if (wins && wins != stack_wins) free(wins);
        if (rects && rects != stack_rects) free(rects);
        return;
    }

    int bw = (mon_cfg->border_width > 0) ? mon_cfg->border_width : 0;
    BspRect bounds = mon_cfg_bsp_bounds(mon_cfg);
    int n = bsp_tree_compute_rects(tree, bounds, wins, rects, total);

    if (st->monitor_count <= 1) {
        if (n == 1) {
            Client *c = client_find(st->clients, wins[0]);
            if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen &&
                !c->is_maximized && (c->workspace == ws || c->is_sticky)) {
                wm_apply_single_bsp_snap(c, bounds, bw);
            }
        } else {
            for (int i = 0; i < n; i++) {
                Client *c = client_find(st->clients, wins[i]);
                if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen &&
                    !c->is_maximized && (c->workspace == ws || c->is_sticky)) {
                    wm_apply_bsp_rect_to_client(c, rects[i], bw);
                }
            }
        }
    } else {
        int on_mon = 0, other_mon = 0;
        for (int i = 0; i < n; i++) {
            Client *c = client_find(st->clients, wins[i]);
            if (!c || c->mode != CLIENT_TILED || c->is_minimized || c->is_fullscreen || c->is_maximized) continue;
            if (monitor_find_for_rect(st->monitors, st->monitor_count,
                                      c->x, c->y, c->width, c->height) == mon_idx) {
                on_mon++;
            } else {
                other_mon++;
            }
        }
        if (on_mon > 0 && other_mon == 0) {
            if (n == 1) {
                Client *c = client_find(st->clients, wins[0]);
                if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                    wm_apply_single_bsp_snap(c, bounds, bw);
                }
            } else {
                for (int i = 0; i < n; i++) {
                    Client *c = client_find(st->clients, wins[i]);
                    if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
                        wm_apply_bsp_rect_to_client(c, rects[i], bw);
                    }
                }
            }
        } else if (on_mon > 0) {
            BspTree sub;
            bsp_tree_init(&sub, tree->scheme);
            for (int i = 0; i < n; i++) {
                Client *c = client_find(st->clients, wins[i]);
                if (!c || c->mode != CLIENT_TILED || c->is_minimized || c->is_fullscreen || c->is_maximized) continue;
                if (monitor_find_for_rect(st->monitors, st->monitor_count,
                                          c->x, c->y, c->width, c->height) == mon_idx) {
                    bsp_tree_insert(&sub, c->win, None, BSP_PRESEL_NONE, 0.5);
                }
            }
            int sn = bsp_tree_compute_rects(&sub, bounds, wins, rects, total);
            for (int i = 0; i < sn; i++) {
                Client *c = client_find(st->clients, wins[i]);
                if (!c) continue;
                if (sn == 1) wm_apply_single_bsp_snap(c, bounds, bw);
                else wm_apply_bsp_rect_to_client(c, rects[i], bw);
            }
            bsp_tree_free(&sub);
        }
    }

    if (wins != stack_wins) free(wins);
    if (rects != stack_rects) free(rects);
}

void wm_reflow_all(WmState *st) {
    if (!st || !st->dpy) return;
    if (st->tiling_mode_enabled) {
        if (st->monitor_count <= 0) {
            wm_reflow_bsp_monitor(st, 0, &st->cfg, st->cfg.current_workspace);
        } else {
            for (int m = 0; m < st->monitor_count; m++) {
                LayoutConfig mon_cfg;
                monitor_to_layout_config(&st->monitors[m], st->cfg.master_count,
                                         st->cfg.current_workspace, &mon_cfg);
                mon_cfg.border_width = st->cfg.border_width;
                wm_reflow_bsp_monitor(st, m, &mon_cfg, st->cfg.current_workspace);
            }
        }
    } else if (st->monitor_count <= 0) {
        int count = client_count_tiled(st->clients);
        layout_calculate(&st->cfg, st->clients, count);
    } else {
        for (int m = 0; m < st->monitor_count; m++) {
            LayoutConfig mon_cfg;
            monitor_to_layout_config(&st->monitors[m], st->cfg.master_count,
                                     st->cfg.current_workspace, &mon_cfg);
            mon_cfg.border_width = st->cfg.border_width;
            Client *tiled[128];
            int idx = 0;
            for (Client *curr = st->clients; curr && idx < 128; curr = curr->next) {
                if (curr->mode == CLIENT_TILED && !curr->is_minimized && !curr->is_fullscreen &&
                    (curr->workspace == st->cfg.current_workspace || curr->is_sticky) &&
                    monitor_find_for_rect(st->monitors, st->monitor_count,
                                          curr->x, curr->y, curr->width, curr->height) == m) {
                    tiled[idx++] = curr;
                }
            }
            if (idx > 0) {
                for (int i = 0; i < idx / 2; i++) {
                    Client *tmp = tiled[i];
                    tiled[i] = tiled[idx - 1 - i];
                    tiled[idx - 1 - i] = tmp;
                }
                layout_calculate_clients(&mon_cfg, tiled, idx);
            }
        }
    }

    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_minimized || c->is_fullscreen ||
            (!c->is_sticky && c->workspace != st->cfg.current_workspace)) continue;
        if (c->mode == CLIENT_TILED || c->is_maximized) {
            if (c->is_maximized) {
                LayoutConfig mon_cfg;
                wm_monitor_layout_for_client(st, c, &mon_cfg);
                int bw = (mon_cfg.border_width > 0) ? mon_cfg.border_width : 0;
                int mw = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset - 2 * bw;
                int mh = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * bw;
                if (mw < 10) mw = 10;
                if (mh < 10) mh = 10;
                c->x = mon_cfg.mon_x + mon_cfg.left_inset;
                c->y = mon_cfg.mon_y + mon_cfg.top_inset;
                c->width = mw;
                c->height = mh;
            }
            wm_client_sync_geometry(st, c);
        }
    }
    XFlush(st->dpy);
}

void wm_restack_layers(WmState *st) {
    if (!st || !st->dpy || st->root == None) return;

    int total = 0;
    for (Client *c = st->clients; c; c = c->next) {
        if (!c->is_minimized && !c->ws_hidden) total++;
    }
    if (total <= 1) {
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
            if (!c || c->is_minimized || c->ws_hidden) continue;
            if (client_outer_win(c) != children[i]) continue;
            if (n < total) arr[n++] = c;
        }
        XFree(children);
    }
    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_minimized || c->ws_hidden) continue;
        int seen = 0;
        for (int i = 0; i < n; i++) {
            if (arr[i] == c) { seen = 1; break; }
        }
        if (!seen && n < total) arr[n++] = c;
    }

    ewmh_sort_clients_by_effective_layer(arr, n, st->clients);
    for (int i = 0; i < n; i++) {
        top_to_bottom[i] = client_outer_win(arr[n - 1 - i]);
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
    XRaiseWindow(st->dpy, client_outer_win(target_c));

    for (Client *c = st->clients; c; c = c->next) {
        if (c == target_c || c->is_minimized ||
            (!c->is_sticky && c->workspace != target_c->workspace)) continue;
        if (c->transient_for == target_c->win) {
            XRaiseWindow(st->dpy, client_outer_win(c));
            for (Client *gc = st->clients; gc; gc = gc->next) {
                if (gc == c || gc == target_c || gc->is_minimized ||
                    (!gc->is_sticky && gc->workspace != target_c->workspace)) continue;
                if (gc->transient_for == c->win) {
                    XRaiseWindow(st->dpy, client_outer_win(gc));
                }
            }
        }
    }
    wm_restack_layers(st);
}

void wm_activate_client(WmState *st, Client *target_c) {
    if (!st || !st->dpy || !target_c) return;

    int switched = 0;
    if (!target_c->is_sticky && target_c->workspace != st->cfg.current_workspace) {
        switched = workspace_switch(st->dpy, st->root, st->clients, &st->cfg,
                                    target_c->workspace, st->num_workspaces, NULL);
    }

    if (target_c->is_minimized) {
        target_c->is_minimized = 0;
        wm_bsp_insert_if_eligible(st, target_c);
        ewmh_set_wm_state(st->dpy, target_c->win, NormalState);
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
        wm_set_focused_client(st, next_focus);
        if (next_focus) wm_raise_client_with_transients(st, next_focus);
        wm_reflow_all(st);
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
            if (bsp_ws_valid(old_ws)) {
                bsp_tree_remove(&st->bsp_trees[old_ws], c->win);
            }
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
        if (curr->is_focused && !curr->is_minimized &&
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
                if (!c || c->is_minimized || c->ws_hidden) continue;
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
            if (c->is_minimized || c->ws_hidden) continue;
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
        client_toggle_maximize(st->dpy, c, &dst_cfg);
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
        SizeLimits lim;
        client_get_size_limits_ex(st->dpy, c->win, dww, dwh, 0, def_min_w, def_min_h, &lim);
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
    wm_reflow_all(st);
    if (!c->is_minimized && !c->ws_hidden) {
        wm_raise_client_with_transients(st, c);
        wm_set_focused_client(st, c);
    }
}

void wm_minimize_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->is_minimized) return;
    if (wm_drag_should_cancel(&st->drag, c)) {
        wm_cancel_active_drag(st);
    }
    int was_focused = c->is_focused;
    c->is_minimized = 1;
    c->is_focused = 0;
    wm_bsp_remove_client(st, c);
    ewmh_set_wm_state(st->dpy, c->win, IconicState);
    ewmh_sync_client_state_all(st->dpy, c);
    Window outer = client_outer_win(c);
    if (outer != None) {
        workspace_set_slide_hint(st->dpy, outer, NULL);
        if (c->frame == None) {
            c->ignore_unmap++;
        }
        XUnmapWindow(st->dpy, outer);
    }
    if (was_focused) {
        wm_update_client_focus_button_grabs(st->dpy, c);
        Client *next_focus = NULL;
        for (Client *curr = st->clients; curr; curr = curr->next) {
            if (!curr->is_minimized &&
                (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
                next_focus = curr;
                break;
            }
        }
        wm_set_focused_client(st, next_focus);
    }
    wm_reflow_all(st);
}

void wm_client_call_back_slot(WmState *st, int slot) {
    if (!st || !st->dpy || !st->clients || slot <= 0) return;
    Client *target_c = client_find_by_slot(st->clients, slot);
    wm_activate_client(st, target_c);
}

void wm_grab_alttab_keys(WmState *st, int enable) {
    if (!st || !st->dpy || st->root == None) return;
    const KeySym keys[2] = { XK_Tab, XK_grave };
    const unsigned int locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int k = 0; k < 2; k++) {
        KeyCode kc = XKeysymToKeycode(st->dpy, keys[k]);
        if (kc == 0) continue;
        for (int l = 0; l < 4; l++) {
            if (enable) {
                XGrabKey(st->dpy, kc, Mod1Mask | locks[l], st->root, True, GrabModeAsync, GrabModeAsync);
                XGrabKey(st->dpy, kc, Mod1Mask | ShiftMask | locks[l], st->root, True, GrabModeAsync, GrabModeAsync);
            } else {
                XUngrabKey(st->dpy, kc, Mod1Mask | locks[l], st->root);
                XUngrabKey(st->dpy, kc, Mod1Mask | ShiftMask | locks[l], st->root);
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

void wm_grab_tiling_mode_keys(WmState *st, int enable) {
    if (!st || !st->dpy || st->root == None) return;
    const unsigned int locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int i = 0; i < st->sc.count; i++) {
        ShortcutActionType t = st->sc.bindings[i].type;
        if (t < SHORTCUT_ACT_FREE_MOVE_LEFT || t > SHORTCUT_ACT_FREE_MOVE_DOWN) continue;
        KeyCode kc = XKeysymToKeycode(st->dpy, st->sc.bindings[i].keysym);
        if (kc == 0) continue;
        for (int l = 0; l < 4; l++) {
            if (enable) {
                XGrabKey(st->dpy, kc, st->sc.bindings[i].mod_mask | locks[l], st->root, True,
                         GrabModeAsync, GrabModeAsync);
            } else {
                XUngrabKey(st->dpy, kc, st->sc.bindings[i].mod_mask | locks[l], st->root);
            }
        }
    }
    const KeySym ctrl_arrows[2] = { XK_Left, XK_Right };
    for (int k = 0; k < 2; k++) {
        KeyCode kc = XKeysymToKeycode(st->dpy, ctrl_arrows[k]);
        if (kc == 0) continue;
        for (int l = 0; l < 4; l++) {
            if (enable) {
                XGrabKey(st->dpy, kc, ControlMask | locks[l], st->root, True,
                         GrabModeAsync, GrabModeAsync);
            } else {
                XUngrabKey(st->dpy, kc, ControlMask | locks[l], st->root);
            }
        }
    }
}

void wm_toggle_tiling_mode(WmState *st) {
    if (!st) return;
    if (st->tiling_mode_enabled) {
        st->tiling_mode_enabled = 0;
        wm_grab_tiling_mode_keys(st, 0);
        for (Client *curr = st->clients; curr; curr = curr->next) {
            if (curr->mode == CLIENT_TILED) {
                curr->mode = CLIENT_FLOATING;
                curr->snap_state = SNAP_NONE;
            }
            if (curr->is_maximized && curr->saved_mode == CLIENT_TILED) {
                curr->saved_mode = CLIENT_FLOATING;
            }
            if (curr->is_fullscreen && curr->saved_fs_mode == CLIENT_TILED) {
                curr->saved_fs_mode = CLIENT_FLOATING;
            }
        }
        for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
            bsp_tree_free(&st->bsp_trees[i]);
        }
        return;
    }

    st->tiling_mode_enabled = 1;
    wm_grab_tiling_mode_keys(st, 1);
    for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
        bsp_tree_free(&st->bsp_trees[i]);
        bsp_tree_init(&st->bsp_trees[i], BSP_SCHEME_LONGEST_SIDE);
    }

    int total = 0;
    for (Client *curr = st->clients; curr; curr = curr->next) total++;
    if (total > 0) {
        Client *stack_arr[64];
        Client **arr = (total <= 64) ? stack_arr : malloc((size_t)total * sizeof(*arr));
        if (arr) {
            int n = 0;
            for (Client *curr = st->clients; curr && n < total; curr = curr->next) {
                arr[n++] = curr;
            }
            for (int i = n - 1; i >= 0; i--) {
                Client *c = arr[i];
                if (c->is_minimized || c->is_fullscreen || c->is_maximized ||
                    c->is_splash || c->transient_for != None) continue;
                c->mode = CLIENT_TILED;
                c->snap_state = SNAP_NONE;
                if (bsp_ws_valid(c->workspace)) {
                    bsp_tree_insert(&st->bsp_trees[c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
                }
            }
            if (arr != stack_arr) free(arr);
        }
    }
    wm_reflow_all(st);
}

void wm_free_move_client(WmState *st, Client *c, int dx, int dy) {
    if (!st || !st->dpy || !c || c->is_minimized || c->is_fullscreen) return;
    if (ewmh_begin_move_clears_maximized(c)) {
        ewmh_sync_client_state_all(st->dpy, c);
    }
    wm_bsp_remove_client(st, c);
    c->mode = CLIENT_FLOATING;
    c->snap_state = SNAP_NONE;

    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    int bw = (c->is_borderless || mon_cfg.border_width <= 0) ? 0 : mon_cfg.border_width;
    int work_x = mon_cfg.mon_x + mon_cfg.left_inset;
    int work_y = mon_cfg.mon_y + mon_cfg.top_inset;
    int work_w = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset - 2 * bw;
    int work_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * bw;
    int max_x = work_x + work_w - c->width;
    int max_y = work_y + work_h - c->height;
    if (max_x < work_x) max_x = work_x;
    if (max_y < work_y) max_y = work_y;

    int nx = c->x + dx;
    int ny = c->y + dy;
    if (nx < work_x) nx = work_x;
    if (nx > max_x) nx = max_x;
    if (ny < work_y) ny = work_y;
    if (ny > max_y) ny = max_y;
    c->x = nx;
    c->y = ny;

    wm_client_sync_geometry(st, c);
    if (c->frame != None) {
        wm_send_synthetic_configure_notify(st, c);
    }
    XFlush(st->dpy);
}

void wm_toggle_maximize_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || !c->can_fullscreen || c->is_fullscreen) return;
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    client_toggle_maximize(st->dpy, c, &mon_cfg);
    if (c->is_maximized) {
        wm_bsp_remove_client(st, c);
    } else {
        wm_bsp_insert_if_eligible(st, c);
    }
    ewmh_sync_client_state_all(st->dpy, c);
    wm_reflow_all(st);
}

void wm_apply_fullscreen_client(WmState *st, Client *c, int want) {
    if (!st || !st->dpy || !c || want == c->is_fullscreen) return;
    if (want && wm_drag_should_cancel(&st->drag, c)) {
        wm_cancel_active_drag(st);
    }
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    ewmh_apply_fullscreen(st->dpy, c, &mon_cfg, want);
    if (want) {
        wm_bsp_remove_client(st, c);
    } else {
        wm_bsp_insert_if_eligible(st, c);
        wm_apply_client_border(st, c, st->cfg.border_width);
        wm_reflow_all(st);
    }
    ewmh_sync_client_state_all(st->dpy, c);
    wm_restack_layers(st);
}

void wm_client_manage(WmState *st, Window w) {
    if (!st || !st->dpy || w == None || client_find(st->clients, w)) return;
    Display *d = st->dpy;

    XWindowAttributes wa;
    if (!XGetWindowAttributes(d, w, &wa) || wa.override_redirect) return;

    WindowType wtype = client_get_window_type(d, w);
    Window trans = client_get_transient_for(d, w);

    if (!client_should_manage_as_normal(wtype)) {
        XMapWindow(d, w);
        if (wtype == WIN_TYPE_DESKTOP) {
            XLowerWindow(d, w);
        } else {
            XRaiseWindow(d, w);
        }
        return;
    }

    int is_csd = client_is_csd(d, w);
    int can_fs = client_supports_fullscreen(d, w);
    if (wtype == WIN_TYPE_DIALOG || wtype == WIN_TYPE_UTILITY || wtype == WIN_TYPE_SPLASH) {
        can_fs = 0;
    }

    Client *parent = (trans != None) ? client_find(st->clients, trans) : NULL;

    int mon_idx = 0;
    if (parent && st->monitor_count > 0) {
        mon_idx = monitor_find_for_rect(st->monitors, st->monitor_count,
                                        parent->x, parent->y, parent->width, parent->height);
    } else if (st->monitor_count > 0) {
        mon_idx = wm_get_pointer_monitor(st, NULL, NULL);
    }
    LayoutConfig mon_cfg = st->cfg;
    if (st->monitor_count > 0) {
        monitor_to_layout_config(&st->monitors[mon_idx], st->cfg.master_count,
                                 st->cfg.current_workspace, &mon_cfg);
        mon_cfg.border_width = st->cfg.border_width;
    }

    int init_x = mon_cfg.mon_x + mon_cfg.left_inset;
    int init_y = mon_cfg.mon_y + mon_cfg.top_inset;
    int win_w = 600, win_h = 400;
    int bw = (mon_cfg.border_width > 0) ? mon_cfg.border_width : 0;
    int avail_w = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset - 2 * bw;
    int avail_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * bw;
    if (avail_w < 10) avail_w = 10;
    if (avail_h < 10) avail_h = 10;

    if (parent && ((wa.x == 0 && wa.y == 0) || wtype == WIN_TYPE_DIALOG)) {
        client_center_over_parent(parent->x, parent->y, parent->width, parent->height,
                                  mon_cfg.mon_x + mon_cfg.left_inset, mon_cfg.mon_y + mon_cfg.top_inset,
                                  avail_w, avail_h,
                                  wa.width, wa.height,
                                  &init_x, &init_y, &win_w, &win_h);
    } else {
        int rel_x = (wa.x > 0 || wa.y > 0) ? (wa.x - mon_cfg.mon_x - mon_cfg.left_inset) : 0;
        int rel_y = (wa.x > 0 || wa.y > 0) ? (wa.y - mon_cfg.mon_y) : 0;
        client_resolve_initial_geometry(avail_w, mon_cfg.screen_height,
                                        mon_cfg.top_inset, mon_cfg.bottom_inset + 2 * bw,
                                        rel_x, rel_y, wa.width, wa.height,
                                        1 /* borderless */,
                                        &init_x, &init_y, &win_w, &win_h);
        init_x += mon_cfg.mon_x + mon_cfg.left_inset;
        init_y += mon_cfg.mon_y;
    }

    client_add(&st->clients, w, CLIENT_FLOATING);
    Client *c = client_find(st->clients, w);
    if (!c) return;

    c->frame = None;
    c->is_csd = is_csd;
    c->is_splash = (wtype == WIN_TYPE_SPLASH) ? 1 : 0;
    c->workspace = parent ? parent->workspace : st->cfg.current_workspace;
    c->transient_for = trans;
    c->x = init_x;
    c->y = init_y;
    c->width = win_w;
    c->height = win_h;
    c->can_fullscreen = can_fs;
    client_get_title(d, w, c->title, sizeof(c->title));

    XAddToSaveSet(d, w);
    XSelectInput(d, w, CLIENT_EVENT_MASK);

    wm_grab_client_mod_buttons(d, w);
    wm_update_client_focus_button_grabs(d, c);

    ewmh_set_frame_extents(d, w, 0, 0, 0, 0);
    ewmh_set_allowed_actions(d, w, can_fs);
    ewmh_set_wm_state(d, w, NormalState);
    if (st->has_xsync) {
        wm_sync_client_attach(d, c, st->atoms.net_wm_sync_request_counter);
    }
    workspace_set_slide_hint(d, w, NULL);
    ewmh_read_initial_ext_states(d, c);
    if (parent && parent->is_sticky) {
        c->is_sticky = 1;
    }

    WindowRule rule;
    int rule_matched = 0;
    {
        XClassHint ch;
        memset(&ch, 0, sizeof(ch));
        const char *res_class = NULL;
        const char *res_name = NULL;
        int has_ch = XGetClassHint(d, w, &ch);
        if (has_ch) {
            res_class = ch.res_class;
            res_name = ch.res_name;
        }
        rule_matched = config_rules_match_client(&st->rules, res_class, res_name, c->title, &rule);
        if (has_ch) {
            if (ch.res_name) XFree(ch.res_name);
            if (ch.res_class) XFree(ch.res_class);
        }
    }

    int eff_bw = (mon_cfg.border_width > 0) ? mon_cfg.border_width : 0;
    if (rule_matched) {
        if (rule.has_workspace) {
            int ws = rule.workspace;
            int max_ws = (st->num_workspaces > 0) ? (st->num_workspaces - 1) : 0;
            if (ws < 0) ws = 0;
            if (ws > max_ws) ws = max_ws;
            c->workspace = ws;
        }
        if (rule.has_mode) {
            c->mode = rule.mode;
        }
        if (rule.has_border) {
            c->is_borderless = (rule.border == 0) ? 1U : 0U;
            if (c->is_borderless) {
                eff_bw = 0;
                mon_cfg.border_width = 0;
            }
        }
        if (rule.has_size || (rule.has_center && rule.center)) {
            int eff_avail_w = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset - 2 * eff_bw;
            int eff_avail_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * eff_bw;
            if (eff_avail_w < 10) eff_avail_w = 10;
            if (eff_avail_h < 10) eff_avail_h = 10;
            if (rule.has_size) {
                int rw = rule.width;
                int rh = rule.height;
                if (rw > eff_avail_w) rw = eff_avail_w;
                if (rh > eff_avail_h) rh = eff_avail_h;
                if (rw < 10) rw = 10;
                if (rh < 10) rh = 10;
                c->width = rw;
                c->height = rh;
            }
            if (rule.has_center && rule.center) {
                int cx = mon_cfg.mon_x + mon_cfg.left_inset + (eff_avail_w - c->width) / 2;
                int cy = mon_cfg.mon_y + mon_cfg.top_inset + (eff_avail_h - c->height) / 2;
                if (cx < mon_cfg.mon_x + mon_cfg.left_inset) cx = mon_cfg.mon_x + mon_cfg.left_inset;
                if (cy < mon_cfg.mon_y + mon_cfg.top_inset) cy = mon_cfg.mon_y + mon_cfg.top_inset;
                c->x = cx;
                c->y = cy;
            }
        }
        if (rule.has_sticky) {
            c->is_sticky = rule.sticky ? 1U : 0U;
        }
        if (rule.has_layer) {
            int want_above = (rule.layer > 0) ? 1 : 0;
            int want_below = (rule.layer < 0) ? 1 : 0;
            ewmh_apply_layer_state(c, want_above, want_below);
        }
    }

    int want_fs = (rule_matched && rule.has_fullscreen)
        ? (rule.fullscreen != 0)
        : ewmh_window_has_fullscreen_state(d, w);
    int want_focus = (rule_matched && rule.has_focus)
        ? (rule.focus != 0)
        : 1;
    int is_normal_auto = (parent == NULL && wtype != WIN_TYPE_DIALOG &&
                          wtype != WIN_TYPE_UTILITY && wtype != WIN_TYPE_SPLASH);
    if (!want_fs && is_normal_auto && !(rule_matched && rule.has_mode)) {
        c->mode = (st->tiling_mode_enabled || st->new_window_behavior == CLIENT_TILED)
            ? CLIENT_TILED
            : CLIENT_FLOATING;
    }
    int float_like_tile = (!want_fs && is_normal_auto && c->mode == CLIENT_FLOATING &&
                           !(rule_matched && (rule.has_mode || rule.has_size || rule.has_center)));
    if (float_like_tile) {
        BspRect slot;
        if (bsp_preview_float_slot(st, c->workspace, &mon_cfg, mon_idx, c, &slot)) {
            wm_apply_bsp_rect_to_client(c, slot, eff_bw);
        }
    }

    wm_apply_client_border(st, c, st->cfg.border_width);
    workspace_set_client_sticky(d, w, c->is_sticky, c->workspace);
    if (!c->is_sticky && c->workspace != st->cfg.current_workspace) {
        c->ws_hidden = 1;
        if (want_fs) {
            ewmh_apply_fullscreen(d, c, &mon_cfg, 1);
        } else {
            wm_bsp_insert_if_eligible(st, c);
            XMoveResizeWindow(d, w, c->x, c->y, (unsigned int)c->width, (unsigned int)c->height);
        }
        ewmh_sync_client_state_all(d, c);
    } else {
        int want_max = (!want_fs && can_fs && ewmh_window_has_maximized_state(d, w));
        if (want_fs) {
            wm_apply_fullscreen_client(st, c, 1);
        } else if (want_max) {
            client_toggle_maximize(d, c, &mon_cfg);
        } else if (c->mode == CLIENT_TILED) {
            wm_bsp_insert_if_eligible(st, c);
            wm_reflow_all(st);
        } else {
            XMoveResizeWindow(d, w, c->x, c->y, (unsigned int)c->width, (unsigned int)c->height);
        }
        XMapWindow(d, w);
        if (want_focus) {
            int was_focused = c->is_focused;
            wm_set_focused_client(st, c);
            if (was_focused == c->is_focused) {
                ewmh_sync_client_state_all(d, c);
            }
        } else {
            ewmh_sync_client_state_all(d, c);
        }
    }
    wm_restack_layers(st);
}

void wm_client_teardown(WmState *st, Window w) {
    if (!st || !st->dpy || w == None) return;
    Client *c = client_find_by_any(st->clients, w);
    if (!c) return;

    if (st->drag.client == c) {
        wm_cancel_active_drag(st);
    }

    Window win = c->win;
    int was_focused = c->is_focused;
    wm_bsp_remove_client(st, c);
    wm_sync_client_detach(st->dpy, c);
    client_remove(&st->clients, win);
    wm_update_ewmh_client_list(st);

    if (was_focused) {
        Client *next_focus = NULL;
        for (Client *curr = st->clients; curr; curr = curr->next) {
            if (!curr->is_minimized &&
                (curr->workspace == st->cfg.current_workspace || curr->is_sticky)) {
                next_focus = curr;
                break;
            }
        }
        wm_set_focused_client(st, next_focus);
    }
    wm_reflow_all(st);
}
