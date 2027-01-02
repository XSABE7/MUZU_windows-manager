// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/sync.h>
#include "events_internal.h"
#include "actions.h"
#include "frame.h"
#include "framerender.h"
#include "client_props.h"
#include "ewmh.h"
#include "wm_sync.h"
#include "colormap.h"
#include "xi2.h"

unsigned long long ev_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)(ts.tv_nsec / 1000000L);
}


static void handle_map_request(WmState *st, XEvent *ev) {
    Window w = ev->xmaprequest.window;
    if (w == st->snap_preview.win ||
        (st->alttab.win != None && w == st->alttab.win) ||
        (st->desktop_menu.win != None && w == st->desktop_menu.win) ||
        (st->close_prompt.win != None && w == st->close_prompt.win)) {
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

void ev_get_client_frame_extents_cached(const WmState *st, const Client *c,
                                            int *out_l, int *out_r, int *out_t, int *out_b) {
    (void)st;
    if (!c || c->frame == None) {
        if (out_l) *out_l = 0;
        if (out_r) *out_r = 0;
        if (out_t) *out_t = 0;
        if (out_b) *out_b = 0;
        return;
    }
    if (out_l) *out_l = c->frame_l;
    if (out_r) *out_r = c->frame_r;
    if (out_t) *out_t = c->frame_t;
    if (out_b) *out_b = c->frame_b;
}

void ev_compute_client_size_limits_and_workarea(WmState *st, const Client *c,
                                                    int *out_wx, int *out_wy,
                                                    int *out_ww, int *out_wh,
                                                    SizeLimits *out) {
    LayoutConfig mon_cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    int work_x = mon_cfg.mon_x + mon_cfg.left_inset;
    int work_y = mon_cfg.mon_y + mon_cfg.top_inset;
    int work_w = mon_cfg.screen_width - mon_cfg.left_inset - mon_cfg.right_inset;
    int work_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset;
    if (work_w < 100) work_w = 100;
    if (work_h < 100) work_h = 100;
    int def_min_w = (st->min_window_w > 0) ? st->min_window_w : 100;
    int def_min_h = (st->min_window_h > 0) ? st->min_window_h : 100;
    int fl = 0, fr = 0, ft = 0, fb = 0;
    ev_get_client_frame_extents_cached(st, c, &fl, &fr, &ft, &fb);
    int inner_work_w = (work_w > fl + fr) ? (work_w - fl - fr) : 1;
    int inner_work_h = (work_h > ft + fb) ? (work_h - ft - fb) : 1;
    client_get_size_limits_ex(st->dpy, c->win, inner_work_w, inner_work_h, 0, def_min_w, def_min_h, out);
    if (out_wx) *out_wx = work_x;
    if (out_wy) *out_wy = work_y;
    if (out_ww) *out_ww = work_w;
    if (out_wh) *out_wh = work_h;
}

int ev_clamp_int_range(long v, int lo, int hi) {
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
        ev_compute_client_size_limits_and_workarea(st, c, &work_x, &work_y, &work_w, &work_h, &lim);
        int fl = 0, fr = 0, ft = 0, fb = 0;
        ev_get_client_frame_extents_cached(st, c, &fl, &fr, &ft, &fb);
        int fw_extra = fl + fr;
        int fh_extra = ft + fb;
        if (fw_extra < 0) fw_extra = 0;
        if (fw_extra > 256) fw_extra = 256;
        if (fh_extra < 0) fh_extra = 0;
        if (fh_extra > 256) fh_extra = 256;
        if (cre->value_mask & CWX) c->x = ev_clamp_int_range(cre->x, -32768, 32768);
        if (cre->value_mask & CWY) c->y = ev_clamp_int_range(cre->y, -32768, 32768);
        if (cre->value_mask & CWWidth) {
            long req_w = (long)ev_clamp_int_range(cre->width, 1, 16384) + (long)fw_extra;
            long min_w = (long)((lim.min_w > 0) ? lim.min_w : 1) + (long)fw_extra;
            long max_w = (lim.max_w > 0 && lim.max_w < 16384) ? ((long)lim.max_w + (long)fw_extra) : 16384L;
            if (max_w < min_w) max_w = min_w;
            if (work_w > 0 && (long)c->x + max_w > (long)work_x + (long)work_w) {
                long edge_w = ((long)work_x + (long)work_w) - (long)c->x;
                if (edge_w < min_w) edge_w = min_w;
                if (edge_w < max_w) max_w = edge_w;
            }
            if (req_w < min_w) req_w = min_w;
            if (req_w > max_w) req_w = max_w;
            c->width = ev_clamp_int_range(req_w, 1, 16384);
        }
        if (cre->value_mask & CWHeight) {
            long req_h = (long)ev_clamp_int_range(cre->height, 1, 16384) + (long)fh_extra;
            long min_h = (long)((lim.min_h > 0) ? lim.min_h : 1) + (long)fh_extra;
            long max_h = (lim.max_h > 0 && lim.max_h < 16384) ? ((long)lim.max_h + (long)fh_extra) : 16384L;
            if (max_h < min_h) max_h = min_h;
            if (work_h > 0 && (long)c->y + max_h > (long)work_y + (long)work_h) {
                long edge_h = ((long)work_y + (long)work_h) - (long)c->y;
                if (edge_h < min_h) edge_h = min_h;
                if (edge_h < max_h) max_h = edge_h;
            }
            if (req_h < min_h) req_h = min_h;
            if (req_h > max_h) req_h = max_h;
            c->height = ev_clamp_int_range(req_h, 1, 16384);
        }
        wm_client_sync_geometry(st, c);
        if (cre->value_mask & CWStackMode) {
            if (cre->detail == Above) {
                wm_raise_client_with_transients(st, c);
            } else if (cre->detail == Below) {
                XLowerWindow(st->dpy, client_outer_win(c));
                wm_restack_layers(st);
            }
        }
        wm_send_synthetic_configure_notify(st, c);
    } else if (c) {
        if ((cre->value_mask & CWStackMode) && !client_is_hidden(c)) {
            if (cre->detail == Above) {
                wm_raise_client_with_transients(st, c);
            } else if (cre->detail == Below) {
                XLowerWindow(st->dpy, client_outer_win(c));
                wm_restack_layers(st);
            }
        }
        wm_send_synthetic_configure_notify(st, c);
    } else {
        XWindowChanges wc;
        wc.x = ev_clamp_int_range(cre->x, -32768, 32768);
        wc.y = ev_clamp_int_range(cre->y, -32768, 32768);
        wc.width = (cre->value_mask & CWWidth) ? ev_clamp_int_range(cre->width, 1, 16384) : cre->width;
        wc.height = (cre->value_mask & CWHeight) ? ev_clamp_int_range(cre->height, 1, 16384) : cre->height;
        wc.border_width = (cre->value_mask & CWBorderWidth) ? ev_clamp_int_range(cre->border_width, 0, 64) : cre->border_width;
        wc.sibling = cre->above;
        wc.stack_mode = cre->detail;
        XConfigureWindow(st->dpy, cre->window, (unsigned int)cre->value_mask, &wc);
    }
}

static void handle_unmap_or_destroy(WmState *st, XEvent *ev) {
    Window w = (ev->type == DestroyNotify) ? ev->xdestroywindow.window : ev->xunmap.window;
    if (w == st->snap_preview.win ||
        (st->alttab.win != None && w == st->alttab.win) ||
        (st->desktop_menu.win != None && w == st->desktop_menu.win) ||
        (st->close_prompt.win != None && w == st->close_prompt.win)) {
        return;
    }
    Client *c = client_find_by_any(st->clients, w);
    if (c) {
        if (ev->type == UnmapNotify) {
            if (w != c->win) {
                return;
            }
            /* ICCCM 4.1.4: synthetic UnmapNotify (send_event == True) signals explicit
             * transition to WithdrawnState and must always unmanage the client, even if
             * currently minimized or on another workspace. Non-synthetic UnmapNotify events
             * may originate from our own XUnmapWindow/XReparentWindow calls and consume
             * ignore_unmap instead. */
            if (!ev->xunmap.send_event) {
                if (ev->xunmap.event != c->win &&
                    ev->xunmap.event != c->plate &&
                    ev->xunmap.event != st->root) {
                    return;
                }
                if (c->ignore_unmap > 0) {
                    c->ignore_unmap--;
                    return;
                }
                if (c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop ||
                    (!c->is_sticky && c->workspace != st->cfg.current_workspace)) {
                    return;
                }
            }
        } else if (ev->type == DestroyNotify && w != c->win) {
            return;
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


static void handle_expose(WmState *st, XEvent *ev) {
    if (st->alttab.is_visible && ev->xexpose.window == st->alttab.win) {
        alttab_render(st->dpy, &st->alttab);
        return;
    }
    if (st->desktop_menu.is_visible && ev->xexpose.window == st->desktop_menu.win) {
        menu_render(st->dpy, &st->desktop_menu);
        return;
    }
    if (ev->xexpose.count == 0) {
        Client *c = client_find_by_any(st->clients, ev->xexpose.window);
        if (c && c->frame != None && ev->xexpose.window != c->win) {
            frame_render(st, c);
        }
    }
}


static int find_primary_monitor_idx(const Monitor *mons, int count) {
    if (!mons || count <= 0) return 0;
    for (int i = 0; i < count; i++) {
        if (mons[i].primary) return i;
    }
    return 0;
}

static void remap_bsp_trees_by_crtc(WmState *st,
                                    const Monitor *old_mons, int old_count,
                                    const Monitor *new_mons, int new_count) {
    if (!st || old_count <= 0 || new_count <= 0) return;
    int map[MAX_MONITORS];
    int changed = 0;
    for (int o = 0; o < old_count && o < MAX_MONITORS; o++) {
        map[o] = -1;
        if (old_mons[o].crtc_id == 0) continue;
        for (int n = 0; n < new_count && n < MAX_MONITORS; n++) {
            if (new_mons[n].crtc_id == old_mons[o].crtc_id) {
                map[o] = n;
                if (n != o) changed = 1;
                break;
            }
        }
    }
    if (!changed) return;

    BspTree saved[MAX_MONITORS][MAX_WORKSPACE_COUNT];
    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            saved[m][ws] = st->bsp_trees[m][ws];
            bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
        }
    }
    int primary = find_primary_monitor_idx(new_mons, new_count);
    for (int o = 0; o < MAX_MONITORS; o++) {
        int dst = (o < old_count && map[o] >= 0) ? map[o] : -1;
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            if (saved[o][ws].root == NULL) continue;
            if (dst >= 0 && dst < MAX_MONITORS && st->bsp_trees[dst][ws].root == NULL) {
                st->bsp_trees[dst][ws] = saved[o][ws];
            } else {
                /* Merge orphaned tree leaves into primary monitor tree. */
                while (saved[o][ws].root != NULL) {
                    Window w = None;
                    if (bsp_tree_compute_rects(&saved[o][ws], (BspRect){0, 0, 100, 100}, &w, NULL, 1) != 1 || w == None) {
                        break;
                    }
                    bsp_tree_remove(&saved[o][ws], w);
                    bsp_tree_remove(&st->bsp_trees[primary][ws], w);
                    bsp_tree_insert(&st->bsp_trees[primary][ws], w, None, BSP_PRESEL_NONE, 0.5);
                }
                bsp_tree_free(&saved[o][ws]);
            }
        }
    }
}

static void handle_randr_event(WmState *st, XEvent *ev) {
    XRRUpdateConfiguration(ev);
    Monitor old_mons[MAX_MONITORS];
    int old_count = (st->monitor_count < MAX_MONITORS) ? st->monitor_count : MAX_MONITORS;
    if (old_count > 0) {
        for (int i = 0; i < old_count; i++) old_mons[i] = st->monitors[i];
    }

    st->total_screen_w = DisplayWidth(st->dpy, st->screen);
    st->total_screen_h = DisplayHeight(st->dpy, st->screen);
    st->monitor_count = monitors_query_xrandr(st->dpy, st->root, st->monitors, MAX_MONITORS);

    remap_bsp_trees_by_crtc(st, old_mons, old_count, st->monitors, st->monitor_count);

    int prim = find_primary_monitor_idx(st->monitors, st->monitor_count);
    if (st->monitor_count > 0) {
        st->cfg.mon_x = st->monitors[prim].x;
        st->cfg.mon_y = st->monitors[prim].y;
        st->cfg.screen_width = st->monitors[prim].width > 0 ? st->monitors[prim].width : st->total_screen_w;
        st->cfg.screen_height = st->monitors[prim].height > 0 ? st->monitors[prim].height : st->total_screen_h;
    }

    wm_refresh_struts_and_workarea(st);
    wm_migrate_disconnected_monitors(st);
    if (st->desktop_menu.is_visible) {
        wm_dismiss_desktop_menu(st);
    }
    wm_reflow_all(st);
    wm_restack_layers(st);
    {
        char payload[64];
        snprintf(payload, sizeof(payload), "{\"count\":%d}", st->monitor_count);
        ipc_broadcast_event(st, IPC_EV_MONITOR, "monitor", payload);
    }
}

void wm_handle_event(WmState *st, XEvent *ev) {
    if (!st || !ev) return;
    if (st->close_prompt.is_visible &&
        (ev->type != KeyPress || (!st->alttab.is_visible && !st->desktop_menu.is_visible)) &&
        prompt_handle_event(st->dpy, &st->close_prompt, ev)) {
        return;
    }
    switch (ev->type) {
        case KeyPress:         ev_handle_key_press(st, ev); break;
        case KeyRelease:       ev_handle_key_release(st, ev); break;
        case MapRequest:       handle_map_request(st, ev); break;
        case ConfigureRequest: handle_configure_request(st, ev); break;
        case DestroyNotify:
        case UnmapNotify:      handle_unmap_or_destroy(st, ev); break;
        case PropertyNotify:   ev_handle_property_notify(st, ev); break;
        case ButtonPress:      ev_handle_button_press(st, ev); break;
        case LeaveNotify:      ev_handle_leave_notify(st, ev); break;
        case EnterNotify:      ev_handle_enter_notify(st, ev); break;
        case MotionNotify:     ev_handle_motion_notify(st, ev); break;
        case ButtonRelease:    ev_handle_button_release(st, ev); break;
        case ColormapNotify:   wm_colormap_handle_notify(st, &ev->xcolormap); break;
        case Expose:           handle_expose(st, ev); break;
        case ClientMessage:    ev_handle_client_message(st, ev); break;
        case MappingNotify:
            XRefreshKeyboardMapping(&ev->xmapping);
            if (ev->xmapping.request == MappingKeyboard ||
                ev->xmapping.request == MappingModifier) {
                XUngrabKey(st->dpy, AnyKey, AnyModifier, st->root);
                shortcuts_grab_keys(st->dpy, st->root, &st->sc);
                if (st->alttab_enabled) {
                    wm_grab_alttab_keys(st, 1);
                }
            }
            break;
        case FocusIn: {
            XFocusChangeEvent *fe = &ev->xfocus;
            if (fe->mode == NotifyGrab || fe->mode == NotifyUngrab ||
                fe->mode == NotifyWhileGrabbed) break;
            if (fe->detail == NotifyPointer || fe->detail == NotifyInferior) break;
            Client *c = client_find_by_any(st->clients, fe->window);
            if (c && !client_is_hidden(c) &&
                !st->alttab.is_visible && !st->desktop_menu.is_visible) {
                Client *modal = ewmh_find_active_modal_descendant(st->clients, c, st->cfg.current_workspace);
                if (modal) c = modal;
                if (!c->is_focused) {
                    Window cur_focus = None;
                    int revert_to = 0;
                    XGetInputFocus(st->dpy, &cur_focus, &revert_to);
                    if (cur_focus == c->win) {
                        wm_sync_focus_state(st, c);
                    }
                }
            }
            break;
        }
        case FocusOut:
            break;
        case ReparentNotify: {
            XReparentEvent *re = &ev->xreparent;
            if (re->send_event) break;
            Client *c = client_find(st->clients, re->window);
            if (c && re->parent != st->root && re->parent != c->plate) {
                Window qroot = None, qparent = None, *qkids = NULL;
                unsigned int nqkids = 0;
                int still_foreign = 1;
                if (XQueryTree(st->dpy, c->win, &qroot, &qparent, &qkids, &nqkids)) {
                    if (qkids) XFree(qkids);
                    if (qparent == st->root || qparent == c->plate) {
                        still_foreign = 0;
                    }
                }
                if (still_foreign) {
                    wm_client_teardown_foreign(st, c->win);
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
                }
            }
            break;
        }
        case SelectionClear:
            if (st->wm_sn_atom != None &&
                ev->xselectionclear.selection == st->wm_sn_atom &&
                ev->xselectionclear.window == st->wm_check_win) {
                st->should_quit = 1;
            }
            break;
        case GenericEvent:
            xi2_handle_event(st->dpy, &st->xi2, ev);
            break;
        default:
            if (st->has_xrandr &&
                (ev->type == st->rr_event_base + RRScreenChangeNotify ||
                 ev->type == st->rr_event_base + RRNotify)) {
                handle_randr_event(st, ev);
            } else if (st->has_xsync && ev->type == st->xsync_event_base + XSyncAlarmNotify) {
                wm_sync_handle_alarm(st, ev);
            }
            break;
    }
}
