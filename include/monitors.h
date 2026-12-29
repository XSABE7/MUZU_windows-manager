// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_MONITORS_H
#define MUZU_MONITORS_H

#include <X11/Xlib.h>
#include "wm.h"
#include "struts.h"

#define MAX_MONITORS 16

typedef struct {
    int x, y, width, height;
    int left_inset, right_inset, top_inset, bottom_inset;
    int primary;
    unsigned long crtc_id;
} Monitor;

typedef struct {
    int x, y, width, height;
} MonitorRect;

// Remove invalid (<= 0) entries and collapse mirrored/identical rectangles (preserving primary)
int monitors_deduplicate(Monitor *mons, int count);

// Convert raw monitor rectangles into deduplicated Monitor entries (capped at max_monitors)
int monitors_from_raw_rects(const MonitorRect *rects, int n, Monitor *out, int max_monitors);

// Query active XRandR CRTCs; falls back to Xinerama (if enabled) or DisplayWidth/DisplayHeight
int monitors_query_xrandr(Display *dpy, Window root, Monitor *out, int max_monitors);

// Return index of monitor containing (px, py), or primary/0 fallback
int monitor_find_for_point(const Monitor *mons, int count, int px, int py);

// Return index of monitor with largest intersection area with rectangle, or primary/0 fallback
int monitor_find_for_rect(const Monitor *mons, int count, int rx, int ry, int rw, int rh);

// Wrap-around monitor stepping; returns -1 if count <= 1
int monitor_step_index(int current, int delta, int count);

// Map a rectangle from src workarea to dst workarea, preserving relative offset and clamping inside dst
void monitor_map_rect_relative(const Monitor *src, const Monitor *dst,
                               int x, int y, int w, int h,
                               int *out_x, int *out_y, int *out_w, int *out_h);

// Compute per-monitor insets from _NET_WM_STRUT_PARTIAL / _NET_WM_STRUT list
void monitor_apply_struts(Monitor *mons, int count, const StrutList *struts, int total_w, int total_h);

// Populate a LayoutConfig scoped to a single monitor
void monitor_to_layout_config(const Monitor *mon, int master_count, int current_workspace, LayoutConfig *out_cfg);

// Compute global desktop _NET_WORKAREA rect spanning all active monitors minus global struts
void monitor_calculate_global_workarea(const Monitor *mons, int count, const StrutList *struts,
                                       int total_w, int total_h,
                                       int *out_x, int *out_y, int *out_w, int *out_h);

#endif /* MUZU_MONITORS_H */
