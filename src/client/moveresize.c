// this for MUZU made in 2026-12-22 by peachyx86SABE7
// Direct Xlib port of clientMove / clientMoveEventFilter / clientButtonReleaseFilter
// from /home/peach/git/xfwm4/src/moveresize.c (GPL-2.0-or-later, Olivier Fourdan).

#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/sync.h>

#include "moveresize.h"
#include "actions.h"
#include "client_props.h"
#include "events.h"
#include "frame.h"
#include "ewmh.h"
#include "theme.h"
#include "snap_preview.h"
#include "bsp.h"
#include "monitors.h"
#include "workspace.h"

/* Exact masks from xfwm4/src/moveresize.c */
#define MOVERESIZE_POINTER_EVENT_MASK \
    (PointerMotionMask | ButtonMotionMask | ButtonReleaseMask | LeaveWindowMask)

#define MOVERESIZE_KEYBOARD_EVENT_MASK \
    (KeyPressMask)

#define MOVERESIZE_KEY_STEP 16
#define MOVERESIZE_DETACH_THRESHOLD 4

typedef struct {
    WmState *st;
    Client *c;
    Window moved_win;
    int use_keys;
    int cancelled;
    int released;
    int client_gone;
    int can_snap;
    int detached_tile;
    unsigned int button;
    int cancel_x, cancel_y;
    int cancel_w, cancel_h;
    int cancel_maximized;
    int mx, my;
    int ox, oy;
    Window drop_target_win;
    int drop_presel;
    KeyCode key_left;
    KeyCode key_right;
    KeyCode key_up;
    KeyCode key_down;
    KeyCode key_cancel;
} MoveResizeData;

