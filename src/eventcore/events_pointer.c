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
#include "framerender.h"
#include "moveresize.h"
#include "client_props.h"
#include "ewmh.h"
#include "wm_sync.h"
#include "theme.h"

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


static void show_desktop_menu_at(WmState *st, int x_root, int y_root, Time event_time) {
    int m = monitor_find_for_point(st->monitors, st->monitor_count, x_root, y_root);
    int mx_end = (st->monitor_count > 0) ? (st->monitors[m].x + st->monitors[m].width) : st->total_screen_w;
    int my_end = (st->monitor_count > 0) ? (st->monitors[m].y + st->monitors[m].height) : st->total_screen_h;
    menu_show(st->dpy, &st->desktop_menu, x_root, y_root, mx_end, my_end, event_time);
}

static int frame_btn_is_allowed(const Client *c, int btn) {
    if (!c) return 0;
    if (btn == FRAME_BTN_DESK) return 1;
    if (btn == FRAME_BTN_SHADE) return !c->is_fullscreen;
    if (btn == FRAME_BTN_ICONIFY) return (c->mwm_funcs & MWM_ALLOW_MIN) != 0;
    if (btn == FRAME_BTN_MAX) return c->can_fullscreen && (c->mwm_funcs & MWM_ALLOW_MAX) != 0;
    if (btn == FRAME_BTN_CLOSE) return (c->mwm_funcs & MWM_ALLOW_CLOSE) != 0;
    return 0;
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
            int idx = menu_hit_test(&st->desktop_menu, ev->xbutton.x, ev->xbutton.y);
            if (idx >= 0) {
                st->desktop_menu.hovered_idx = idx;
                if (ev->xbutton.button == Button1) {
                    menu_activate_hovered(st->dpy, &st->desktop_menu);
                }
            }
            return;
        }
        wm_dismiss_desktop_menu(st);
        if (ev->xbutton.button == Button3 && st->desktop_menu_enabled) {
            show_desktop_menu_at(st, ev->xbutton.x_root, ev->xbutton.y_root, ev->xbutton.time);
        }
        return;
    }

    if (ev->xbutton.window == st->root && ev->xbutton.button == Button3) {
        if (st->desktop_menu_enabled) {
            show_desktop_menu_at(st, ev->xbutton.x_root, ev->xbutton.y_root, ev->xbutton.time);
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

    if (ev->xbutton.window == c->win) {
        XAllowEvents(st->dpy, ReplayPointer, ev->xbutton.time);
        return;
    }

    if (c->frame != None && ev->xbutton.button == Button1) {
        int btn = frame_hit_button(c, ev->xbutton.window);
        if (btn != FRAME_BTN_NONE) {
            if (frame_btn_is_allowed(c, btn)) {
                c->pressed_btn = (unsigned int)btn;
                frame_render_button(st, c, btn);
            }
            return;
        }
        int rdir = frame_hit_resize_dir(c, ev->xbutton.window, ev->xbutton.x_root, ev->xbutton.y_root);
        if (rdir >= 0 && ewmh_can_drag_client(c)) {
            wm_start_client_drag(st, c, 1, rdir, ev->xbutton.x_root, ev->xbutton.y_root);
            return;
        }
        if (ev->xbutton.window == c->title_win || ev->xbutton.window == c->label ||
            ev->xbutton.window == c->icon) {
            Time dt = (c->last_tb_click_time != CurrentTime && ev->xbutton.time != CurrentTime)
                          ? (ev->xbutton.time - c->last_tb_click_time)
                          : 9999UL;
            c->last_tb_click_time = ev->xbutton.time;
            if (dt <= 350UL && c->can_fullscreen && !c->is_fullscreen) {
                c->last_tb_click_time = CurrentTime;
                wm_toggle_maximize_client(st, c);
                return;
            }
            if (ewmh_can_drag_client(c)) {
                muzu_client_move(st, c, ev);
            }
            return;
        }
    }
}

void ev_handle_leave_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xcrossing.time);
    if (st->desktop_menu.is_visible && ev->xcrossing.window == st->desktop_menu.win) {
        if (st->desktop_menu.hovered_idx != -1) {
            st->desktop_menu.hovered_idx = -1;
            menu_render(st->dpy, &st->desktop_menu);
        }
        return;
    }
    Client *c = client_find_by_any(st->clients, ev->xcrossing.window);
    if (c && c->frame != None) {
        int btn = frame_hit_button(c, ev->xcrossing.window);
        if (btn != FRAME_BTN_NONE && (int)c->hover_btn == btn) {
            c->hover_btn = FRAME_BTN_NONE;
            frame_render_button(st, c, btn);
        }
    }
}

