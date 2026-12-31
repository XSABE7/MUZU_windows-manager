// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY


#include <stdlib.h>
#include <X11/Xlib.h>
#include "actions_internal.h"
#include "frame.h"
#include "ewmh.h"
#include "wm_sync.h"

int wm_client_monitor_idx(const WmState *st, const Client *c) {
    if (!st || st->monitor_count <= 0 || !c) return 0;
    int m = monitor_find_for_rect(st->monitors, st->monitor_count,
                                  c->x, c->y, c->width, c->height);
    return wm_clamp_monitor_index(m, MAX_MONITORS);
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

void wm_apply_bsp_rect_to_client(const WmState *st, Client *c, BspRect r) {
    if (!c) return;
    int cbw = st ? beb4u_effective_border_width(&st->beb4u, c) : 0;
    c->x = r.x;
    c->y = r.y;
    c->width = r.width - 2 * cbw;
    c->height = r.height - 2 * cbw;
    if (c->width < 10) c->width = 10;
    if (c->height < 10) c->height = 10;
}

static BspRect mon_cfg_bsp_bounds(const LayoutConfig *mon_cfg) {
    BspRect b = { 0, 0, 34, 34 };
    wm_layout_workarea_bounds(mon_cfg, &b.x, &b.y, &b.width, &b.height);
    return b;
}

static void wm_apply_single_bsp_snap(const WmState *st, Client *c, BspRect bounds) {
    BspRect r = bounds;
    if (c->snap_state == SNAP_LEFT) {
        r.width = bounds.width / 2;
    } else if (c->snap_state == SNAP_RIGHT) {
        int half = bounds.width / 2;
        r.x = bounds.x + half;
        r.width = bounds.width - half;
    }
    wm_apply_bsp_rect_to_client(st, c, r);
}

void wm_bsp_remove_client(WmState *st, Client *c) {
    if (!st || !c) return;
    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            if (st->bsp_trees[m][ws].root != NULL) {
                bsp_tree_remove(&st->bsp_trees[m][ws], c->win);
            }
        }
    }
}

static int wm_ws_limit(const WmState *st) {
    int limit = (st && st->num_workspaces > 0) ? st->num_workspaces : DEFAULT_WORKSPACE_COUNT;
    if (limit > MAX_WORKSPACE_COUNT) limit = MAX_WORKSPACE_COUNT;
    return limit;
}