/* Adapted from xfwm4 clientMovePointer */
static void client_move_pointer(Display *dpy, int dx, int dy, int repeat) {
    int i;
    for (i = 0; i < repeat; i++) {
        XWarpPointer(dpy, None, None, 0, 0, 0, 0, dx, dy);
    }
    XFlush(dpy);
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

static int clamp_coord(long v) {
    return muzu_mr_clamp_coord(v);
}

static int effective_client_height(const WmState *st, const Client *c) {
    if (c && c->frame != None && c->is_shaded && !c->is_fullscreen && st && st->ob_theme) {
        int sh = frame_shaded_height(st->ob_theme);
        if (sh > 0) return sh;
    }
    return c ? c->height : 0;
}

static ResistRect get_rect_workarea(const WmState *st, int x, int y, int w, int h) {
    LayoutConfig mon_cfg;
    if (st->monitor_count > 0) {
        int m = monitor_find_for_rect(st->monitors, st->monitor_count, x, y, w, h);
        monitor_to_layout_config(&st->monitors[m], st->cfg.current_workspace, &mon_cfg);
    } else {
        mon_cfg = st->cfg;
    }
    int wx = 0, wy = 0, ww = 0, wh = 0;
    wm_layout_workarea_bounds(&mon_cfg, &wx, &wy, &ww, &wh);
    ResistRect r = { wx, wy, ww, wh };
    return r;
}

static int gather_floating_siblings(const WmState *st, const Client *c,
                                    ResistRect *out_rects, int max_rects) {
    if (!st || !c || !out_rects || max_rects <= 0) return 0;
    int ws = c->is_sticky ? st->cfg.current_workspace : c->workspace;
    int count = 0;
    for (const Client *cur = st->clients; cur && count < max_rects; cur = cur->next) {
        if (cur == c) continue;
        if (cur->mode != CLIENT_FLOATING) continue;
        if (client_is_hidden(cur)) continue;
        if (!cur->is_sticky && cur->workspace != ws) continue;
        out_rects[count].x = cur->x;
        out_rects[count].y = cur->y;
        out_rects[count].w = cur->width;
        out_rects[count].h = effective_client_height(st, cur);
        count++;
    }
    return count;
}

static void apply_move_edge_resistance(const WmState *st, const Client *c,
                                       int *nx, int *ny) {
    if (!st || !c || !nx || !ny) return;
    int nh = effective_client_height(st, c);
    ResistRect siblings[128];
    int n_sib = gather_floating_siblings(st, c, siblings, 128);
    ResistRect wa = get_rect_workarea(st, *nx, *ny, c->width, nh);
    muzu_apply_edge_resistance(*nx, *ny, c->width, nh,
                               wa, siblings, n_sib, EDGE_RESISTANCE_PX,
                               nx, ny);
}

static void get_client_size_limits(WmState *st, const Client *c, SizeLimits *out) {
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    int wx = 0, wy = 0, ww = 0, wh = 0;
    wm_layout_workarea_bounds(&mon_cfg, &wx, &wy, &ww, &wh);
    if (ww < 100) ww = 100;
    if (wh < 100) wh = 100;
    int def_min_w = (st->min_window_w > 0) ? st->min_window_w : 100;
    int def_min_h = (st->min_window_h > 0) ? st->min_window_h : 100;
    int fl = 0, fr = 0, ft = 0, fb = 0;
    if (c->frame != None) {
        fl = c->frame_l;
        fr = c->frame_r;
        ft = c->frame_t;
        fb = c->frame_b;
    }
    int inner_w = (ww > fl + fr) ? (ww - fl - fr) : 1;
    int inner_h = (wh > ft + fb) ? (wh - ft - fb) : 1;
    client_get_size_limits_ex(st->dpy, c->win, inner_w, inner_h, 0,
                              def_min_w, def_min_h, out);
    muzu_size_limits_add_frame(out, fl, fr, ft, fb);
}

static void show_bsp_drop_preview(WmState *st, BspRect r) {
    if (!st) return;
    st->snap_preview.current_snap = SNAP_NONE;
    snap_preview_show_rect(st->dpy, &st->snap_preview, r.x, r.y, r.width, r.height);
}

static void update_move_snap_preview(MoveResizeData *passdata, int x_root, int y_root) {
    WmState *st = passdata->st;
    Client *dc = passdata->c;
    passdata->drop_target_win = None;
    passdata->drop_presel = (int)BSP_PRESEL_NONE;

    if (!passdata->can_snap) {
        snap_preview_hide(st->dpy, &st->snap_preview);
        return;
    }

    int m = monitor_find_for_point(st->monitors, st->monitor_count, x_root, y_root);
    int clamped_m = wm_clamp_monitor_index(m, MAX_MONITORS);
    Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
        : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                     st->cfg.left_inset, st->cfg.right_inset,
                     st->cfg.top_inset, st->cfg.bottom_inset, 1, 0 };
    SnapState snap = snap_preview_detect_zone_fine_in_monitor(
        x_root, y_root,
        mon.x, mon.y, mon.width, mon.height,
        mon.top_inset, mon.bottom_inset, SNAP_THRESHOLD);
    if (snap != SNAP_NONE) {
        snap_preview_update_in_monitor(
            st->dpy, &st->snap_preview, snap,
            mon.x, mon.y, mon.width, mon.height,
            mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset);
        return;
    }

    int dws = dc->is_sticky ? st->cfg.current_workspace : dc->workspace;
    if (st->new_window_behavior == CLIENT_TILED && dws >= 0 && dws < MAX_WORKSPACE_COUNT) {
        BspTree *tree = &st->bsp_trees[clamped_m][dws];
        BspRect bounds = {
            mon.x + mon.left_inset,
            mon.y + mon.top_inset,
            mon.width - mon.left_inset - mon.right_inset,
            mon.height - mon.top_inset - mon.bottom_inset
        };
        if (bounds.width < 34) bounds.width = 34;
        if (bounds.height < 34) bounds.height = 34;
        Window target_win = bsp_tree_leaf_at_point(tree, bounds, x_root, y_root);
        if (target_win != None && target_win != dc->win) {
            Client *tc = client_find(st->clients, target_win);
            BspRect leaf_r = tc ? (BspRect){ tc->x, tc->y, tc->width, tc->height } : bounds;
            BspPreselDir presel = compute_drop_presel(leaf_r, x_root, y_root);
            BspRect prev_r;
            if (bsp_tree_preview_next_rect(tree, bounds, target_win, presel, 0.5, &prev_r)) {
                passdata->drop_target_win = target_win;
                passdata->drop_presel = (int)presel;
                show_bsp_drop_preview(st, prev_r);
                return;
            }
        }
    }

    snap_preview_hide(st->dpy, &st->snap_preview);
}

