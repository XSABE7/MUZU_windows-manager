// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <X11/extensions/Xrandr.h>
#ifdef HAVE_XINERAMA
#include <X11/extensions/Xinerama.h>
#endif
#include "monitors.h"

int monitors_deduplicate(Monitor *mons, int count) {
    if (!mons || count <= 0) return 0;
    int out = 0;
    for (int i = 0; i < count; i++) {
        if (mons[i].width <= 0 || mons[i].height <= 0) continue;
        int dup_idx = -1;
        for (int j = 0; j < out; j++) {
            if (mons[j].x == mons[i].x && mons[j].y == mons[i].y &&
                mons[j].width == mons[i].width && mons[j].height == mons[i].height) {
                dup_idx = j;
                break;
            }
        }
        if (dup_idx >= 0) {
            if (mons[i].primary) mons[dup_idx].primary = 1;
        } else {
            mons[out++] = mons[i];
        }
    }
    return out;
}

int monitors_from_raw_rects(const MonitorRect *rects, int n, Monitor *out, int max_monitors) {
    if (!rects || n <= 0 || !out || max_monitors <= 0) return 0;

    Monitor stack_buf[64];
    Monitor *tmp = stack_buf;
    if (n > (int)(sizeof(stack_buf) / sizeof(stack_buf[0]))) {
        tmp = malloc((size_t)n * sizeof(Monitor));
        if (!tmp) return 0;
    }

    for (int i = 0; i < n; i++) {
        memset(&tmp[i], 0, sizeof(tmp[i]));
        tmp[i].x = rects[i].x;
        tmp[i].y = rects[i].y;
        tmp[i].width = rects[i].width;
        tmp[i].height = rects[i].height;
    }

    int count = monitors_deduplicate(tmp, n);
    if (count > max_monitors) count = max_monitors;
    if (count > 0) {
        memcpy(out, tmp, (size_t)count * sizeof(Monitor));
        int has_primary = 0;
        for (int i = 0; i < count; i++) {
            if (out[i].primary) {
                has_primary = 1;
                break;
            }
        }
        if (!has_primary) out[0].primary = 1;
    }

    if (tmp != stack_buf) free(tmp);
    return count;
}

int monitors_query_xrandr(Display *dpy, Window root, Monitor *out, int max_monitors) {
    if (!dpy || root == None || !out || max_monitors <= 0) return 0;

    int rr_ev = 0, rr_err = 0;
    int count = 0;

    if (XRRQueryExtension(dpy, &rr_ev, &rr_err)) {
        XRRScreenResources *res = XRRGetScreenResourcesCurrent(dpy, root);
        if (!res) res = XRRGetScreenResources(dpy, root);
        if (res) {
            RROutput primary_out = XRRGetOutputPrimary(dpy, root);
            RRCrtc primary_crtc = None;
            if (primary_out != None) {
                XRROutputInfo *oi = XRRGetOutputInfo(dpy, res, primary_out);
                if (oi) {
                    if (oi->connection == RR_Connected) {
                        primary_crtc = oi->crtc;
                    }
                    XRRFreeOutputInfo(oi);
                }
            }

            for (int i = 0; i < res->ncrtc && count < max_monitors; i++) {
                XRRCrtcInfo *ci = XRRGetCrtcInfo(dpy, res, res->crtcs[i]);
                if (!ci) continue;
                if (ci->mode != None && ci->width > 0 && ci->height > 0) {
                    Monitor m;
                    memset(&m, 0, sizeof(m));
                    m.x = ci->x;
                    m.y = ci->y;
                    m.width = (int)ci->width;
                    m.height = (int)ci->height;
                    m.primary = (res->crtcs[i] == primary_crtc) ? 1 : 0;
                    m.crtc_id = (unsigned long)res->crtcs[i];
                    out[count++] = m;
                }
                XRRFreeCrtcInfo(ci);
            }
            XRRFreeScreenResources(res);
            count = monitors_deduplicate(out, count);
        }
    }

#ifdef HAVE_XINERAMA
    if (count == 0 && XineramaIsActive(dpy)) {
        int xn = 0;
        XineramaScreenInfo *xsi = XineramaQueryScreens(dpy, &xn);
        if (xsi) {
            if (xn > 0) {
                MonitorRect stack_rects[MAX_MONITORS];
                MonitorRect *rects = stack_rects;
                if (xn > MAX_MONITORS) {
                    rects = malloc((size_t)xn * sizeof(MonitorRect));
                }
                if (rects) {
                    for (int i = 0; i < xn; i++) {
                        rects[i].x = xsi[i].x_org;
                        rects[i].y = xsi[i].y_org;
                        rects[i].width = xsi[i].width;
                        rects[i].height = xsi[i].height;
                    }
                    count = monitors_from_raw_rects(rects, xn, out, max_monitors);
                    if (rects != stack_rects) free(rects);
                }
            }
            XFree(xsi);
        }
    }
#endif

    if (count == 0) {
        int scr = DefaultScreen(dpy);
        memset(&out[0], 0, sizeof(Monitor));
        out[0].x = 0;
        out[0].y = 0;
        out[0].width = DisplayWidth(dpy, scr);
        out[0].height = DisplayHeight(dpy, scr);
        out[0].primary = 1;
        count = 1;
    }

    return count;
}

