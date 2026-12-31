// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY


#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include "actions_internal.h"
#include "ping.h"
#include "colormap.h"
#include "frame.h"
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"
#include "shape.h"

void wm_sync_client_deco_frame(WmState *st, Client *c, int map_now) {
    if (!st || !st->dpy || !c) return;
    int fl = 0, fr = 0, ft = 0, fb = 0;
    beb4u_frame_extents(&st->beb4u, c, &fl, &fr, &ft, &fb);
    int want_frame = (fl > 0 || fr > 0 || ft > 0 || fb > 0);
    if (want_frame) {
        if (c->frame == None) {
            if (wm_client_ensure_deco_frame(st, c, map_now) && c->frame != None) {
                wm_grab_client_mod_buttons(st, c->frame);
            }
        } else {
            int dl = fl - c->frame_left;
            int dr = fr - c->frame_right;
            int dt = ft - c->frame_th;
            int db = fb - c->frame_bottom;
            if (dl != 0 || dr != 0 || dt != 0 || db != 0) {
                if (c->is_maximized && !c->is_fullscreen) {
                    c->saved_width = (c->saved_width + dl + dr > 10) ? (c->saved_width + dl + dr) : 10;
                    c->saved_height = (c->saved_height + dt + db > 10) ? (c->saved_height + dt + db) : 10;
                } else if (c->mode == CLIENT_FLOATING && !c->is_fullscreen) {
                    c->width = (c->width + dl + dr > fl + fr + 1) ? (c->width + dl + dr) : (fl + fr + 1);
                    c->height = (c->height + dt + db > ft + fb + 1) ? (c->height + dt + db) : (ft + fb + 1);
                }
                c->frame_left = fl;
                c->frame_right = fr;
                c->frame_th = ft;
                c->frame_bottom = fb;
                ewmh_set_frame_extents(st->dpy, c->win, fl, fr, ft, fb);
                wm_client_sync_geometry(st, c);
            }
            wm_client_render_titlebar(st, c);
        }
    } else if (c->frame != None) {
        if (c->is_shaded) {
            c->is_shaded = 0;
            ewmh_sync_client_state_all(st->dpy, c);
        }
        wm_client_destroy_deco_frame(st, c, map_now);
    }
    ewmh_set_allowed_actions_mwm(st->dpy, c->win, (int)c->can_fullscreen, ewmh_client_can_shade(c), c->mwm_funcs);
}

void wm_set_client_sticky(WmState *st, Client *c, int want, int *out_reflow, int *out_restack) {
    if (!st || !st->dpy || !c) return;
    int norm = want ? 1 : 0;
    if (norm == (int)c->is_sticky) return;

    c->is_sticky = (unsigned int)norm;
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
            if (out_reflow) *out_reflow = 1;
            if (out_restack) *out_restack = 1;
        }
        if (c->ws_hidden) {
            c->ws_hidden = 0;
            if (!c->is_minimized) {
                if (c->frame != None && c->win != None) {
                    XMapWindow(st->dpy, c->win);
                }
                Window outer = client_outer_win(c);
                if (outer != None) XMapWindow(st->dpy, outer);
                if (out_restack) *out_restack = 1;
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
            if (out_reflow) *out_reflow = 1;
            if (out_restack) *out_restack = 1;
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
                Client *next_focus = client_pick_mru_focus(st->clients, st->cfg.current_workspace, c);
                wm_set_focused_client(st, next_focus);
            }
            if (out_restack) *out_restack = 1;
        }
    }
}

void wm_sync_bypass_compositor(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None || st->atoms.net_wm_bypass_compositor == None) return;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    int val = 0;
    if (XGetWindowProperty(st->dpy, c->win, st->atoms.net_wm_bypass_compositor, 0, 1L, False,
                           XA_CARDINAL, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 1) {
            val = ewmh_parse_bypass_compositor(((const long *)prop)[0]);
        }
        XFree(prop);
    }
    c->bypass_compositor = val;
    if (c->frame != None) {
        if (val > 0) {
            unsigned long bc = (unsigned long)val;
            XChangeProperty(st->dpy, c->frame, st->atoms.net_wm_bypass_compositor, XA_CARDINAL, 32,
                            PropModeReplace, (unsigned char *)&bc, 1);
        } else {
            XDeleteProperty(st->dpy, c->frame, st->atoms.net_wm_bypass_compositor);
        }
    }
}