static void apply_move_snap_on_release(MoveResizeData *passdata, int x_root, int y_root) {
    WmState *st = passdata->st;
    Client *dc = passdata->c;
    SnapState snap = st->snap_preview.current_snap;
    Window drop_target = passdata->drop_target_win;
    BspPreselDir drop_presel = (BspPreselDir)passdata->drop_presel;
    snap_preview_hide(st->dpy, &st->snap_preview);

    if (!passdata->can_snap) return;

    int m = monitor_find_for_point(st->monitors, st->monitor_count, x_root, y_root);
    Monitor mon = (st->monitor_count > 0) ? st->monitors[m]
        : (Monitor){ 0, 0, st->total_screen_w, st->total_screen_h,
                     st->cfg.left_inset, st->cfg.right_inset,
                     st->cfg.top_inset, st->cfg.bottom_inset, 1, 0 };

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
            wm_bsp_remove_client(st, dc);
            dc->mode = CLIENT_FLOATING;
            dc->snap_state = snap;
            dc->x = sx;
            dc->y = sy;
            dc->width = (sw >= 10) ? sw : 10;
            dc->height = (sh >= 10) ? sh : 10;
            wm_client_sync_geometry(st, dc);
        }
    } else if (snap == SNAP_BOTTOM || snap == SNAP_TOP_LEFT ||
               snap == SNAP_TOP_RIGHT || snap == SNAP_BOTTOM_LEFT ||
               snap == SNAP_BOTTOM_RIGHT) {
        int sx = 0, sy = 0, sw = 0, sh = 0;
        snap_preview_calculate_rect_in_monitor(
            snap, mon.x, mon.y, mon.width, mon.height,
            mon.left_inset, mon.right_inset, mon.top_inset, mon.bottom_inset,
            &sx, &sy, &sw, &sh);
        wm_bsp_remove_client(st, dc);
        dc->mode = CLIENT_FLOATING;
        dc->snap_state = snap;
        dc->x = sx;
        dc->y = sy;
        dc->width = (sw >= 10) ? sw : 10;
        dc->height = (sh >= 10) ? sh : 10;
        wm_client_sync_geometry(st, dc);
        wm_reflow_all(st);
    } else if (st->new_window_behavior == CLIENT_TILED &&
               drop_target != None && drop_target != dc->win) {
        int dws = dc->is_sticky ? st->cfg.current_workspace : dc->workspace;
        if (dws >= 0 && dws < MAX_WORKSPACE_COUNT) {
            Client *tc = client_find(st->clients, drop_target);
            if (tc && !tc->is_minimized && !tc->is_fullscreen) {
                int tmon = wm_client_monitor_idx(st, tc);
                wm_bsp_remove_client(st, dc);
                dc->mode = CLIENT_TILED;
                dc->snap_state = SNAP_NONE;
                dc->x = tc->x;
                dc->y = tc->y;
                if (dc->is_sticky) {
                    int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT)
                        ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                    for (int ws = 0; ws < ws_limit; ws++) {
                        if (ws == dws) {
                            bsp_tree_insert(&st->bsp_trees[tmon][ws], dc->win, drop_target, drop_presel, 0.5);
                        } else {
                            bsp_tree_insert(&st->bsp_trees[tmon][ws], dc->win, None, BSP_PRESEL_NONE, 0.5);
                        }
                    }
                } else {
                    bsp_tree_insert(&st->bsp_trees[tmon][dws], dc->win, drop_target, drop_presel, 0.5);
                }
                wm_reflow_all(st);
            }
        }
    }
}

static int move_should_stop(const WmState *st) {
    if (!st || st->should_quit) return 1;
    if (st->running_flag && !(*st->running_flag)) return 1;
    return 0;
}

static int move_next_event(WmState *st, XEvent *ev) {
    Display *dpy = st->dpy;
    while (!move_should_stop(st)) {
        if (XPending(dpy) > 0) {
            XNextEvent(dpy, ev);
            return 1;
        }
        struct pollfd pfds[2];
        nfds_t nfds = 1;
        pfds[0].fd = ConnectionNumber(dpy);
        pfds[0].events = POLLIN;
        pfds[0].revents = 0;
        if (st->sig_fd >= 0) {
            pfds[1].fd = st->sig_fd;
            pfds[1].events = POLLIN;
            pfds[1].revents = 0;
            nfds = 2;
        }
        int pr = poll(pfds, nfds, -1);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return 0;
        }
        if (pfds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            return 0;
        }
        if (nfds == 2 && (pfds[1].revents & POLLIN)) {
            return 0;
        }
    }
    return 0;
}

static int is_moved_client_event_win(const Client *c, Window moved_win, Window ev_win) {
    (void)c;
    return (ev_win != None && ev_win == moved_win);
}