static int fallback_monitor_index(const Monitor *mons, int count) {
    for (int i = 0; i < count; i++) {
        if (mons[i].primary) return i;
    }
    return 0;
}

int monitor_find_for_point(const Monitor *mons, int count, int px, int py) {
    if (!mons || count <= 0) return 0;
    for (int i = 0; i < count; i++) {
        if (px >= mons[i].x && px < mons[i].x + mons[i].width &&
            py >= mons[i].y && py < mons[i].y + mons[i].height) {
            return i;
        }
    }
    return fallback_monitor_index(mons, count);
}

int monitor_find_for_rect(const Monitor *mons, int count, int rx, int ry, int rw, int rh) {
    if (!mons || count <= 0) return 0;
    if (rw <= 0) rw = 1;
    if (rh <= 0) rh = 1;

    int64_t best_area = -1;
    int best_idx = fallback_monitor_index(mons, count);
    int64_t rx2 = (int64_t)rx + (int64_t)rw;
    int64_t ry2 = (int64_t)ry + (int64_t)rh;

    for (int i = 0; i < count; i++) {
        int64_t mx1 = (int64_t)mons[i].x;
        int64_t my1 = (int64_t)mons[i].y;
        int64_t mx2 = mx1 + (int64_t)mons[i].width;
        int64_t my2 = my1 + (int64_t)mons[i].height;
        int64_t x1 = (int64_t)rx > mx1 ? (int64_t)rx : mx1;
        int64_t y1 = (int64_t)ry > my1 ? (int64_t)ry : my1;
        int64_t x2 = rx2 < mx2 ? rx2 : mx2;
        int64_t y2 = ry2 < my2 ? ry2 : my2;
        if (x2 > x1 && y2 > y1) {
            int64_t area = (x2 - x1) * (y2 - y1);
            if (area > best_area) {
                best_area = area;
                best_idx = i;
            }
        }
    }
    return best_idx;
}

int monitor_step_index(int current, int delta, int count) {
    if (count <= 1) return -1;
    if (current < 0 || current >= count) current = 0;
    int step = delta % count;
    return (current + step + count) % count;
}

