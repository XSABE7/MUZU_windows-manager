// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
#include "wm.h"

void client_add(Client **head, Window win, ClientMode mode) {
    Client *c = calloc(1, sizeof(Client));
    if (!c) return;
    c->win = win;
    c->x = 0;
    c->y = 0;
    c->width = 100;
    c->height = 100;
    c->mode = mode;
    c->snap_state = SNAP_NONE;
    c->is_csd = 0;
    c->is_splash = 0;
    c->is_minimized = 0;
    c->is_maximized = 0;
    c->is_fullscreen = 0;
    c->saved_x = 0;
    c->saved_y = 0;
    c->saved_width = 100;
    c->saved_height = 100;
    c->saved_mode = mode;
    c->saved_fs_x = 0;
    c->saved_fs_y = 0;
    c->saved_fs_w = 100;
    c->saved_fs_h = 100;
    c->saved_fs_mode = CLIENT_FLOATING;
    c->saved_fs_snap = SNAP_NONE;
    c->saved_fs_maximized = 0;
    c->title[0] = '\0';
    c->icon_data = NULL;
    c->icon_w = c->icon_h = 0;
    c->mwm_funcs = 0x1FU;
    c->is_focused = 0;
    c->can_fullscreen = 1;
    c->can_resize = 1;
    c->workspace = 0;
    c->ws_hidden = 0;
    c->is_above = 0;
    c->is_below = 0;
    c->is_sticky = 0;
    c->demands_attention = 0;
    c->is_urgent = 0;
    c->skip_taskbar = 0;
    c->skip_pager = 0;
    c->is_modal = 0;
    c->has_user_time = 0;
    c->user_time = CurrentTime;
    c->user_time_win = None;
    c->ignore_unmap = 0;
    c->transient_for = None;
    c->client_leader = None;
    c->is_group_transient = 0;

    int used_slots[16] = {0};
    for (Client *curr = *head; curr; curr = curr->next) {
        if (curr->slot >= 1 && curr->slot <= 10) {
            used_slots[curr->slot] = 1;
        }
    }
    c->slot = 1;
    for (int s = 1; s <= 10; s++) {
        if (!used_slots[s]) {
            c->slot = s;
            break;
        }
    }

    c->next = *head;
    *head = c;
}

void client_remove(Client **head, Window win) {
    if (win == None) return;
    Client **curr = head;
    while (*curr) {
        if ((*curr)->win == win) {
            Client *to_free = *curr;
            *curr = (*curr)->next;
            free(to_free->icon_data);
            to_free->icon_data = NULL;
            to_free->icon_w = to_free->icon_h = 0;
            free(to_free);
            return;
        }
        curr = &(*curr)->next;
    }
}

Client *client_find(Client *head, Window win) {
    if (win == None) return NULL;
    for (Client *curr = head; curr; curr = curr->next) {
        if (curr->win == win) return curr;
    }
    return NULL;
}

Client *client_find_by_any(Client *head, Window win) {
    if (win == None) return NULL;
    for (Client *curr = head; curr; curr = curr->next) {
        if (curr->win == win || curr->frame == win || curr->plate == win ||
            curr->title_win == win || curr->label == win || curr->icon == win ||
            curr->btn_desk == win || curr->btn_shade == win || curr->btn_iconify == win ||
            curr->btn_max == win || curr->btn_close == win ||
            curr->title_sep == win || curr->cb_top == win || curr->cb_bottom == win ||
            curr->cb_left == win || curr->cb_right == win ||
            curr->handle == win || curr->left_grip == win || curr->right_grip == win) {
            return curr;
        }
    }
    return NULL;
}

Client *client_find_by_slot(Client *head, int slot) {
    if (slot <= 0) return NULL;
    for (Client *curr = head; curr; curr = curr->next) {
        if (curr->slot == slot) return curr;
    }
    int idx = 1;
    for (Client *curr = head; curr; curr = curr->next, idx++) {
        if (idx == slot) return curr;
    }
    return NULL;
}

Client *client_pick_mru_focus(Client *head, int current_ws, const Client *exclude) {
    Client *best = NULL;
    for (Client *curr = head; curr; curr = curr->next) {
        if (curr == exclude || client_is_hidden(curr)) continue;
        if (!curr->is_sticky && curr->workspace != current_ws) continue;
        if (!best || curr->focus_seq > best->focus_seq) {
            best = curr;
        }
    }
    return best;
}