static void forward_background_event(MoveResizeData *passdata, XEvent *ev) {
    WmState *st = passdata->st;
    if (ev->type == DestroyNotify || ev->type == UnmapNotify) {
        Window ew = (ev->type == DestroyNotify) ? ev->xdestroywindow.window : ev->xunmap.window;
        if (ew != None && ew == passdata->drop_target_win) {
            passdata->drop_target_win = None;
            passdata->drop_presel = (int)BSP_PRESEL_NONE;
            snap_preview_hide(st->dpy, &st->snap_preview);
        }
    }
    wm_handle_event(st, ev);
    if (!client_find(st->clients, passdata->moved_win)) {
        passdata->client_gone = 1;
        passdata->c = NULL;
    }
}

/* Direct port of xfwm4 clientButtonReleaseFilter */
static void wait_for_button_release(MoveResizeData *passdata) {
    WmState *st = passdata->st;
    XEvent ev;
    while (!move_should_stop(st)) {
        if (!move_next_event(st, &ev)) {
            break;
        }
        if (ev.type == ButtonRelease) {
            st->last_x_time = ev.xbutton.time;
            if (passdata->button == AnyButton || passdata->button == ev.xbutton.button) {
                passdata->released = 1;
                break;
            }
        } else if (ev.type == KeyPress) {
            st->last_x_time = ev.xkey.time;
            if (ev.xkey.keycode == passdata->key_cancel) {
                break;
            }
        } else if (ev.type == DestroyNotify &&
                   is_moved_client_event_win(passdata->c, passdata->moved_win, ev.xdestroywindow.window)) {
            passdata->client_gone = 1;
            break;
        } else if (ev.type == UnmapNotify &&
                   is_moved_client_event_win(passdata->c, passdata->moved_win, ev.xunmap.window)) {
            if (!ev.xunmap.send_event && ev.xunmap.event != passdata->moved_win) {
                continue;
            }
            if (passdata->c && !ev.xunmap.send_event && passdata->c->ignore_unmap > 0) {
                passdata->c->ignore_unmap--;
                continue;
            }
            passdata->client_gone = 1;
            break;
        } else if (ev.type == DestroyNotify || ev.type == UnmapNotify ||
                   ev.type == MapRequest || ev.type == ConfigureRequest ||
                   ev.type == Expose || ev.type == PropertyNotify ||
                   (st->has_xrandr && ev.type == st->rr_event_base + RRScreenChangeNotify) ||
                   (st->has_xsync && ev.type == st->xsync_event_base + XSyncAlarmNotify)) {
            forward_background_event(passdata, &ev);
            if (passdata->client_gone) break;
        }
    }
}