void monitor_map_rect_relative(const Monitor *src, const Monitor *dst,
                               int x, int y, int w, int h,
                               int *out_x, int *out_y, int *out_w, int *out_h) {
    if (!src || !dst) {
        if (out_x) *out_x = x;
        if (out_y) *out_y = y;
        if (out_w) *out_w = w;
        if (out_h) *out_h = h;
        return;
    }

    int swx = src->x + src->left_inset;
    int swy = src->y + src->top_inset;

    int dwx = dst->x + dst->left_inset;
    int dwy = dst->y + dst->top_inset;
    int dww = dst->width - dst->left_inset - dst->right_inset;
    int dwh = dst->height - dst->top_inset - dst->bottom_inset;
    if (dww < 1) dww = 1;
    if (dwh < 1) dwh = 1;

    int rel_x = x - swx;
    int rel_y = y - swy;

    int nw = (w > 0) ? w : 1;
    int nh = (h > 0) ? h : 1;
    if (nw > dww) nw = dww;
    if (nh > dwh) nh = dwh;

    int nx = dwx + rel_x;
    int ny = dwy + rel_y;
    if (nx < dwx) nx = dwx;
    if (ny < dwy) ny = dwy;
    if (nx + nw > dwx + dww) nx = dwx + dww - nw;
    if (ny + nh > dwy + dwh) ny = dwy + dwh - nh;

    if (out_x) *out_x = nx;
    if (out_y) *out_y = ny;
    if (out_w) *out_w = nw;
    if (out_h) *out_h = nh;
}

static int ranges_overlap(int a1, int a2, int b1, int b2) {
    return (a1 <= b2) && (b1 <= a2);
}

void monitor_apply_struts(Monitor *mons, int count, const StrutList *struts, int total_w, int total_h) {
    if (!mons || count <= 0) return;

    for (int i = 0; i < count; i++) {
        mons[i].left_inset = 0;
        mons[i].right_inset = 0;
        mons[i].top_inset = 0;
        mons[i].bottom_inset = 0;
    }

    for (const StrutList *s = struts; s; s = s->next) {
        const StrutPartial *sp = &s->strut;
        for (int i = 0; i < count; i++) {
            int mx1 = mons[i].x;
            int mx2 = mons[i].x + mons[i].width - 1;
            int my1 = mons[i].y;
            int my2 = mons[i].y + mons[i].height - 1;

            if (sp->top > 0) {
                int has_partial = (sp->top_end_x > sp->top_start_x);
                int match = has_partial ? ranges_overlap(mx1, mx2, sp->top_start_x, sp->top_end_x)
                                        : (mons[i].y == 0);
                if (match && sp->top > mons[i].top_inset) {
                    int local_top = sp->top - mons[i].y;
                    if (local_top > mons[i].top_inset) mons[i].top_inset = local_top;
                }
            }
            if (sp->bottom > 0) {
                int has_partial = (sp->bottom_end_x > sp->bottom_start_x);
                int match = has_partial ? ranges_overlap(mx1, mx2, sp->bottom_start_x, sp->bottom_end_x)
                                        : (total_h <= 0 || mons[i].y + mons[i].height >= total_h);
                if (match) {
                    int dist_from_bottom = (total_h > 0) ? (total_h - (mons[i].y + mons[i].height)) : 0;
                    int local_bottom = sp->bottom - dist_from_bottom;
                    if (local_bottom > mons[i].bottom_inset) mons[i].bottom_inset = local_bottom;
                }
            }
            if (sp->left > 0) {
                int has_partial = (sp->left_end_y > sp->left_start_y);
                int match = has_partial ? ranges_overlap(my1, my2, sp->left_start_y, sp->left_end_y)
                                        : (mons[i].x == 0);
                if (match) {
                    int local_left = sp->left - mons[i].x;
                    if (local_left > mons[i].left_inset) mons[i].left_inset = local_left;
                }
            }
            if (sp->right > 0) {
                int has_partial = (sp->right_end_y > sp->right_start_y);
                int match = has_partial ? ranges_overlap(my1, my2, sp->right_start_y, sp->right_end_y)
                                        : (total_w <= 0 || mons[i].x + mons[i].width >= total_w);
                if (match) {
                    int dist_from_right = (total_w > 0) ? (total_w - (mons[i].x + mons[i].width)) : 0;
                    int local_right = sp->right - dist_from_right;
                    if (local_right > mons[i].right_inset) mons[i].right_inset = local_right;
                }
            }
        }
    }

    for (int i = 0; i < count; i++) {
        if (mons[i].left_inset < 0) mons[i].left_inset = 0;
        if (mons[i].right_inset < 0) mons[i].right_inset = 0;
        if (mons[i].top_inset < 0) mons[i].top_inset = 0;
        if (mons[i].bottom_inset < 0) mons[i].bottom_inset = 0;
        if (mons[i].left_inset + mons[i].right_inset > mons[i].width - 64 && mons[i].width > 64) {
            mons[i].left_inset = mons[i].width / 4;
            mons[i].right_inset = mons[i].width / 4;
        }
        if (mons[i].top_inset + mons[i].bottom_inset > mons[i].height - 64 && mons[i].height > 64) {
            mons[i].top_inset = mons[i].height / 4;
            mons[i].bottom_inset = mons[i].height / 4;
        }
    }
}

