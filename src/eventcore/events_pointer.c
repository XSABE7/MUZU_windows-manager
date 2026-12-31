// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include "events_internal.h"
#include "actions.h"
#include "frame.h"
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "wm_sync.h"
#include "theme.h"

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

static void show_window_menu_at(WmState *st, Window target_win, int x_root, int y_root) {
    int m = monitor_find_for_point(st->monitors, st->monitor_count, x_root, y_root);
    int mx_end = (st->monitor_count > 0) ? (st->monitors[m].x + st->monitors[m].width) : st->total_screen_w;
    int my_end = (st->monitor_count > 0) ? (st->monitors[m].y + st->monitors[m].height) : st->total_screen_h;
    st->window_menu_target = target_win;
    menu_show(st->dpy, &st->window_menu, x_root, y_root, mx_end, my_end);
    if (st->window_menu.gtk_menu != NULL) {
        return;
    }
    if (XGrabPointer(st->dpy, st->root, True, ButtonPressMask | PointerMotionMask,
                     GrabModeAsync, GrabModeAsync, None, None, CurrentTime) != GrabSuccess) {
        wm_dismiss_window_menu(st);
    }
}

void ev_handle_button_press(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xbutton.time);
    if (ev->xbutton.time != CurrentTime) {
        st->last_user_time = ev->xbutton.time;
    }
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

    if (st->window_menu.is_visible) {
        if (ev->xbutton.window == st->window_menu.win) {
            menu_handle_click(st->dpy, &st->window_menu, ev->xbutton.button, ev->xbutton.x, ev->xbutton.y);
            wm_dismiss_window_menu(st);
        } else {
            wm_dismiss_window_menu(st);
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
            if (ewmh_can_drag_client(c) && c->can_resize && !c->is_shaded) {
                int rdir = wm_resolve_resize_dir(c->x, c->y, c->width, c->height,
                                                 ev->xbutton.x_root, ev->xbutton.y_root);
                wm_start_client_drag(st, c, 1, rdir,
                                     ev->xbutton.x_root, ev->xbutton.y_root);
            }
        } else {
            ev_dispatch_shortcut_action(st, mb->type, 0, mb->exec_cmd, c, 0);
        }
        return;
    }

    if (c->frame != None && ev->xbutton.window == c->frame) {
        if (ev->xbutton.button == Button1) {
            int th = beb4u_effective_titlebar_height(&st->beb4u, c);
            if (th > 0 && ev->xbutton.y >= 0 && ev->xbutton.y < th) {
                Beb4uButton btn = beb4u_hit_test_button(&st->beb4u, c->width,
                                                        ev->xbutton.x, ev->xbutton.y);
                if (btn == BEB4U_BTN_CLOSE) {
                    wm_close_client(st, c);
                    return;
                } else if (btn == BEB4U_BTN_MAXIMIZE) {
                    wm_toggle_maximize_client(st, c);
                    return;
                } else if (btn == BEB4U_BTN_MINIMIZE) {
                    wm_minimize_client(st, c);
                    return;
                }
            }
            int rdir = (!c->is_shaded)
                ? beb4u_hit_test_resize(&st->beb4u, c, c->width, c->height,
                                        ev->xbutton.x, ev->xbutton.y)
                : -1;
            if (rdir >= 0) {
                if (ewmh_can_drag_client(c) && c->can_resize && (c->mwm_funcs & MWM_ALLOW_RESIZE)) {
                    wm_start_client_drag(st, c, 1, rdir,
                                         ev->xbutton.x_root, ev->xbutton.y_root);
                }
                return;
            }
            if (th > 0 && ev->xbutton.y >= 0 && ev->xbutton.y < th) {
                int dx = ev->xbutton.x_root - st->last_tb_click_x;
                int dy = ev->xbutton.y_root - st->last_tb_click_y;
                int is_dbl = (st->last_tb_click_win == c->win &&
                              (Time)(ev->xbutton.time - st->last_tb_click_time) <= 350 &&
                              abs(dx) <= 6 && abs(dy) <= 6);
                if (is_dbl) {
                    st->last_tb_click_win = None;
                    wm_toggle_maximize_client(st, c);
                    return;
                }
                st->last_tb_click_win = c->win;
                st->last_tb_click_time = ev->xbutton.time;
                st->last_tb_click_x = ev->xbutton.x_root;
                st->last_tb_click_y = ev->xbutton.y_root;
                if (ewmh_can_drag_client(c) && (c->mwm_funcs & MWM_ALLOW_MOVE)) {
                    muzu_client_move(st, c, ev);
                }
            }
        } else if (ev->xbutton.button == Button3) {
            int th = beb4u_effective_titlebar_height(&st->beb4u, c);
            if (th > 0 && ev->xbutton.y >= 0 && ev->xbutton.y < th &&
                beb4u_hit_test_button(&st->beb4u, c->width,
                                      ev->xbutton.x, ev->xbutton.y) == BEB4U_BTN_NONE) {
                show_window_menu_at(st, c->win, ev->xbutton.x_root, ev->xbutton.y_root);
                return;
            }
        }
    } else if (ev->xbutton.window == c->win) {
        XAllowEvents(st->dpy, ReplayPointer, ev->xbutton.time);
    }
}

void ev_handle_leave_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xcrossing.time);
}