/* Direct port of xfwm4 clientMoveEventFilter inside modal XNextEvent loop */
static void run_move_loop(MoveResizeData *passdata, int *out_release_x, int *out_release_y) {
    WmState *st = passdata->st;
    Display *dpy = st->dpy;
    Client *c = passdata->c;
    XEvent ev;
    int moving = 1;

    *out_release_x = passdata->mx;
    *out_release_y = passdata->my;

    while (moving && !move_should_stop(st)) {
        if (!move_next_event(st, &ev)) {
            passdata->cancelled = 1;
            passdata->released = 1;
            snap_preview_hide(dpy, &st->snap_preview);
            break;
        }

        if (ev.type == KeyPress) {
            st->last_x_time = ev.xkey.time;
            while (XCheckMaskEvent(dpy, KeyPressMask, &ev)) {
                st->last_x_time = ev.xkey.time;
            }

            if (ev.xkey.keycode == passdata->key_left) {
                client_move_pointer(dpy, -1, 0, MOVERESIZE_KEY_STEP);
            } else if (ev.xkey.keycode == passdata->key_right) {
                client_move_pointer(dpy, 1, 0, MOVERESIZE_KEY_STEP);
            } else if (ev.xkey.keycode == passdata->key_up) {
                client_move_pointer(dpy, 0, -1, MOVERESIZE_KEY_STEP);
            } else if (ev.xkey.keycode == passdata->key_down) {
                client_move_pointer(dpy, 0, 1, MOVERESIZE_KEY_STEP);
            } else if (ev.xkey.keycode == passdata->key_cancel) {
                moving = 0;
                passdata->cancelled = 1;
                passdata->released = passdata->use_keys;
                snap_preview_hide(dpy, &st->snap_preview);
                c->x = passdata->cancel_x;
                c->y = passdata->cancel_y;
                if (c->width != passdata->cancel_w || c->height != passdata->cancel_h) {
                    c->width = passdata->cancel_w;
                    c->height = passdata->cancel_h;
                }
                c->is_maximized = passdata->cancel_maximized ? 1U : 0U;
                ewmh_sync_client_state_all(dpy, c);
                XMoveWindow(dpy, client_outer_win(c), c->x, c->y);
            }
        } else if (ev.type == ButtonRelease) {
            st->last_x_time = ev.xbutton.time;
            *out_release_x = ev.xbutton.x_root;
            *out_release_y = ev.xbutton.y_root;
            moving = 0;
            passdata->released = (passdata->use_keys ||
                                  passdata->button == AnyButton ||
                                  passdata->button == ev.xbutton.button);
        } else if (ev.type == MotionNotify) {
            st->last_x_time = ev.xmotion.time;
            /* Coalesce queued MotionNotify events (exact xfwm4 behavior) */
            while (XCheckMaskEvent(dpy, PointerMotionMask | ButtonMotionMask, &ev)) {
                st->last_x_time = ev.xmotion.time;
            }

            long dx_l = (long)ev.xmotion.x_root - (long)passdata->mx;
            long dy_l = (long)ev.xmotion.y_root - (long)passdata->my;
            int dx = clamp_coord(dx_l);
            int dy = clamp_coord(dy_l);
            *out_release_x = ev.xmotion.x_root;
            *out_release_y = ev.xmotion.y_root;

            if (c->mode == CLIENT_TILED) {
                if (abs(dx) <= MOVERESIZE_DETACH_THRESHOLD &&
                    abs(dy) <= MOVERESIZE_DETACH_THRESHOLD) {
                    continue;
                }
                wm_bsp_remove_client(st, c);
                c->mode = CLIENT_FLOATING;
                c->snap_state = SNAP_NONE;
                passdata->detached_tile = 1;
                wm_reflow_all(st);
            }

            if (ewmh_begin_move_clears_maximized(c)) {
                ewmh_sync_client_state_all(dpy, c);
            }

            int nx = clamp_coord((long)passdata->ox + (long)dx);
            int ny = clamp_coord((long)passdata->oy + (long)dy);

            update_move_snap_preview(passdata, ev.xmotion.x_root, ev.xmotion.y_root);

            if (c->mode == CLIENT_FLOATING &&
                st->snap_preview.current_snap == SNAP_NONE &&
                !(ev.xmotion.state & ShiftMask)) {
                apply_move_edge_resistance(st, c, &nx, &ny);
            }

            c->x = nx;
            c->y = ny;
            XMoveWindow(dpy, client_outer_win(c), c->x, c->y);
        } else if (ev.type == DestroyNotify &&
                   is_moved_client_event_win(c, passdata->moved_win, ev.xdestroywindow.window)) {
            moving = 0;
            passdata->client_gone = 1;
            snap_preview_hide(dpy, &st->snap_preview);
        } else if (ev.type == UnmapNotify &&
                   is_moved_client_event_win(c, passdata->moved_win, ev.xunmap.window)) {
            if (!ev.xunmap.send_event && ev.xunmap.event != passdata->moved_win) {
                continue;
            }
            if (!ev.xunmap.send_event && c->ignore_unmap > 0) {
                c->ignore_unmap--;
                continue;
            }
            moving = 0;
            passdata->client_gone = 1;
            snap_preview_hide(dpy, &st->snap_preview);
        } else if (ev.type == ClientMessage &&
                   ev.xclient.message_type == st->atoms.net_wm_moveresize &&
                   (int)ev.xclient.data.l[2] == WM_MOVERESIZE_CANCEL &&
                   is_moved_client_event_win(c, passdata->moved_win, ev.xclient.window)) {
            moving = 0;
            passdata->cancelled = 1;
            passdata->released = 1;
            snap_preview_hide(dpy, &st->snap_preview);
        } else if (ev.type == EnterNotify) {
            /* Ignore enter events while moving (exact xfwm4 behavior) */
        } else if (ev.type == Expose || ev.type == ConfigureNotify || ev.type == PropertyNotify ||
                   ev.type == DestroyNotify || ev.type == UnmapNotify ||
                   ev.type == MapRequest || ev.type == ConfigureRequest ||
                   (st->has_xrandr && ev.type == st->rr_event_base + RRScreenChangeNotify) ||
                   (st->has_xsync && ev.type == st->xsync_event_base + XSyncAlarmNotify)) {
            forward_background_event(passdata, &ev);
            if (passdata->client_gone) {
                moving = 0;
                snap_preview_hide(dpy, &st->snap_preview);
            }
        }
    }
}