void monitor_to_layout_config(const Monitor *mon, int master_count, int current_workspace, LayoutConfig *out_cfg) {
    if (!mon || !out_cfg) return;
    out_cfg->mon_x = mon->x;
    out_cfg->mon_y = mon->y;
    out_cfg->screen_width = mon->width;
    out_cfg->screen_height = mon->height;
    out_cfg->left_inset = mon->left_inset;
    out_cfg->right_inset = mon->right_inset;
    out_cfg->top_inset = mon->top_inset;
    out_cfg->bottom_inset = mon->bottom_inset;
    out_cfg->master_count = master_count;
    out_cfg->current_workspace = current_workspace;
    out_cfg->border_width = 0;
}

void monitor_calculate_global_workarea(const Monitor *mons, int count, const StrutList *struts,
                                       int total_w, int total_h,
                                       int *out_x, int *out_y, int *out_w, int *out_h) {
    int wa_x = 0, wa_y = 0, wa_w = total_w, wa_h = total_h;
    if (mons && count == 1) {
        wa_x = mons[0].x + mons[0].left_inset;
        wa_y = mons[0].y + mons[0].top_inset;
        wa_w = mons[0].width - mons[0].left_inset - mons[0].right_inset;
        wa_h = mons[0].height - mons[0].top_inset - mons[0].bottom_inset;
    } else if (mons && count > 1) {
        int min_x = mons[0].x;
        int min_y = mons[0].y;
        int max_x = mons[0].x + mons[0].width;
        int max_y = mons[0].y + mons[0].height;
        for (int i = 1; i < count; i++) {
            if (mons[i].x < min_x) min_x = mons[i].x;
            if (mons[i].y < min_y) min_y = mons[i].y;
            if (mons[i].x + mons[i].width > max_x) max_x = mons[i].x + mons[i].width;
            if (mons[i].y + mons[i].height > max_y) max_y = mons[i].y + mons[i].height;
        }
        int bw = max_x - min_x;
        int bh = max_y - min_y;
        int l = 0, r = 0, t = 0, b = 0;
        strut_calculate_insets(struts, bw, bh, &l, &r, &t, &b);
        wa_x = min_x + l;
        wa_y = min_y + t;
        wa_w = bw - l - r;
        wa_h = bh - t - b;
    } else {
        int l = 0, r = 0, t = 0, b = 0;
        strut_calculate_insets(struts, total_w, total_h, &l, &r, &t, &b);
        wa_x = l;
        wa_y = t;
        wa_w = total_w - l - r;
        wa_h = total_h - t - b;
    }
    if (wa_w < 100) wa_w = 100;
    if (wa_h < 100) wa_h = 100;
    if (out_x) *out_x = wa_x;
    if (out_y) *out_y = wa_y;
    if (out_w) *out_w = wa_w;
    if (out_h) *out_h = wa_h;
}
