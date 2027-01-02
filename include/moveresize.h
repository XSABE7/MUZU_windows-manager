// this for MUZU made in 2026-12-22 by peachyx86SABE7
// Direct Xlib port of window move logic from xfwm4/src/moveresize.c

#ifndef MUZU_MOVERESIZE_H
#define MUZU_MOVERESIZE_H

#include <X11/Xlib.h>
#include "wm_state.h"

#define EDGE_RESISTANCE_PX 10

typedef struct {
    int x, y, w, h;
} ResistRect;

static inline int muzu_mr_clamp_coord(long v) {
    if (v < -32768L) return -32768;
    if (v > 32768L) return 32768;
    return (int)v;
}

static inline long muzu_mr_snap_dim(long dim, long base, long inc, long min_d, long max_d) {
    if (dim < min_d) dim = min_d;
    if (dim > max_d) dim = max_d;
    if (inc > 1L) {
        long rel = dim - base;
        if (rel >= 0L) {
            long snapped = base + (rel / inc) * inc;
            if (snapped >= min_d && snapped <= max_d) {
                dim = snapped;
            }
        }
    }
    return dim;
}

static inline void muzu_mr_try_snap_axis(long cur, long cand, long thr,
                                         long *best_dist, long *best_pos) {
    long diff = cand - cur;
    long dist = (diff >= 0L) ? diff : -diff;
    if (dist <= thr && dist < *best_dist) {
        *best_dist = dist;
        *best_pos = cand;
    }
}

static inline void muzu_apply_edge_resistance(int nx, int ny, int nw, int nh,
                                              ResistRect workarea,
                                              const ResistRect *others,
                                              int other_count,
                                              int threshold,
                                              int *out_x, int *out_y) {
    if (out_x) *out_x = nx;
    if (out_y) *out_y = ny;
    if (threshold <= 0 || nw <= 0 || nh <= 0) return;

    long rx = (long)nx;
    long ry = (long)ny;
    long rw = (long)nw;
    long rh = (long)nh;
    long rr = rx + rw;
    long rb = ry + rh;
    long thr = (long)threshold;

    long best_dx = thr + 1L;
    long best_dy = thr + 1L;
    long snap_x = rx;
    long snap_y = ry;

    if (workarea.w > 0 && workarea.h > 0) {
        long wl = (long)workarea.x;
        long wt = (long)workarea.y;
        long wr = wl + (long)workarea.w;
        long wb = wt + (long)workarea.h;
        muzu_mr_try_snap_axis(rx, wl, thr, &best_dx, &snap_x);
        muzu_mr_try_snap_axis(rx, wr - rw, thr, &best_dx, &snap_x);
        muzu_mr_try_snap_axis(ry, wt, thr, &best_dy, &snap_y);
        muzu_mr_try_snap_axis(ry, wb - rh, thr, &best_dy, &snap_y);
    }

    if (others && other_count > 0) {
        for (int i = 0; i < other_count; i++) {
            if (others[i].w <= 0 || others[i].h <= 0) continue;
            long ol = (long)others[i].x;
            long ot = (long)others[i].y;
            long or_ = ol + (long)others[i].w;
            long ob = ot + (long)others[i].h;
            int y_near = (rb >= ot - thr && ry <= ob + thr);
            int x_near = (rr >= ol - thr && rx <= or_ + thr);
            if (y_near) {
                muzu_mr_try_snap_axis(rx, or_, thr, &best_dx, &snap_x);
                muzu_mr_try_snap_axis(rx, ol - rw, thr, &best_dx, &snap_x);
            }
            if (x_near) {
                muzu_mr_try_snap_axis(ry, ob, thr, &best_dy, &snap_y);
                muzu_mr_try_snap_axis(ry, ot - rh, thr, &best_dy, &snap_y);
            }
        }
    }

    if (out_x) *out_x = muzu_mr_clamp_coord(snap_x);
    if (out_y) *out_y = muzu_mr_clamp_coord(snap_y);
}