int client_count_tiled(Client *head) {
    int count = 0;
    for (Client *curr = head; curr; curr = curr->next) {
        if (curr->mode == CLIENT_TILED && !curr->is_minimized && !curr->is_fullscreen) count++;
    }
    return count;
}

int wm_clamp_monitor_index(int mon_idx, int max_monitors) {
    if (max_monitors <= 0) return 0;
    if (mon_idx < 0) return 0;
    if (mon_idx >= max_monitors) return max_monitors - 1;
    return mon_idx;
}

void wm_layout_workarea_bounds(const LayoutConfig *cfg,
                               int *out_x, int *out_y, int *out_w, int *out_h) {
    if (!cfg) {
        if (out_x) *out_x = 0;
        if (out_y) *out_y = 0;
        if (out_w) *out_w = 0;
        if (out_h) *out_h = 0;
        return;
    }
    int w = cfg->screen_width - cfg->left_inset - cfg->right_inset;
    int h = cfg->screen_height - cfg->top_inset - cfg->bottom_inset;
    if (w < 34) w = 34;
    if (h < 34) h = 34;
    if (out_x) *out_x = cfg->mon_x + cfg->left_inset;
    if (out_y) *out_y = cfg->mon_y + cfg->top_inset;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

int wm_find_readable_path(const char *const *candidates, size_t count, char *out, size_t out_len) {
    if (!candidates || !out || out_len == 0) return 0;
    out[0] = '\0';
    for (size_t i = 0; i < count; i++) {
        if (candidates[i] && candidates[i][0] != '\0' && access(candidates[i], R_OK) == 0) {
            snprintf(out, out_len, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

int wm_wait_x11_or_signal(int x11_fd, int sig_fd) {
    struct pollfd pfds[2];
    nfds_t nfds = 1;
    pfds[0].fd = x11_fd;
    pfds[0].events = POLLIN;
    pfds[0].revents = 0;
    if (sig_fd >= 0) {
        pfds[1].fd = sig_fd;
        pfds[1].events = POLLIN;
        pfds[1].revents = 0;
        nfds = 2;
    }

    int pr = poll(pfds, nfds, -1);
    if (pr < 0) {
        return (errno == EINTR) ? 1 : -1;
    }
    if (nfds == 2 && (pfds[1].revents & POLLIN)) {
        return 1;
    }
    if (pfds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
        return -1;
    }
    return 0;
}

int wm_drag_commit_with_dir(DragState *drag, Client *c, int is_resize, int resize_dir,
                            int start_x, int start_y, int grab_status) {
    if (!drag || !c || grab_status != GrabSuccess) return 0;
    drag->client = c;
    drag->is_resize = is_resize ? 1 : 0;
    drag->resize_dir = resize_dir;
    drag->start_x = start_x;
    drag->start_y = start_y;
    drag->last_x = start_x;
    drag->last_y = start_y;
    drag->orig_x = c->x;
    drag->orig_y = c->y;
    drag->orig_w = c->width;
    drag->orig_h = c->height;
    drag->orig_mon_idx = -1;
    drag->fence_h_dir = -1;
    drag->fence_v_dir = -1;
    drag->drop_target_win = None;
    drag->drop_presel = 0;
    return 1;
}

/* Port of xfwm4/src/events.c edgeGetPart() using cross-multiplication
 * to avoid integer division truncation on non-corner sides. */
int wm_resolve_resize_dir(int x, int y, int w, int h, int px, int py) {
    if (w <= 0 || h <= 0) return WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
    int lx = px - x;
    int ly = py - y;
    int x_corner = (w / 3 > 50) ? (w / 3) : 50;
    int y_corner = (h / 3 > 50) ? (h / 3) : 50;
    int x_dist = w / 2 - abs(w / 2 - lx);
    int y_dist = h / 2 - abs(h / 2 - ly);

    if (x_dist < x_corner && y_dist < y_corner) {
        if (lx < w / 2) {
            return (ly < h / 2) ? WM_MOVERESIZE_SIZE_TOPLEFT : WM_MOVERESIZE_SIZE_BOTTOMLEFT;
        }
        return (ly < h / 2) ? WM_MOVERESIZE_SIZE_TOPRIGHT : WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
    }
    if ((long)x_dist * (long)y_corner < (long)y_dist * (long)x_corner) {
        return (lx < w / 2) ? WM_MOVERESIZE_SIZE_LEFT : WM_MOVERESIZE_SIZE_RIGHT;
    }
    return (ly < h / 2) ? WM_MOVERESIZE_SIZE_TOP : WM_MOVERESIZE_SIZE_BOTTOM;
}

static long snap_dim_to_inc(long dim, int base, int inc, long min_d, long max_d) {
    if (dim < min_d) dim = min_d;
    if (dim > max_d) dim = max_d;
    if (inc > 1) {
        long rel = dim - (long)base;
        if (rel >= 0) {
            long snapped = (long)base + (rel / (long)inc) * (long)inc;
            if (snapped >= min_d && snapped <= max_d) {
                dim = snapped;
            }
        }
    }
    return dim;
}

void wm_apply_aspect_ratio(int *w, int *h, const SizeLimits *limits, int dir) {
    if (!w || !h || !limits || !limits->has_aspect) return;
    int min_ok = (limits->min_aspect_num > 0 && limits->min_aspect_den > 0 &&
                  limits->min_aspect_num <= 16384 && limits->min_aspect_den <= 16384);
    int max_ok = (limits->max_aspect_num > 0 && limits->max_aspect_den > 0 &&
                  limits->max_aspect_num <= 16384 && limits->max_aspect_den <= 16384);
    if (!min_ok && !max_ok) return;

    long long base_w = (limits->base_w >= 0) ? (long long)limits->base_w : 0LL;
    long long base_h = (limits->base_h >= 0) ? (long long)limits->base_h : 0LL;
    long long cw = (long long)(*w) - base_w;
    long long ch = (long long)(*h) - base_h;
    if (cw <= 0 || ch <= 0) return;

    int prefer_height_driver = (dir == WM_MOVERESIZE_SIZE_TOP || dir == WM_MOVERESIZE_SIZE_BOTTOM);

    if (min_ok && cw * (long long)limits->min_aspect_den <
                  ch * (long long)limits->min_aspect_num) {
        if (prefer_height_driver) {
            cw = (ch * (long long)limits->min_aspect_num +
                  (long long)limits->min_aspect_den / 2) / (long long)limits->min_aspect_den;
        } else {
            ch = (cw * (long long)limits->min_aspect_den +
                  (long long)limits->min_aspect_num / 2) / (long long)limits->min_aspect_num;
        }
    } else if (max_ok && cw * (long long)limits->max_aspect_den >
                         ch * (long long)limits->max_aspect_num) {
        if (prefer_height_driver) {
            cw = (ch * (long long)limits->max_aspect_num +
                  (long long)limits->max_aspect_den / 2) / (long long)limits->max_aspect_den;
        } else {
            ch = (cw * (long long)limits->max_aspect_den +
                  (long long)limits->max_aspect_num / 2) / (long long)limits->max_aspect_num;
        }
    }

    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;
    long long new_w = cw + base_w;
    long long new_h = ch + base_h;
    if (new_w > 16384LL) new_w = 16384LL;
    if (new_h > 16384LL) new_h = 16384LL;
    *w = (int)new_w;
    *h = (int)new_h;
}

void wm_compute_resize_rect_clamped(int orig_x, int orig_y, int orig_w, int orig_h,
                                    int dx, int dy, int dir, const SizeLimits *limits,
                                    int *out_x, int *out_y, int *out_w, int *out_h) {
    int nx = orig_x;
    int ny = orig_y;
    int nw = orig_w;
    int nh = orig_h;

    int resizes_left = (dir == WM_MOVERESIZE_SIZE_TOPLEFT ||
                        dir == WM_MOVERESIZE_SIZE_BOTTOMLEFT ||
                        dir == WM_MOVERESIZE_SIZE_LEFT);
    int resizes_right = (dir == WM_MOVERESIZE_SIZE_TOPRIGHT ||
                         dir == WM_MOVERESIZE_SIZE_RIGHT ||
                         dir == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    int resizes_top = (dir == WM_MOVERESIZE_SIZE_TOPLEFT ||
                       dir == WM_MOVERESIZE_SIZE_TOP ||
                       dir == WM_MOVERESIZE_SIZE_TOPRIGHT);
    int resizes_bottom = (dir == WM_MOVERESIZE_SIZE_BOTTOMRIGHT ||
                          dir == WM_MOVERESIZE_SIZE_BOTTOM ||
                          dir == WM_MOVERESIZE_SIZE_BOTTOMLEFT);

    long min_w = (limits && limits->min_w > 0) ? (long)limits->min_w : 100L;
    long min_h = (limits && limits->min_h > 0) ? (long)limits->min_h : 60L;
    long max_w = (limits && limits->max_w > 0) ? (long)limits->max_w : 16384L;
    long max_h = (limits && limits->max_h > 0) ? (long)limits->max_h : 16384L;
    if (max_w < min_w) min_w = max_w;
    if (max_h < min_h) min_h = max_h;
    int base_w = (limits && limits->base_w >= 0) ? limits->base_w : 0;
    int base_h = (limits && limits->base_h >= 0) ? limits->base_h : 0;
    int inc_w = (limits && limits->inc_w > 1) ? limits->inc_w : 1;
    int inc_h = (limits && limits->inc_h > 1) ? limits->inc_h : 1;

    if (resizes_left) {
        long right = (long)orig_x + (long)orig_w;
        long cand_w = snap_dim_to_inc(right - ((long)orig_x + (long)dx), base_w, inc_w, min_w, max_w);
        nx = (int)(right - cand_w);
        nw = (int)cand_w;
    } else if (resizes_right) {
        nw = (int)snap_dim_to_inc((long)orig_w + (long)dx, base_w, inc_w, min_w, max_w);
    }

    if (resizes_top) {
        long bottom = (long)orig_y + (long)orig_h;
        long cand_h = snap_dim_to_inc(bottom - ((long)orig_y + (long)dy), base_h, inc_h, min_h, max_h);
        ny = (int)(bottom - cand_h);
        nh = (int)cand_h;
    } else if (resizes_bottom) {
        nh = (int)snap_dim_to_inc((long)orig_h + (long)dy, base_h, inc_h, min_h, max_h);
    }

    if (limits && limits->has_aspect) {
        int aw = nw, ah = nh;
        wm_apply_aspect_ratio(&aw, &ah, limits, dir);
        aw = (int)snap_dim_to_inc((long)aw, base_w, inc_w, min_w, max_w);
        ah = (int)snap_dim_to_inc((long)ah, base_h, inc_h, min_h, max_h);
        if (resizes_left) {
            nx = (int)((long)orig_x + (long)orig_w - (long)aw);
        }
        if (resizes_top) {
            ny = (int)((long)orig_y + (long)orig_h - (long)ah);
        }
        nw = aw;
        nh = ah;
    }

    if (out_x) *out_x = nx;
    if (out_y) *out_y = ny;
    if (out_w) *out_w = nw;
    if (out_h) *out_h = nh;
}

void wm_compute_resize_rect_in_bounds(int orig_x, int orig_y, int orig_w, int orig_h,
                                      int dx, int dy, int dir, const SizeLimits *limits,
                                      int work_x, int work_y, int work_w, int work_h,
                                      int *out_x, int *out_y, int *out_w, int *out_h) {
    SizeLimits eff = {
        .min_w = 100,
        .min_h = 100,
        .max_w = 16384,
        .max_h = 16384,
        .base_w = 0,
        .base_h = 0,
        .inc_w = 1,
        .inc_h = 1
    };
    if (limits) eff = *limits;
    if (eff.min_w < 1) eff.min_w = 1;
    if (eff.min_h < 1) eff.min_h = 1;

    if (work_w > 0 && work_h > 0) {
        long work_left = (long)work_x;
        long work_top = (long)work_y;
        long work_right = work_left + (long)work_w;
        long work_bottom = work_top + (long)work_h;

        int resizes_left = (dir == WM_MOVERESIZE_SIZE_TOPLEFT ||
                            dir == WM_MOVERESIZE_SIZE_BOTTOMLEFT ||
                            dir == WM_MOVERESIZE_SIZE_LEFT);
        int resizes_right = (dir == WM_MOVERESIZE_SIZE_TOPRIGHT ||
                             dir == WM_MOVERESIZE_SIZE_RIGHT ||
                             dir == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
        int resizes_top = (dir == WM_MOVERESIZE_SIZE_TOPLEFT ||
                           dir == WM_MOVERESIZE_SIZE_TOP ||
                           dir == WM_MOVERESIZE_SIZE_TOPRIGHT);
        int resizes_bottom = (dir == WM_MOVERESIZE_SIZE_BOTTOMRIGHT ||
                              dir == WM_MOVERESIZE_SIZE_BOTTOM ||
                              dir == WM_MOVERESIZE_SIZE_BOTTOMLEFT);

        if (resizes_left) {
            long max_edge_w = ((long)orig_x + (long)orig_w) - work_left;
            if (max_edge_w < eff.min_w) max_edge_w = eff.min_w;
            if (max_edge_w < eff.max_w) eff.max_w = (int)max_edge_w;
        } else if (resizes_right) {
            long max_edge_w = work_right - (long)orig_x;
            if (max_edge_w < eff.min_w) max_edge_w = eff.min_w;
            if (max_edge_w < eff.max_w) eff.max_w = (int)max_edge_w;
        }

        if (resizes_top) {
            long max_edge_h = ((long)orig_y + (long)orig_h) - work_top;
            if (max_edge_h < eff.min_h) max_edge_h = eff.min_h;
            if (max_edge_h < eff.max_h) eff.max_h = (int)max_edge_h;
        } else if (resizes_bottom) {
            long max_edge_h = work_bottom - (long)orig_y;
            if (max_edge_h < eff.min_h) max_edge_h = eff.min_h;
            if (max_edge_h < eff.max_h) eff.max_h = (int)max_edge_h;
        }
    }

    wm_compute_resize_rect_clamped(orig_x, orig_y, orig_w, orig_h, dx, dy, dir,
                                   &eff, out_x, out_y, out_w, out_h);
}

void wm_compute_resize_rect(int orig_x, int orig_y, int orig_w, int orig_h,
                            int dx, int dy, int dir, int min_w, int min_h,
                            int *out_x, int *out_y, int *out_w, int *out_h) {
    if (min_w < 1) min_w = 1;
    if (min_h < 1) min_h = 1;
    SizeLimits lim = {
        .min_w = min_w,
        .min_h = min_h,
        .max_w = 16384,
        .max_h = 16384,
        .base_w = 0,
        .base_h = 0,
        .inc_w = 1,
        .inc_h = 1
    };
    wm_compute_resize_rect_clamped(orig_x, orig_y, orig_w, orig_h, dx, dy, dir,
                                   &lim, out_x, out_y, out_w, out_h);
}

int wm_drag_prepare_resize(Client *c) {
    if (!c) return 0;
    int changed = 0;
    if (c->is_maximized) {
        c->is_maximized = 0;
        changed = 1;
    }
    if (c->mode == CLIENT_TILED || c->snap_state != SNAP_NONE) {
        c->mode = CLIENT_FLOATING;
        c->snap_state = SNAP_NONE;
        changed = 1;
    }
    return changed;
}

int wm_drag_should_cancel(const DragState *drag, const Client *c) {
    return (drag && c && drag->client == c) ? 1 : 0;
}

void wm_drag_reset(DragState *drag) {
    if (!drag) return;
    drag->client = NULL;
    drag->is_resize = 0;
    drag->orig_mon_idx = -1;
    drag->fence_h_dir = -1;
    drag->fence_v_dir = -1;
    drag->drop_target_win = None;
    drag->drop_presel = 0;
}

int wm_should_focus_on_enter(int ffm_enabled, int enter_mode, int enter_detail,
                             int has_drag, int menu_visible, int alttab_visible,
                             const Client *c, int current_ws) {
    if (!ffm_enabled) return 0;
    if (enter_mode != NotifyNormal || enter_detail == NotifyInferior) return 0;
    if (has_drag || menu_visible || alttab_visible) return 0;
    if (!c || c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) return 0;
    if ((!c->is_sticky && c->workspace != current_ws) || c->is_focused) return 0;
    return 1;
}