/* Direct port of xfwm4 clientMove */
int muzu_client_move(WmState *st, Client *c, XEvent *start_ev) {
    if (!st || !st->dpy || !c || !ewmh_can_drag_client(c)) return 0;
    if (c->is_fullscreen || st->drag.client != NULL) return 0;

    Display *dpy = st->dpy;
    MoveResizeData passdata;
    memset(&passdata, 0, sizeof(passdata));

    passdata.st = st;
    passdata.c = c;
    passdata.moved_win = c->win;
    passdata.cancel_x = passdata.ox = c->x;
    passdata.cancel_y = passdata.oy = c->y;
    passdata.cancel_w = c->width;
    passdata.cancel_h = c->height;
    passdata.cancel_maximized = c->is_maximized ? 1 : 0;
    passdata.button = AnyButton;
    passdata.can_snap = muzu_move_should_snap(c);
    passdata.drop_target_win = None;
    passdata.drop_presel = (int)BSP_PRESEL_NONE;
    passdata.key_left = XKeysymToKeycode(dpy, XK_Left);
    passdata.key_right = XKeysymToKeycode(dpy, XK_Right);
    passdata.key_up = XKeysymToKeycode(dpy, XK_Up);
    passdata.key_down = XKeysymToKeycode(dpy, XK_Down);
    passdata.key_cancel = XKeysymToKeycode(dpy, XK_Escape);

    Time grab_time = CurrentTime;
    if (start_ev && start_ev->type == ButtonPress) {
        passdata.button = start_ev->xbutton.button;
        passdata.mx = start_ev->xbutton.x_root;
        passdata.my = start_ev->xbutton.y_root;
        grab_time = start_ev->xbutton.time;
    } else if (start_ev && start_ev->type == ClientMessage) {
        int sx = clamp_coord(start_ev->xclient.data.l[0]);
        int sy = clamp_coord(start_ev->xclient.data.l[1]);
        if (sx == 0 && sy == 0) {
            Window qrr = None, qcr = None;
            int qwx = 0, qwy = 0;
            unsigned int qmask = 0;
            XQueryPointer(dpy, st->root, &qrr, &qcr, &sx, &sy, &qwx, &qwy, &qmask);
        }
        passdata.mx = clamp_coord(sx);
        passdata.my = clamp_coord(sy);
        grab_time = st->last_x_time;
    } else {
        Window qrr = None, qcr = None;
        int qwx = 0, qwy = 0;
        unsigned int qmask = 0;
        XQueryPointer(dpy, st->root, &qrr, &qcr,
                      &passdata.mx, &passdata.my, &qwx, &qwy, &qmask);
        passdata.released = 0;
        passdata.use_keys = 1;
        grab_time = st->last_x_time;
    }

    Cursor move_cursor = XCreateFontCursor(dpy, XC_fleur);
    int g1 = XGrabKeyboard(dpy, st->root, False,
                           GrabModeAsync, GrabModeAsync, grab_time);
    int g2 = XGrabPointer(dpy, st->root, False, MOVERESIZE_POINTER_EVENT_MASK,
                          GrabModeAsync, GrabModeAsync,
                          None, move_cursor, grab_time);
    if (g1 != GrabSuccess || g2 != GrabSuccess) {
        if (g1 == GrabSuccess) XUngrabKeyboard(dpy, grab_time);
        if (g2 == GrabSuccess) XUngrabPointer(dpy, grab_time);
        if (move_cursor != None) {
            XFreeCursor(dpy, move_cursor);
        }
        XBell(dpy, 0);
        return 0;
    }

    st->drag.client = c;
    workspace_set_anim_hint(dpy, client_outer_win(c), NULL);
    st->drag.is_resize = 0;
    st->drag.resize_dir = WM_MOVERESIZE_MOVE;
    st->drag.start_x = passdata.mx;
    st->drag.start_y = passdata.my;
    st->drag.orig_x = c->x;
    st->drag.orig_y = c->y;
    st->drag.orig_w = c->width;
    st->drag.orig_h = c->height;

    int rel_x = passdata.mx;
    int rel_y = passdata.my;
    run_move_loop(&passdata, &rel_x, &rel_y);

    if (!passdata.client_gone && !passdata.cancelled && passdata.c != NULL) {
        apply_move_snap_on_release(&passdata, rel_x, rel_y);
    } else {
        snap_preview_hide(dpy, &st->snap_preview);
    }

    if (!passdata.client_gone && !move_should_stop(st) &&
        passdata.button != AnyButton && !passdata.released) {
        wait_for_button_release(&passdata);
    }

    st->drag.client = NULL;
    st->drag.drop_target_win = None;
    st->drag.drop_presel = (int)BSP_PRESEL_NONE;

    XUngrabKeyboard(dpy, CurrentTime);
    XUngrabPointer(dpy, CurrentTime);
    if (move_cursor != None) {
        XFreeCursor(dpy, move_cursor);
    }
    if (passdata.client_gone && client_find(st->clients, passdata.moved_win) != NULL) {
        wm_client_teardown(st, passdata.moved_win);
    }
    XSync(dpy, False);

    return !passdata.cancelled && !passdata.client_gone;
}