void ev_handle_enter_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xcrossing.time);
    Client *c = client_find_by_any(st->clients, ev->xcrossing.window);
    if (wm_should_focus_on_enter(st->focus_follows_mouse_enabled,
                                 ev->xcrossing.mode,
                                 ev->xcrossing.detail,
                                 st->drag.client != NULL,
                                 st->desktop_menu.is_visible || st->window_menu.is_visible,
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
        if (st->atoms.net_wm_window_opacity != None) {
            unsigned long opacity = (unsigned long)(0.40 * 0xFFFFFFFF);
            XChangeProperty(st->dpy, p->win, st->atoms.net_wm_window_opacity, XA_CARDINAL, 32,
                            PropModeReplace, (unsigned char *)&opacity, 1);
        }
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

void ev_handle_motion_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xmotion.time);
    if (st->desktop_menu.is_visible) {
        if (ev->xmotion.window == st->desktop_menu.win) {
            menu_handle_motion(st->dpy, &st->desktop_menu, ev->xmotion.x, ev->xmotion.y);
        } else if (st->desktop_menu.hover_idx != -1) {
            st->desktop_menu.hover_idx = -1;
            menu_render(st->dpy, &st->desktop_menu);
        }
        return;
    }

    if (st->window_menu.is_visible) {
        if (ev->xmotion.window == st->window_menu.win) {
            menu_handle_motion(st->dpy, &st->window_menu, ev->xmotion.x, ev->xmotion.y);
        } else if (st->window_menu.hover_idx != -1) {
            st->window_menu.hover_idx = -1;
            menu_render(st->dpy, &st->window_menu);
        }
        return;
    }

    if (!st->drag.client) {
        Client *hc = client_find_by_any(st->clients, ev->xmotion.window);
        if (hc && hc->frame != None && ev->xmotion.window == hc->frame) {
            int hover_dir = (hc->can_fullscreen && !hc->is_fullscreen && !hc->is_shaded)
                ? beb4u_hit_test_resize(&st->beb4u, hc, hc->width, hc->height,
                                        ev->xmotion.x, ev->xmotion.y)
                : -1;
            if (hover_dir >= 0 && beb4u_effective_titlebar_height(&st->beb4u, hc) > 0 &&
                beb4u_hit_test_button(&st->beb4u, hc->width, ev->xmotion.x, ev->xmotion.y) != BEB4U_BTN_NONE) {
                hover_dir = -1;
            }
            if (hover_dir != hc->frame_cursor_dir) {
                hc->frame_cursor_dir = hover_dir;
                if (hover_dir < 0) {
                    XUndefineCursor(st->dpy, hc->frame);
                } else {
                    unsigned int shape = XC_sizing;
                    switch (hover_dir) {
                        case WM_MOVERESIZE_SIZE_TOPLEFT:     shape = XC_top_left_corner; break;
                        case WM_MOVERESIZE_SIZE_TOP:         shape = XC_top_side; break;
                        case WM_MOVERESIZE_SIZE_TOPRIGHT:    shape = XC_top_right_corner; break;
                        case WM_MOVERESIZE_SIZE_RIGHT:       shape = XC_right_side; break;
                        case WM_MOVERESIZE_SIZE_BOTTOMRIGHT: shape = XC_bottom_right_corner; break;
                        case WM_MOVERESIZE_SIZE_BOTTOM:      shape = XC_bottom_side; break;
                        case WM_MOVERESIZE_SIZE_BOTTOMLEFT:  shape = XC_bottom_left_corner; break;
                        case WM_MOVERESIZE_SIZE_LEFT:        shape = XC_left_side; break;
                        default: break;
                    }
                    Cursor cur = XCreateFontCursor(st->dpy, shape);
                    if (cur != None) {
                        XDefineCursor(st->dpy, hc->frame, cur);
                        XFreeCursor(st->dpy, cur);
                    }
                }
            }
        }
        return;
    }

    if (st->drag.client) {
        int dx = ev_clamp_int_range((long)ev->xmotion.x_root - (long)st->drag.start_x, -32768, 32768);
        int dy = ev_clamp_int_range((long)ev->xmotion.y_root - (long)st->drag.start_y, -32768, 32768);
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
                int ddx = ev_clamp_int_range((long)ev->xmotion.x_root - (long)st->drag.last_x, -32768, 32768);
                int ddy = ev_clamp_int_range((long)ev->xmotion.y_root - (long)st->drag.last_y, -32768, 32768);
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
            ev_compute_client_size_limits_and_workarea(st, rc,
                                                    &work_x, &work_y, &work_w, &work_h, &lim);
            int fl = 0, fr = 0, ft = 0, fb = 0;
            ev_get_client_frame_extents_cached(st, rc, &fl, &fr, &ft, &fb);
            int fw_extra = fl + fr;
            int fh_extra = ft + fb;
            if (lim.min_w < 1000000) lim.min_w += fw_extra;
            if (lim.max_w > 0 && lim.max_w < 1000000) lim.max_w += fw_extra;
            if ((lim.base_w > 0 || lim.has_aspect) && lim.base_w < 1000000) lim.base_w += fw_extra;
            if (lim.min_h < 1000000) lim.min_h += fh_extra;
            if (lim.max_h > 0 && lim.max_h < 1000000) lim.max_h += fh_extra;
            if ((lim.base_h > 0 || lim.has_aspect) && lim.base_h < 1000000) lim.base_h += fh_extra;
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
                unsigned long long now_ms = ev_monotonic_ms();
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
            dc->x = ev_clamp_int_range((long)st->drag.orig_x + (long)dx, -32768, 32768);
            dc->y = ev_clamp_int_range((long)st->drag.orig_y + (long)dy, -32768, 32768);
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
                                 st->cfg.top_inset, st->cfg.bottom_inset, 1, 0 };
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

void ev_handle_button_release(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xbutton.time);
    if (st->desktop_menu.is_visible || st->window_menu.is_visible) return;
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
                    if (dc->is_shaded) {
                        dc->is_shaded = 0;
                        ewmh_sync_client_state_all(st->dpy, dc);
                    }
                    ewmh_set_allowed_actions_ex(st->dpy, dc->win, (int)dc->can_fullscreen, ewmh_client_can_shade(dc));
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