void ev_handle_enter_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xcrossing.time);
    Client *c = client_find_by_any(st->clients, ev->xcrossing.window);
    if (c && c->frame != None) {
        int btn = frame_hit_button(c, ev->xcrossing.window);
        if (btn != FRAME_BTN_NONE) {
            c->hover_btn = (unsigned int)btn;
            frame_render_button(st, c, btn);
        }
    }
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
    if (!st) return;
    st->snap_preview.current_snap = SNAP_NONE;
    snap_preview_show_rect(st->dpy, &st->snap_preview, r.x, r.y, r.width, r.height);
}

void ev_handle_motion_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xmotion.time);
    if (st->desktop_menu.is_visible) {
        if (ev->xmotion.window == st->desktop_menu.win) {
            int idx = menu_hit_test(&st->desktop_menu, ev->xmotion.x, ev->xmotion.y);
            if (idx != st->desktop_menu.hovered_idx) {
                st->desktop_menu.hovered_idx = idx;
                menu_render(st->dpy, &st->desktop_menu);
            }
        }
        return;
    }

    if (!st->drag.client) {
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
                    monitor_to_layout_config(&st->monitors[mon_idx], rws, &mon_cfg);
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
                                                st->atoms.wm_protocols,
                                                st->atoms.net_wm_sync_request,
                                                ev->xmotion.time,
                                                now_ms, WM_SYNC_TIMEOUT_MS);
                }
            }
            wm_client_sync_geometry(st, rc);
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
    if (st->desktop_menu.is_visible) {
        if (ev->xbutton.window == st->desktop_menu.win && ev->xbutton.button == Button1) {
            int idx = menu_hit_test(&st->desktop_menu, ev->xbutton.x, ev->xbutton.y);
            if (idx >= 0) {
                st->desktop_menu.hovered_idx = idx;
                menu_activate_hovered(st->dpy, &st->desktop_menu);
            }
        }
        return;
    }

    if (!st->drag.client && ev->xbutton.button == Button1) {
        for (Client *pc = st->clients; pc; pc = pc->next) {
            if (pc->pressed_btn == FRAME_BTN_NONE) continue;
            int pbtn = (int)pc->pressed_btn;
            pc->pressed_btn = FRAME_BTN_NONE;
            frame_render_button(st, pc, pbtn);
            int rel_btn = frame_hit_button(pc, ev->xbutton.window);
            XWindowAttributes bwa;
            int in_bounds = (ev->xbutton.window != None &&
                             XGetWindowAttributes(st->dpy, ev->xbutton.window, &bwa) &&
                             ev->xbutton.x >= 0 && ev->xbutton.y >= 0 &&
                             ev->xbutton.x < bwa.width && ev->xbutton.y < bwa.height);
            if (rel_btn == pbtn && (int)pc->hover_btn == pbtn && in_bounds &&
                frame_btn_is_allowed(pc, pbtn)) {
                if (pbtn == FRAME_BTN_CLOSE) wm_close_client(st, pc);
                else if (pbtn == FRAME_BTN_ICONIFY) wm_minimize_client(st, pc);
                else if (pbtn == FRAME_BTN_MAX) wm_toggle_maximize_client(st, pc);
                else if (pbtn == FRAME_BTN_SHADE) {
                    wm_set_client_shaded(st, pc, !pc->is_shaded);
                }
                else if (pbtn == FRAME_BTN_DESK) {
                    int reflow = 0, restack = 0;
                    wm_set_client_sticky(st, pc, !pc->is_sticky, &reflow, &restack);
                    ewmh_sync_client_state_all(st->dpy, pc);
                    frame_render_button(st, pc, FRAME_BTN_DESK);
                    if (reflow) wm_reflow_all(st);
                    if (restack) wm_restack_layers(st);
                }
            }
            return;
        }
    }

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
                    ewmh_set_allowed_actions_ex(st->dpy, dc->win, (int)dc->can_fullscreen);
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