static int run_keyboard_moveresize(WmState *st, Client *c, int is_resize) {
    if (!st || !st->dpy || !c || !ewmh_can_drag_client(c)) return 0;
    if (c->is_fullscreen || st->drag.client != NULL) return 0;
    if (is_resize && (!c->can_resize || c->is_shaded)) return 0;

    Display *dpy = st->dpy;
    int g = XGrabKeyboard(dpy, st->root, False,
                          GrabModeAsync, GrabModeAsync, st->last_x_time);
    if (g != GrabSuccess) {
        XBell(dpy, 0);
        return 0;
    }

    MoveResizeData passdata;
    memset(&passdata, 0, sizeof(passdata));
    passdata.st = st;
    passdata.c = c;
    passdata.moved_win = c->win;
    passdata.use_keys = 1;
    passdata.cancel_x = passdata.ox = c->x;
    passdata.cancel_y = passdata.oy = c->y;
    passdata.cancel_w = c->width;
    passdata.cancel_h = c->height;
    passdata.cancel_maximized = c->is_maximized ? 1 : 0;
    passdata.drop_target_win = None;
    passdata.drop_presel = (int)BSP_PRESEL_NONE;
    passdata.key_left = XKeysymToKeycode(dpy, XK_Left);
    passdata.key_right = XKeysymToKeycode(dpy, XK_Right);
    passdata.key_up = XKeysymToKeycode(dpy, XK_Up);
    passdata.key_down = XKeysymToKeycode(dpy, XK_Down);
    passdata.key_cancel = XKeysymToKeycode(dpy, XK_Escape);
    KeyCode key_return = XKeysymToKeycode(dpy, XK_Return);
    KeyCode key_kp_enter = XKeysymToKeycode(dpy, XK_KP_Enter);

    st->drag.client = c;
    workspace_set_anim_hint(dpy, client_outer_win(c), NULL);
    st->drag.is_resize = is_resize ? 1 : 0;
    st->drag.resize_dir = is_resize ? WM_MOVERESIZE_SIZE_KEYBOARD : WM_MOVERESIZE_MOVE_KEYBOARD;
    st->drag.start_x = c->x;
    st->drag.start_y = c->y;
    st->drag.orig_x = c->x;
    st->drag.orig_y = c->y;
    st->drag.orig_w = c->width;
    st->drag.orig_h = c->height;

    SizeLimits lim;
    memset(&lim, 0, sizeof(lim));
    if (is_resize) {
        get_client_size_limits(st, c, &lim);
    }

    int locked_dx = 0, locked_dy = 0;
    int active = 1;
    XEvent ev;

    while (active && !move_should_stop(st)) {
        if (!move_next_event(st, &ev)) {
            passdata.cancelled = 1;
            break;
        }

        if (ev.type == KeyPress) {
            st->last_x_time = ev.xkey.time;
            KeyCode kc = ev.xkey.keycode;
            int arrow_dx = 0, arrow_dy = 0;

            if (passdata.key_left != 0 && kc == passdata.key_left) arrow_dx = -1;
            else if (passdata.key_right != 0 && kc == passdata.key_right) arrow_dx = 1;
            else if (passdata.key_up != 0 && kc == passdata.key_up) arrow_dy = -1;
            else if (passdata.key_down != 0 && kc == passdata.key_down) arrow_dy = 1;

            if (arrow_dx != 0 || arrow_dy != 0) {
                if (c->mode == CLIENT_TILED) {
                    wm_bsp_remove_client(st, c);
                    c->mode = CLIENT_FLOATING;
                    c->snap_state = SNAP_NONE;
                    passdata.detached_tile = 1;
                    wm_reflow_all(st);
                }
                if (ewmh_begin_move_clears_maximized(c)) {
                    ewmh_sync_client_state_all(dpy, c);
                }
                if (is_resize) {
                    muzu_kbd_resize_step(&locked_dx, &locked_dy,
                                         arrow_dx, arrow_dy, MOVERESIZE_KEY_STEP,
                                         &c->x, &c->y, &c->width, &c->height, &lim);
                    wm_client_sync_geometry(st, c);
                } else {
                    int nx = clamp_coord((long)c->x + (long)arrow_dx * MOVERESIZE_KEY_STEP);
                    int ny = clamp_coord((long)c->y + (long)arrow_dy * MOVERESIZE_KEY_STEP);
                    if (c->mode == CLIENT_FLOATING && !(ev.xkey.state & ShiftMask)) {
                        apply_move_edge_resistance(st, c, &nx, &ny);
                    }
                    c->x = nx;
                    c->y = ny;
                    XMoveWindow(dpy, client_outer_win(c), c->x, c->y);
                }
            } else if ((key_return != 0 && kc == key_return) ||
                       (key_kp_enter != 0 && kc == key_kp_enter)) {
                active = 0;
            } else if (passdata.key_cancel != 0 && kc == passdata.key_cancel) {
                active = 0;
                passdata.cancelled = 1;
                c->x = passdata.cancel_x;
                c->y = passdata.cancel_y;
                c->width = passdata.cancel_w;
                c->height = passdata.cancel_h;
                c->is_maximized = passdata.cancel_maximized ? 1U : 0U;
                ewmh_sync_client_state_all(dpy, c);
                if (is_resize) {
                    wm_client_sync_geometry(st, c);
                } else {
                    XMoveWindow(dpy, client_outer_win(c), c->x, c->y);
                }
            }
        } else if (ev.type == DestroyNotify &&
                   is_moved_client_event_win(c, passdata.moved_win, ev.xdestroywindow.window)) {
            active = 0;
            passdata.client_gone = 1;
        } else if (ev.type == UnmapNotify &&
                   is_moved_client_event_win(c, passdata.moved_win, ev.xunmap.window)) {
            if (!ev.xunmap.send_event && ev.xunmap.event != passdata.moved_win) {
                continue;
            }
            if (!ev.xunmap.send_event && c->ignore_unmap > 0) {
                c->ignore_unmap--;
                continue;
            }
            active = 0;
            passdata.client_gone = 1;
        } else if (ev.type == ClientMessage &&
                   ev.xclient.message_type == st->atoms.net_wm_moveresize &&
                   (int)ev.xclient.data.l[2] == WM_MOVERESIZE_CANCEL &&
                   is_moved_client_event_win(c, passdata.moved_win, ev.xclient.window)) {
            active = 0;
            passdata.cancelled = 1;
        } else if (ev.type == Expose || ev.type == ConfigureNotify || ev.type == PropertyNotify ||
                   ev.type == DestroyNotify || ev.type == UnmapNotify ||
                   ev.type == MapRequest || ev.type == ConfigureRequest ||
                   (st->has_xrandr && ev.type == st->rr_event_base + RRScreenChangeNotify) ||
                   (st->has_xsync && ev.type == st->xsync_event_base + XSyncAlarmNotify)) {
            forward_background_event(&passdata, &ev);
            if (passdata.client_gone) {
                active = 0;
            } else {
                c = passdata.c;
            }
        }
    }

    if (!passdata.client_gone && passdata.c != NULL) {
        wm_send_synthetic_configure_notify(st, passdata.c);
    }

    st->drag.client = NULL;
    st->drag.drop_target_win = None;
    st->drag.drop_presel = (int)BSP_PRESEL_NONE;

    XUngrabKeyboard(dpy, CurrentTime);
    if (passdata.client_gone && client_find(st->clients, passdata.moved_win) != NULL) {
        wm_client_teardown(st, passdata.moved_win);
    }
    XSync(dpy, False);

    return !passdata.cancelled && !passdata.client_gone;
}

int muzu_client_move_keyboard(WmState *st, Client *c) {
    return run_keyboard_moveresize(st, c, 0);
}

int muzu_client_resize_keyboard(WmState *st, Client *c) {
    return run_keyboard_moveresize(st, c, 1);
}