void wm_set_client_shaded(WmState *st, Client *c, int want) {
    if (!st || !st->dpy || !c) return;
    if (want) {
        if (!ewmh_client_can_shade(c) || c->is_shaded) return;
        c->is_shaded = 1;
        wm_client_sync_geometry(st, c);
        ewmh_sync_client_state_all(st->dpy, c);
    } else {
        if (!c->is_shaded) return;
        c->is_shaded = 0;
        wm_client_sync_geometry(st, c);
        ewmh_sync_client_state_all(st->dpy, c);
    }
}

void wm_apply_fullscreen_monitors(WmState *st, Client *c, const int indices[4]) {
    if (!st || !st->dpy || !c || !indices) return;
    int fx = 0, fy = 0, fw = 0, fh = 0;
    if (!ewmh_compute_fullscreen_monitors_rect(st->monitors, st->monitor_count, indices,
                                               &fx, &fy, &fw, &fh)) {
        return;
    }
    c->has_fullscreen_monitors = 1;
    for (int i = 0; i < 4; i++) c->fs_monitors[i] = indices[i];
    if (st->atoms.net_wm_fullscreen_monitors != None) {
        unsigned long vals[4] = {
            (unsigned long)indices[0], (unsigned long)indices[1],
            (unsigned long)indices[2], (unsigned long)indices[3]
        };
        XChangeProperty(st->dpy, c->win, st->atoms.net_wm_fullscreen_monitors, XA_CARDINAL, 32,
                        PropModeReplace, (unsigned char *)vals, 4);
    }
    if (c->is_fullscreen) {
        c->x = fx;
        c->y = fy;
        c->width = fw;
        c->height = fh;
        Window outer = client_outer_win(c);
        XMoveResizeWindow(st->dpy, outer, fx, fy, (unsigned int)fw, (unsigned int)fh);
        wm_send_synthetic_configure_notify(st, c);
    }
}

void wm_close_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    if (c->is_hung) {
        fprintf(stderr, "muzuwm: warning: window 0x%lx is unresponsive; killing client\n",
                (unsigned long)c->win);
        XKillClient(st->dpy, c->win);
        return;
    }
    client_close(st->dpy, c->win);
    if (c->supports_ping && c->ping_serial == 0UL) {
        struct timespec ts;
        unsigned long long now_ms = 0ULL;
        if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
            now_ms = (unsigned long long)ts.tv_sec * 1000ULL +
                     (unsigned long long)(ts.tv_nsec / 1000000L);
        }
        wm_ping_send(st, c, now_ms);
    }
}

void wm_minimize_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->is_minimized) return;
    if (!(c->mwm_funcs & MWM_ALLOW_MIN)) return;
    if (wm_drag_should_cancel(&st->drag, c)) {
        wm_cancel_active_drag(st);
    }
    if (c->is_shaded) {
        c->is_shaded = 0;
        wm_client_sync_geometry(st, c);
    }
    int was_focused = c->is_focused;
    c->is_minimized = 1;
    c->is_focused = 0;
    wm_bsp_remove_client(st, c);
    ewmh_set_wm_state(st->dpy, c->win, IconicState);
    ewmh_set_allowed_actions_mwm(st->dpy, c->win, (int)c->can_fullscreen, ewmh_client_can_shade(c), c->mwm_funcs);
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
        Client *next_focus = client_pick_mru_focus(st->clients, st->cfg.current_workspace, c);
        wm_set_focused_client(st, next_focus);
    }
    wm_reflow_all(st);
}

void wm_client_call_back_slot(WmState *st, int slot) {
    if (!st || !st->dpy || !st->clients || slot <= 0) return;
    Client *target_c = client_find_by_slot(st->clients, slot);
    wm_activate_client(st, target_c);
}

void wm_toggle_maximize_client(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || !c->can_fullscreen || c->is_fullscreen) return;
    if (!(c->mwm_funcs & MWM_ALLOW_MAX)) return;
    if (c->is_shaded) {
        c->is_shaded = 0;
        wm_client_sync_geometry(st, c);
    }
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    client_toggle_maximize(st->dpy, c, &mon_cfg, &st->beb4u);
    if (c->is_maximized) {
        wm_bsp_remove_client(st, c);
    } else {
        wm_bsp_insert_if_eligible(st, c);
    }
    wm_client_render_titlebar(st, c);
    ewmh_sync_client_state_all(st->dpy, c);
    wm_reflow_all(st);
}