static inline void muzu_size_limits_add_frame(SizeLimits *lim, int fl, int fr, int ft, int fb) {
    if (!lim) return;
    int fw_extra = fl + fr;
    int fh_extra = ft + fb;
    if (lim->min_w < 1000000) lim->min_w += fw_extra;
    if (lim->max_w > 0 && lim->max_w < 1000000) lim->max_w += fw_extra;
    if ((lim->base_w > 0 || lim->has_aspect) && lim->base_w < 1000000) lim->base_w += fw_extra;
    if (lim->min_h < 1000000) lim->min_h += fh_extra;
    if (lim->max_h > 0 && lim->max_h < 1000000) lim->max_h += fh_extra;
    if ((lim->base_h > 0 || lim->has_aspect) && lim->base_h < 1000000) lim->base_h += fh_extra;
}

static inline void muzu_kbd_resize_step(int *locked_dx, int *locked_dy,
                                        int arrow_dx, int arrow_dy, int step,
                                        int *x, int *y, int *w, int *h,
                                        const SizeLimits *lim) {
    if (!locked_dx || !locked_dy || !x || !y || !w || !h || step <= 0) return;

    if (arrow_dx != 0 && *locked_dx == 0) {
        *locked_dx = (arrow_dx > 0) ? 1 : -1;
    }
    if (arrow_dy != 0 && *locked_dy == 0) {
        *locked_dy = (arrow_dy > 0) ? 1 : -1;
    }

    long min_w = (lim && lim->min_w > 0) ? (long)lim->min_w : 100L;
    long min_h = (lim && lim->min_h > 0) ? (long)lim->min_h : 60L;
    long max_w = (lim && lim->max_w > 0) ? (long)lim->max_w : 16384L;
    long max_h = (lim && lim->max_h > 0) ? (long)lim->max_h : 16384L;
    if (max_w < min_w) min_w = max_w;
    if (max_h < min_h) min_h = max_h;
    long base_w = (lim && lim->base_w >= 0) ? (long)lim->base_w : 0L;
    long base_h = (lim && lim->base_h >= 0) ? (long)lim->base_h : 0L;
    long inc_w = (lim && lim->inc_w > 1) ? (long)lim->inc_w : 1L;
    long inc_h = (lim && lim->inc_h > 1) ? (long)lim->inc_h : 1L;

    if (arrow_dx != 0) {
        long eff_step = ((long)step >= inc_w) ? (((long)step / inc_w) * inc_w) : inc_w;
        long move_dx = (arrow_dx > 0) ? eff_step : -eff_step;
        if (*locked_dx > 0) {
            long nw = muzu_mr_snap_dim((long)(*w) + move_dx, base_w, inc_w, min_w, max_w);
            *w = (int)nw;
        } else if (*locked_dx < 0) {
            long right = (long)(*x) + (long)(*w);
            long nw = muzu_mr_snap_dim(right - ((long)(*x) + move_dx), base_w, inc_w, min_w, max_w);
            *x = muzu_mr_clamp_coord(right - nw);
            *w = (int)nw;
        }
    }

    if (arrow_dy != 0) {
        long eff_step = ((long)step >= inc_h) ? (((long)step / inc_h) * inc_h) : inc_h;
        long move_dy = (arrow_dy > 0) ? eff_step : -eff_step;
        if (*locked_dy > 0) {
            long nh = muzu_mr_snap_dim((long)(*h) + move_dy, base_h, inc_h, min_h, max_h);
            *h = (int)nh;
        } else if (*locked_dy < 0) {
            long bottom = (long)(*y) + (long)(*h);
            long nh = muzu_mr_snap_dim(bottom - ((long)(*y) + move_dy), base_h, inc_h, min_h, max_h);
            *y = muzu_mr_clamp_coord(bottom - nh);
            *h = (int)nh;
        }
    }
}

static inline int muzu_move_should_snap(const Client *c) {
    if (!c) return 0;
    return c->can_fullscreen ? 1 : 0;
}

int muzu_client_move(WmState *st, Client *c, XEvent *start_ev);
int muzu_client_move_keyboard(WmState *st, Client *c);
int muzu_client_resize_keyboard(WmState *st, Client *c);

#endif