void wm_bsp_insert_on_monitor(WmState *st, Client *c, int mon_idx) {
    if (!st || !c || !bsp_ws_valid(c->workspace)) return;
    if (c->mode != CLIENT_TILED || c->is_minimized || c->is_fullscreen || c->is_maximized) return;
    int m = wm_clamp_monitor_index(mon_idx, MAX_MONITORS);
    wm_bsp_remove_client(st, c);
    if (c->is_sticky) {
        int ws_limit = wm_ws_limit(st);
        for (int ws = 0; ws < ws_limit; ws++) {
            bsp_tree_insert(&st->bsp_trees[m][ws], c->win, None, BSP_PRESEL_NONE, 0.5);
        }
    } else {
        bsp_tree_insert(&st->bsp_trees[m][c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
    }
}

void wm_bsp_insert_if_eligible(WmState *st, Client *c) {
    if (!st || !c) return;
    wm_bsp_insert_on_monitor(st, c, wm_client_monitor_idx(st, c));
}

void wm_bsp_place_client_snap(WmState *st, Client *c, SnapState snap) {
    if (!st || !c || !bsp_ws_valid(c->workspace)) return;
    if (c->is_minimized || c->is_fullscreen || c->is_maximized) return;
    c->mode = CLIENT_TILED;
    c->snap_state = snap;
    if (c->is_shaded) {
        c->is_shaded = 0;
        ewmh_sync_client_state_all(st->dpy, c);
    }
    ewmh_set_allowed_actions_ex(st->dpy, c->win, (int)c->can_fullscreen, ewmh_client_can_shade(c));
    if (st->new_window_behavior != CLIENT_TILED) return;

    int mon_idx = wm_client_monitor_idx(st, c);
    wm_bsp_remove_client(st, c);

    BspPreselDir presel = BSP_PRESEL_NONE;
    if (snap == SNAP_LEFT) presel = BSP_PRESEL_WEST;
    else if (snap == SNAP_RIGHT) presel = BSP_PRESEL_EAST;

    int ws_start = c->is_sticky ? 0 : c->workspace;
    int ws_end = c->is_sticky ? wm_ws_limit(st) : (c->workspace + 1);
    for (int ws = ws_start; ws < ws_end; ws++) {
        BspTree *tree = &st->bsp_trees[mon_idx][ws];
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
}

void wm_place_client_half_snap(WmState *st, Client *c, SnapState snap) {
    if (!st || !st->dpy || !c || !c->can_fullscreen || c->is_fullscreen) return;
    if (snap != SNAP_LEFT && snap != SNAP_RIGHT) return;
    if (st->new_window_behavior == CLIENT_TILED) {
        wm_bsp_place_client_snap(st, c, snap);
        wm_reflow_all(st);
        return;
    }

    int m = wm_client_monitor_idx(st, c);
    Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
        : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                     st->cfg.left_inset, st->cfg.right_inset,
                     st->cfg.top_inset, st->cfg.bottom_inset, 1, 0 };
    int sx = 0, sy = 0, sw = 0, sh = 0;
    snap_preview_calculate_rect_in_monitor(
        snap, mon.x, mon.y, mon.width, mon.height,
        mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset,
        &sx, &sy, &sw, &sh);
    if (ewmh_begin_move_clears_maximized(c)) {
        ewmh_sync_client_state_all(st->dpy, c);
    }
    wm_bsp_remove_client(st, c);
    int cbw = beb4u_effective_border_width(&st->beb4u, c);
    c->mode = CLIENT_FLOATING;
    c->snap_state = snap;
    c->x = sx;
    c->y = sy;
    c->width = sw - 2 * cbw;
    c->height = sh - 2 * cbw;
    if (c->width < 10) c->width = 10;
    if (c->height < 10) c->height = 10;
    wm_client_sync_geometry(st, c);
    if (c->frame != None) {
        wm_send_synthetic_configure_notify(st, c);
    }
    XFlush(st->dpy);
}

int wm_bsp_preview_float_slot(WmState *st, int ws, const LayoutConfig *mon_cfg,
                                  int mon_idx, const Client *exclude, BspRect *out_rect) {
    if (!st || !bsp_ws_valid(ws) || !mon_cfg || !out_rect) return 0;
    int m = wm_clamp_monitor_index(mon_idx, MAX_MONITORS);
    BspRect bounds = mon_cfg_bsp_bounds(mon_cfg);
    if (st->bsp_trees[m][ws].root != NULL) {
        return bsp_tree_preview_next_rect(&st->bsp_trees[m][ws], bounds, None,
                                          BSP_PRESEL_NONE, 0.5, out_rect);
    }

    int cap = 0;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr == exclude || curr->is_minimized || curr->is_fullscreen ||
            curr->is_splash || curr->transient_for != None) continue;
        if (!curr->is_sticky && curr->workspace != ws) continue;
        if (st->monitor_count > 0 && wm_client_monitor_idx(st, curr) != m) continue;
        cap++;
    }

    BspTree tmp;
    bsp_tree_init(&tmp, st->bsp_trees[m][ws].scheme);
    if (cap > 0) {
        Client *stack_arr[64];
        Client **arr = (cap <= 64) ? stack_arr : malloc((size_t)cap * sizeof(*arr));
        if (arr) {
            int n = 0;
            for (Client *curr = st->clients; curr && n < cap; curr = curr->next) {
                if (curr == exclude || curr->is_minimized || curr->is_fullscreen ||
                    curr->is_splash || curr->transient_for != None) continue;
                if (!curr->is_sticky && curr->workspace != ws) continue;
                if (st->monitor_count > 0 && wm_client_monitor_idx(st, curr) != m) continue;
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

static int rect_intersects_any_monitor(const WmState *st, int active_count,
                                       int x, int y, int w, int h) {
    if (!st || st->monitor_count <= 0) {
        int sw = (st && st->total_screen_w > 0) ? st->total_screen_w : 1;
        int sh = (st && st->total_screen_h > 0) ? st->total_screen_h : 1;
        return (x < sw && x + w > 0 && y < sh && y + h > 0);
    }
    for (int m = 0; m < active_count; m++) {
        const Monitor *mon = &st->monitors[m];
        if (x < mon->x + mon->width && x + w > mon->x &&
            y < mon->y + mon->height && y + h > mon->y) {
            return 1;
        }
    }
    return 0;
}

static void clamp_rect_to_workarea(int *x, int *y, int *w, int *h,
                                   int wx, int wy, int max_w, int max_h) {
    if (*w > max_w) *w = max_w;
    if (*h > max_h) *h = max_h;
    if (*w < 10) *w = 10;
    if (*h < 10) *h = 10;
    if (*x < wx) *x = wx;
    if (*y < wy) *y = wy;
    if (*x + *w > wx + max_w) *x = wx + max_w - *w;
    if (*y + *h > wy + max_h) *y = wy + max_h - *h;
    if (*x < wx) *x = wx;
    if (*y < wy) *y = wy;
}

static int point_in_any_monitor(const WmState *st, int active_count, int px, int py) {
    if (!st || st->monitor_count <= 0) {
        int sw = (st && st->total_screen_w > 0) ? st->total_screen_w : 1;
        int sh = (st && st->total_screen_h > 0) ? st->total_screen_h : 1;
        return (px >= 0 && px < sw && py >= 0 && py < sh);
    }
    for (int m = 0; m < active_count; m++) {
        const Monitor *mon = &st->monitors[m];
        if (px >= mon->x && px < mon->x + mon->width &&
            py >= mon->y && py < mon->y + mon->height) {
            return 1;
        }
    }
    return 0;
}

void wm_set_showing_desktop(WmState *st, int want) {
    if (!st || !st->dpy || st->root == None) return;
    int eff = want ? 1 : 0;
    unsigned long val = (unsigned long)eff;
    if (st->atoms.net_showing_desktop != None) {
        XChangeProperty(st->dpy, st->root, st->atoms.net_showing_desktop, XA_CARDINAL, 32,
                        PropModeReplace, (unsigned char *)&val, 1);
    }
    if (eff == (int)st->showing_desktop) return;
    st->showing_desktop = (unsigned int)eff;

    if (eff) {
        for (Client *c = st->clients; c; c = c->next) {
            if (!ewmh_should_show_desktop_hide(c, st->cfg.current_workspace)) continue;
            c->hidden_by_show_desktop = 1;
            Window outer = client_outer_win(c);
            if (outer != None) {
                workspace_set_slide_hint(st->dpy, outer, NULL);
                if (c->frame == None) c->ignore_unmap++;
                XUnmapWindow(st->dpy, outer);
            }
            ewmh_sync_client_state_all(st->dpy, c);
        }
        wm_set_focused_client(st, NULL);
        wm_restack_layers(st);
    } else {
        Client *restore_focus = NULL;
        for (Client *c = st->clients; c; c = c->next) {
            if (!c->hidden_by_show_desktop) continue;
            c->hidden_by_show_desktop = 0;
            if (!c->is_minimized && !c->ws_hidden &&
                (c->is_sticky || c->workspace == st->cfg.current_workspace)) {
                if (c->frame != None && c->win != None) {
                    XMapWindow(st->dpy, c->win);
                }
                Window outer = client_outer_win(c);
                if (outer != None) XMapWindow(st->dpy, outer);
                if (!restore_focus) restore_focus = c;
            }
            ewmh_sync_client_state_all(st->dpy, c);
        }
        wm_restack_layers(st);
        if (restore_focus) {
            wm_set_focused_client(st, restore_focus);
        }
    }
}

void wm_migrate_disconnected_monitors(WmState *st) {
    if (!st) return;
    int active_count = (st->monitor_count > 0) ? st->monitor_count : 1;
    if (active_count > MAX_MONITORS) active_count = MAX_MONITORS;

    int primary_idx = 0;
    for (int m = 0; m < active_count; m++) {
        if (st->monitors[m].primary) {
            primary_idx = m;
            break;
        }
    }

    LayoutConfig prim_cfg = st->cfg;
    if (st->monitor_count > 0) {
        monitor_to_layout_config(&st->monitors[primary_idx], st->cfg.master_count,
                                 st->cfg.current_workspace, &prim_cfg);
        prim_cfg.border_width = st->cfg.border_width;
    }
    int wx = 0, wy = 0, ww = 34, wh = 34;
    wm_layout_workarea_bounds(&prim_cfg, &wx, &wy, &ww, &wh);

    for (int m = active_count; m < MAX_MONITORS; m++) {
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            BspTree *src = &st->bsp_trees[m][ws];
            while (src->root != NULL) {
                Window w = None;
                if (bsp_tree_compute_rects(src, (BspRect){0, 0, 100, 100}, &w, NULL, 1) != 1 || w == None) {
                    break;
                }
                bsp_tree_remove(src, w);
                Client *c = client_find(st->clients, w);
                if (c && c->mode == CLIENT_TILED && !c->is_minimized &&
                    !c->is_fullscreen && !c->is_maximized) {
                    c->x = wx;
                    c->y = wy;
                    bsp_tree_remove(&st->bsp_trees[primary_idx][ws], w);
                    bsp_tree_insert(&st->bsp_trees[primary_idx][ws], w, None, BSP_PRESEL_NONE, 0.5);
                }
            }
            bsp_tree_free(src);
            bsp_tree_init(src, BSP_SCHEME_LONGEST_SIDE);
        }
    }

    for (Client *c = st->clients; c; c = c->next) {
        int cbw = beb4u_effective_border_width(&st->beb4u, c);
        int max_w = (ww > 2 * cbw + 10) ? (ww - 2 * cbw) : 10;
        int max_h = (wh > 2 * cbw + 10) ? (wh - 2 * cbw) : 10;

        if (c->is_fullscreen) {
            if (c->has_fullscreen_monitors) {
                int fx = 0, fy = 0, fw = 0, fh = 0;
                if (!ewmh_compute_fullscreen_monitors_rect(st->monitors, active_count,
                                                           c->fs_monitors, &fx, &fy, &fw, &fh)) {
                    c->has_fullscreen_monitors = 0;
                    if (st->atoms.net_wm_fullscreen_monitors != None) {
                        XDeleteProperty(st->dpy, c->win, st->atoms.net_wm_fullscreen_monitors);
                    }
                    c->x = prim_cfg.mon_x;
                    c->y = prim_cfg.mon_y;
                    c->width = prim_cfg.screen_width > 0 ? prim_cfg.screen_width : max_w;
                    c->height = prim_cfg.screen_height > 0 ? prim_cfg.screen_height : max_h;
                } else {
                    c->x = fx;
                    c->y = fy;
                    c->width = fw;
                    c->height = fh;
                }
                wm_client_sync_geometry(st, c);
                wm_send_synthetic_configure_notify(st, c);
            } else if (!rect_intersects_any_monitor(st, active_count, c->x, c->y, c->width, c->height)) {
                c->x = prim_cfg.mon_x;
                c->y = prim_cfg.mon_y;
                c->width = prim_cfg.screen_width > 0 ? prim_cfg.screen_width : max_w;
                c->height = prim_cfg.screen_height > 0 ? prim_cfg.screen_height : max_h;
                wm_client_sync_geometry(st, c);
                wm_send_synthetic_configure_notify(st, c);
            }
            if (!rect_intersects_any_monitor(st, active_count, c->saved_fs_x, c->saved_fs_y,
                                             c->saved_fs_w, c->saved_fs_h)) {
                clamp_rect_to_workarea(&c->saved_fs_x, &c->saved_fs_y,
                                       &c->saved_fs_w, &c->saved_fs_h, wx, wy, max_w, max_h);
            }
            continue;
        }

        if (c->is_maximized) {
            if (!rect_intersects_any_monitor(st, active_count, c->x, c->y, c->width, c->height)) {
                c->x = wx;
                c->y = wy;
                c->width = max_w;
                c->height = max_h;
                wm_client_sync_geometry(st, c);
                wm_send_synthetic_configure_notify(st, c);
            }
            if (!rect_intersects_any_monitor(st, active_count, c->saved_x, c->saved_y,
                                             c->saved_width, c->saved_height)) {
                clamp_rect_to_workarea(&c->saved_x, &c->saved_y,
                                       &c->saved_width, &c->saved_height, wx, wy, max_w, max_h);
            }
            continue;
        }

        if (c->mode != CLIENT_FLOATING) continue;

        int offscreen = !rect_intersects_any_monitor(st, active_count, c->x, c->y, c->width, c->height);
        int top_unreachable = !point_in_any_monitor(st, active_count,
                                                    c->x + c->width / 2,
                                                    c->y + (c->frame_th > 0 ? c->frame_th / 2 : 0));
        if (offscreen || top_unreachable) {
            clamp_rect_to_workarea(&c->x, &c->y, &c->width, &c->height, wx, wy, max_w, max_h);
            wm_client_sync_geometry(st, c);
            wm_send_synthetic_configure_notify(st, c);
        }
    }
}

static void wm_reflow_bsp_monitor(WmState *st, int mon_idx, const LayoutConfig *mon_cfg, int ws) {
    if (!bsp_ws_valid(ws)) return;
    int m = wm_clamp_monitor_index(mon_idx, MAX_MONITORS);
    BspTree *tree = &st->bsp_trees[m][ws];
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

    int min_w = (st->min_window_w > 0) ? st->min_window_w : 34;
    int min_h = (st->min_window_h > 0) ? st->min_window_h : 34;
    BspRect bounds = mon_cfg_bsp_bounds(mon_cfg);
    int n = bsp_tree_compute_rects_min(tree, bounds, min_w, min_h, wins, rects, total);

    int g = (st->window_gap > 0) ? st->window_gap : 0;
    if (g > 0 && bounds.width > 2 * g + 10 && bounds.height > 2 * g + 10) {
        if (n == 1) {
            bounds.x += g;
            bounds.y += g;
            bounds.width -= 2 * g;
            bounds.height -= 2 * g;
        } else {
            int g_lo = g / 2;
            int g_hi = g - g_lo;
            for (int i = 0; i < n; i++) {
                int left_pad = (rects[i].x <= bounds.x) ? g : g_lo;
                int top_pad = (rects[i].y <= bounds.y) ? g : g_lo;
                int right_pad = (rects[i].x + rects[i].width >= bounds.x + bounds.width) ? g : g_hi;
                int bottom_pad = (rects[i].y + rects[i].height >= bounds.y + bounds.height) ? g : g_hi;
                int max_hx = (rects[i].width > 10) ? (rects[i].width - 10) : 0;
                int max_hy = (rects[i].height > 10) ? (rects[i].height - 10) : 0;
                if (left_pad + right_pad > max_hx) {
                    left_pad = max_hx / 2;
                    right_pad = max_hx - left_pad;
                }
                if (top_pad + bottom_pad > max_hy) {
                    top_pad = max_hy / 2;
                    bottom_pad = max_hy - top_pad;
                }
                rects[i].x += left_pad;
                rects[i].y += top_pad;
                rects[i].width -= (left_pad + right_pad);
                rects[i].height -= (top_pad + bottom_pad);
            }
        }
    }

    if (n == 1) {
        Client *c = client_find(st->clients, wins[0]);
        if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen &&
            !c->is_maximized && (c->workspace == ws || c->is_sticky)) {
            wm_apply_single_bsp_snap(st, c, bounds);
        }
    } else {
        for (int i = 0; i < n; i++) {
            Client *c = client_find(st->clients, wins[i]);
            if (c && c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen &&
                !c->is_maximized && (c->workspace == ws || c->is_sticky)) {
                wm_apply_bsp_rect_to_client(st, c, rects[i]);
            }
        }
    }

    if (wins != stack_wins) free(wins);
    if (rects != stack_rects) free(rects);
}

void wm_reflow_all(WmState *st) {
    if (!st || !st->dpy) return;
    if (st->monitor_count <= 0) {
        wm_reflow_bsp_monitor(st, 0, &st->cfg, st->cfg.current_workspace);
    } else {
        int mcount = (st->monitor_count < MAX_MONITORS) ? st->monitor_count : MAX_MONITORS;
        for (int m = 0; m < mcount; m++) {
            LayoutConfig mon_cfg;
            monitor_to_layout_config(&st->monitors[m], st->cfg.master_count,
                                     st->cfg.current_workspace, &mon_cfg);
            mon_cfg.border_width = st->cfg.border_width;
            wm_reflow_bsp_monitor(st, m, &mon_cfg, st->cfg.current_workspace);
        }
    }

    for (Client *c = st->clients; c; c = c->next) {
        if (c->is_minimized || c->is_fullscreen ||
            (!c->is_sticky && c->workspace != st->cfg.current_workspace)) continue;
        if (c->mode == CLIENT_TILED || c->is_maximized) {
            if (c->is_maximized) {
                LayoutConfig mon_cfg;
                wm_monitor_layout_for_client(st, c, &mon_cfg);
                int bw = beb4u_effective_border_width(&st->beb4u, c);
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

static BspTree *wm_target_bsp_tree(WmState *st, const Client *focused, BspRect *out_bounds) {
    if (!st) return NULL;
    int ws = st->cfg.current_workspace;
    int mon_idx = 0;
    LayoutConfig mon_cfg = st->cfg;
    if (focused) {
        ws = focused->is_sticky ? st->cfg.current_workspace : focused->workspace;
        mon_idx = wm_client_monitor_idx(st, focused);
        wm_monitor_layout_for_client(st, focused, &mon_cfg);
    } else if (st->monitor_count > 0) {
        mon_idx = wm_clamp_monitor_index(wm_get_pointer_monitor(st, NULL, NULL), MAX_MONITORS);
        monitor_to_layout_config(&st->monitors[mon_idx], st->cfg.master_count, ws, &mon_cfg);
        mon_cfg.border_width = st->cfg.border_width;
    }
    if (!bsp_ws_valid(ws)) return NULL;
    if (out_bounds) {
        *out_bounds = mon_cfg_bsp_bounds(&mon_cfg);
    }
    return &st->bsp_trees[mon_idx][ws];
}

void wm_bsp_focus_dir(WmState *st, Client *focused, BspDir dir) {
    if (!st || !focused) return;
    BspRect bounds;
    BspTree *tree = wm_target_bsp_tree(st, focused, &bounds);
    if (!tree || !tree->root) return;
    Window target_win = bsp_tree_find_neighbor(tree, bounds, focused->win, dir);
    if (target_win == None) return;
    Client *target = client_find(st->clients, target_win);
    if (target && !target->is_minimized && !target->ws_hidden) {
        wm_raise_client_with_transients(st, target);
        wm_set_focused_client(st, target);
    }
}

void wm_bsp_swap_dir(WmState *st, Client *focused, BspDir dir) {
    if (!st || !focused) return;
    BspRect bounds;
    BspTree *tree = wm_target_bsp_tree(st, focused, &bounds);
    if (!tree || !tree->root) return;
    Window target_win = bsp_tree_find_neighbor(tree, bounds, focused->win, dir);
    if (target_win == None) return;
    if (bsp_tree_swap_nodes(tree, focused->win, target_win)) {
        wm_reflow_all(st);
    }
}

void wm_bsp_rotate(WmState *st, Client *focused, int degrees) {
    if (!st) return;
    BspTree *tree = wm_target_bsp_tree(st, focused, NULL);
    if (!tree || !tree->root) return;
    Window target = (focused && focused->mode == CLIENT_TILED) ? focused->win : None;
    if (bsp_tree_rotate(tree, target, degrees)) {
        wm_reflow_all(st);
    }
}

void wm_bsp_flip(WmState *st, Client *focused, BspFlipAxis axis) {
    if (!st) return;
    BspTree *tree = wm_target_bsp_tree(st, focused, NULL);
    if (!tree || !tree->root) return;
    Window target = (focused && focused->mode == CLIENT_TILED) ? focused->win : None;
    if (bsp_tree_flip(tree, target, axis)) {
        wm_reflow_all(st);
    }
}

void wm_bsp_balance(WmState *st, Client *focused) {
    if (!st) return;
    BspTree *tree = wm_target_bsp_tree(st, focused, NULL);
    if (!tree || !tree->root) return;
    if (bsp_tree_balance(tree)) {
        wm_reflow_all(st);
    }
}

void wm_bsp_equalize(WmState *st, Client *focused) {
    if (!st) return;
    BspTree *tree = wm_target_bsp_tree(st, focused, NULL);
    if (!tree || !tree->root) return;
    if (bsp_tree_equalize(tree)) {
        wm_reflow_all(st);
    }
}

void wm_apply_new_window_behavior_change(WmState *st, ClientMode next_mode) {
    if (!st) return;
    if (next_mode == CLIENT_FLOATING) {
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
        for (int m = 0; m < MAX_MONITORS; m++) {
            for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
                bsp_tree_free(&st->bsp_trees[m][ws]);
                bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
            }
        }
        return;
    }

    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            bsp_tree_free(&st->bsp_trees[m][ws]);
            bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
        }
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
                    c->is_splash || !c->can_fullscreen || c->transient_for != None) continue;
                c->mode = CLIENT_TILED;
                c->snap_state = SNAP_NONE;
                if (c->is_shaded) {
                    c->is_shaded = 0;
                    ewmh_sync_client_state_all(st->dpy, c);
                }
                ewmh_set_allowed_actions_ex(st->dpy, c->win, (int)c->can_fullscreen, ewmh_client_can_shade(c));
                wm_bsp_insert_if_eligible(st, c);
            }
            if (arr != stack_arr) free(arr);
        }
    }
    wm_reflow_all(st);
}