void wm_apply_fullscreen_client(WmState *st, Client *c, int want) {
    if (!st || !st->dpy || !c || want == c->is_fullscreen) return;
    if (want && wm_drag_should_cancel(&st->drag, c)) {
        wm_cancel_active_drag(st);
    }
    if (want && c->is_shaded) {
        c->is_shaded = 0;
    }
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    if (want && c->has_fullscreen_monitors) {
        int fx = 0, fy = 0, fw = 0, fh = 0;
        if (ewmh_compute_fullscreen_monitors_rect(st->monitors, st->monitor_count,
                                                  c->fs_monitors, &fx, &fy, &fw, &fh)) {
            mon_cfg.mon_x = fx;
            mon_cfg.mon_y = fy;
            mon_cfg.screen_width = fw;
            mon_cfg.screen_height = fh;
        }
    }
    if (want) {
        if (c->frame != None) {
            wm_client_destroy_deco_frame(st, c, 1);
        }
        ewmh_apply_fullscreen(st->dpy, c, &mon_cfg, 1);
        wm_bsp_remove_client(st, c);
        wm_send_synthetic_configure_notify(st, c);
    } else {
        ewmh_apply_fullscreen(st->dpy, c, &mon_cfg, 0);
        wm_sync_client_deco_frame(st, c, 1);
        wm_bsp_insert_if_eligible(st, c);
        wm_apply_client_border(st, c, 0);
        wm_client_sync_geometry(st, c);
        wm_send_synthetic_configure_notify(st, c);
        wm_reflow_all(st);
    }
    ewmh_sync_client_state_all(st->dpy, c);
    ewmh_set_allowed_actions_mwm(st->dpy, c->win, (int)c->can_fullscreen, ewmh_client_can_shade(c), c->mwm_funcs);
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
    int can_rsz = client_supports_resize(d, w);
    if (wtype == WIN_TYPE_DIALOG || wtype == WIN_TYPE_UTILITY || wtype == WIN_TYPE_SPLASH) {
        can_fs = 0;
    }

    if (trans == w || trans == st->root) {
        trans = None;
    }
    Client *parent = (trans != None) ? client_find(st->clients, trans) : NULL;

    int has_explicit_pos = 0;
    {
        XSizeHints sh;
        long supplied = 0;
        memset(&sh, 0, sizeof(sh));
        if (XGetWMNormalHints(d, w, &sh, &supplied) &&
            (sh.flags & (USPosition | PPosition))) {
            has_explicit_pos = 1;
        }
    }

    int mon_idx = 0;
    if (parent && st->monitor_count > 0) {
        mon_idx = monitor_find_for_rect(st->monitors, st->monitor_count,
                                        parent->x, parent->y, parent->width, parent->height);
    } else if (has_explicit_pos && st->monitor_count > 0) {
        mon_idx = monitor_find_for_rect(st->monitors, st->monitor_count,
                                        wa.x, wa.y,
                                        wa.width > 0 ? wa.width : 1,
                                        wa.height > 0 ? wa.height : 1);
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

    if (parent && ((wa.x == 0 && wa.y == 0 && !has_explicit_pos) || wtype == WIN_TYPE_DIALOG)) {
        client_center_over_parent(parent->x, parent->y, parent->width, parent->height,
                                  mon_cfg.mon_x + mon_cfg.left_inset, mon_cfg.mon_y + mon_cfg.top_inset,
                                  avail_w, avail_h,
                                  wa.width, wa.height,
                                  &init_x, &init_y, &win_w, &win_h);
    } else if (has_explicit_pos) {
        int work_x = mon_cfg.mon_x + mon_cfg.left_inset;
        int work_y = mon_cfg.mon_y + mon_cfg.top_inset;
        win_w = (wa.width > 0) ? wa.width : 600;
        win_h = (wa.height > 0) ? wa.height : 400;
        if (win_w > avail_w) win_w = avail_w;
        if (win_h > avail_h) win_h = avail_h;
        if (win_w < 10) win_w = 10;
        if (win_h < 10) win_h = 10;
        init_x = wa.x;
        init_y = wa.y;
        if (init_x + win_w > work_x + avail_w) init_x = work_x + avail_w - win_w;
        if (init_y + win_h > work_y + avail_h) init_y = work_y + avail_h - win_h;
        if (init_x < work_x) init_x = work_x;
        if (init_y < work_y) init_y = work_y;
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
    c->can_resize = can_rsz;
    client_get_title(d, w, c->title, sizeof(c->title));
    c->icon_surface = alttab_load_icon(d, w, ALTTAB_ICON_SIZE);

    XAddToSaveSet(d, w);
    XSelectInput(d, w, CLIENT_EVENT_MASK);
    wm_shape_select_input(d, st->has_xshape, w);

    wm_grab_client_mod_buttons(st, w);
    wm_update_client_focus_button_grabs(d, c);

    ewmh_set_frame_extents(d, w, 0, 0, 0, 0);
    c->pid = client_get_pid(d, w, st->atoms.net_wm_pid);
    client_get_string_prop(d, w, st->atoms.wm_client_machine, c->machine, sizeof(c->machine));
    client_get_string_prop(d, w, st->atoms.wm_window_role, c->role, sizeof(c->role));
    c->mwm_funcs = client_get_motif_functions(d, w);
    ewmh_set_wm_state(d, w, NormalState);
    if (st->has_xsync) {
        wm_sync_client_attach(d, c, st->atoms.net_wm_sync_request_counter);
    }
    workspace_set_slide_hint(d, w, NULL);
    ewmh_read_initial_ext_states(d, c);
    {
        Window utw = ewmh_window_read_user_time_window(d, w);
        Time ut = CurrentTime;
        if (utw != None) {
            c->user_time_win = utw;
            XSelectInput(d, utw, PropertyChangeMask);
            if (ewmh_window_read_user_time(d, utw, &ut)) {
                c->has_user_time = 1;
                c->user_time = ut;
            }
        }
        if (!c->has_user_time && ewmh_window_read_user_time(d, w, &ut)) {
            c->has_user_time = 1;
            c->user_time = ut;
        }
    }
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
        rule_matched = config_rules_match_client_ex(&st->rules, res_class, res_name, c->title, c->role, &rule);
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
    int rule_wants_focus = (rule_matched && rule.has_focus)
        ? (rule.focus != 0)
        : 1;
    int has_focused_other = 0;
    for (Client *fc = st->clients; fc; fc = fc->next) {
        if (fc != c && fc->is_focused && !client_is_hidden(fc)) {
            has_focused_other = 1;
            break;
        }
    }
    int want_focus = ewmh_should_focus_on_map(rule_wants_focus,
                                              (int)c->has_user_time, c->user_time,
                                              st->last_user_time, has_focused_other);
    if (rule_wants_focus && !want_focus && !c->is_modal) {
        c->demands_attention = 1;
    }
    int is_normal_auto = (parent == NULL && wtype != WIN_TYPE_DIALOG &&
                          wtype != WIN_TYPE_UTILITY && wtype != WIN_TYPE_SPLASH);
    if (!want_fs && is_normal_auto && !(rule_matched && rule.has_mode)) {
        c->mode = (st->new_window_behavior == CLIENT_TILED)
            ? CLIENT_TILED
            : CLIENT_FLOATING;
    }

    c->ws_hidden = (!c->is_sticky && c->workspace != st->cfg.current_workspace) ? 1U : 0U;
    if (!want_fs) {
        wm_sync_client_deco_frame(st, c, 0);
    }
    wm_sync_bypass_compositor(st, c);
    if (st->atoms.net_wm_fullscreen_monitors != None) {
        Atom fm_type = None;
        int fm_fmt = 0;
        unsigned long fm_n = 0, fm_after = 0;
        unsigned char *fm_prop = NULL;
        if (XGetWindowProperty(d, w, st->atoms.net_wm_fullscreen_monitors, 0, 4L, False,
                               XA_CARDINAL, &fm_type, &fm_fmt, &fm_n, &fm_after, &fm_prop) == Success && fm_prop) {
            if (fm_type == XA_CARDINAL && fm_fmt == 32 && fm_n >= 4) {
                const long *vals = (const long *)fm_prop;
                int idxs[4] = { (int)vals[0], (int)vals[1], (int)vals[2], (int)vals[3] };
                int fx = 0, fy = 0, fw = 0, fh = 0;
                if (ewmh_compute_fullscreen_monitors_rect(st->monitors, st->monitor_count, idxs, &fx, &fy, &fw, &fh)) {
                    c->has_fullscreen_monitors = 1;
                    for (int i = 0; i < 4; i++) c->fs_monitors[i] = idxs[i];
                }
            }
            XFree(fm_prop);
        }
    }
    ewmh_set_allowed_actions_mwm(d, w, can_fs, ewmh_client_can_shade(c), c->mwm_funcs);
    c->supports_ping = wm_ping_client_supports(d, w, st->atoms.net_wm_ping) ? 1U : 0U;
    wm_colormap_read_client(st, c);
    wm_apply_client_border(st, c, 0);
    workspace_set_client_sticky(d, w, c->is_sticky, c->workspace);
    if (c->ws_hidden) {
        if (want_fs) {
            if (c->frame != None) {
                wm_client_destroy_deco_frame(st, c, 0);
            }
            ewmh_apply_fullscreen(d, c, &mon_cfg, 1);
        } else {
            wm_bsp_insert_if_eligible(st, c);
            wm_client_sync_geometry(st, c);
        }
        ewmh_sync_client_state_all(d, c);
    } else {
        if (st->showing_desktop) {
            wm_set_showing_desktop(st, 0);
        }
        int want_max = (!want_fs && can_fs && ewmh_window_has_maximized_state(d, w));
        if (want_fs) {
            wm_apply_fullscreen_client(st, c, 1);
        } else if (want_max) {
            client_toggle_maximize(d, c, &mon_cfg, &st->beb4u);
        } else if (c->mode == CLIENT_TILED) {
            wm_bsp_insert_if_eligible(st, c);
            wm_reflow_all(st);
        } else {
            wm_client_sync_geometry(st, c);
        }
        if (c->frame != None) {
            XMapWindow(d, c->win);
            XMapWindow(d, c->frame);
            wm_client_render_titlebar(st, c);
        } else {
            XMapWindow(d, w);
        }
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
    sn_complete_client_window(st, w);
    {
        char payload[96];
        snprintf(payload, sizeof(payload), "{\"action\":\"map\",\"window\":\"0x%lx\"}",
                 (unsigned long)w);
        ipc_broadcast_event(st, IPC_EV_WINDOW, "window", payload);
    }
}

void wm_client_teardown_ex(WmState *st, Window w, int remap_client) {
    if (!st || !st->dpy || w == None) return;
    Client *c = client_find_by_any(st->clients, w);
    if (!c) return;

    if (st->drag.client == c) {
        wm_cancel_active_drag(st);
    } else if (st->drag.drop_target_win == c->win) {
        st->drag.drop_target_win = None;
        st->drag.drop_presel = (int)BSP_PRESEL_NONE;
        snap_preview_hide(st->dpy, &st->snap_preview);
    }
    if (st->window_menu.is_visible && st->window_menu_target == c->win) {
        wm_dismiss_window_menu(st);
    }
    if (st->last_tb_click_win == c->win) {
        st->last_tb_click_win = None;
    }

    Window win = c->win;
    Window parent_win = c->transient_for;
    int was_focused = c->is_focused;
    wm_bsp_remove_client(st, c);
    wm_sync_client_detach(st->dpy, c);
    wm_colormap_free_client(c);
    if (c->frame != None) {
        wm_client_destroy_deco_frame(st, c, remap_client);
    }
    client_remove(&st->clients, win);
    wm_update_ewmh_client_list(st);
    {
        char payload[96];
        snprintf(payload, sizeof(payload), "{\"action\":\"close\",\"window\":\"0x%lx\"}",
                 (unsigned long)win);
        ipc_broadcast_event(st, IPC_EV_WINDOW, "window", payload);
    }

    if (was_focused && remap_client <= 0) {
        Client *next_focus = NULL;
        if (parent_win != None) {
            Client *p = client_find(st->clients, parent_win);
            if (p && !client_is_hidden(p) &&
                (p->workspace == st->cfg.current_workspace || p->is_sticky)) {
                next_focus = p;
            }
        }
        if (!next_focus) {
            next_focus = client_pick_mru_focus(st->clients, st->cfg.current_workspace, NULL);
        }
        wm_set_focused_client(st, next_focus);
    }
    if (remap_client <= 0) {
        wm_reflow_all(st);
    }
}

void wm_client_teardown(WmState *st, Window w) {
    wm_client_teardown_ex(st, w, 0);
}

void wm_client_teardown_foreign(WmState *st, Window w) {
    wm_client_teardown_ex(st, w, -1);
}
