// this for MUZU made in 2026-11-06 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include "snap_preview.h"
#include "theme.h"

SnapState snap_preview_detect_zone_in_monitor(int root_x, int root_y,
                                            int mon_x, int mon_y, int mon_w, int mon_h,
                                            int top_inset, int threshold_px) {
    (void)mon_h;
    int th = threshold_px > 0 ? threshold_px : SNAP_THRESHOLD;
    if (root_x < mon_x || root_x >= mon_x + mon_w ||
        root_y < mon_y || root_y >= mon_y + mon_h) {
        return SNAP_NONE;
    }
    if (root_y <= mon_y + top_inset + th) {
        return SNAP_TOP;
    }
    if (root_x <= mon_x + th) {
        return SNAP_LEFT;
    }
    if (root_x >= mon_x + mon_w - th) {
        return SNAP_RIGHT;
    }
    return SNAP_NONE;
}

SnapState snap_preview_detect_zone(int root_x, int root_y, int screen_w, int top_inset, int threshold_px) {
    int th = threshold_px > 0 ? threshold_px : SNAP_THRESHOLD;
    if (root_y <= top_inset + th) {
        return SNAP_TOP;
    }
    if (root_x <= th) {
        return SNAP_LEFT;
    }
    if (root_x >= screen_w - th) {
        return SNAP_RIGHT;
    }
    return SNAP_NONE;
}

SnapState snap_preview_detect_zone_fine_in_monitor(int root_x, int root_y,
                                                 int mon_x, int mon_y, int mon_w, int mon_h,
                                                 int top_inset, int bottom_inset, int threshold_px) {
    int th = threshold_px > 0 ? threshold_px : SNAP_THRESHOLD;
    if (root_x < mon_x || root_x >= mon_x + mon_w ||
        root_y < mon_y || root_y >= mon_y + mon_h) {
        return SNAP_NONE;
    }

    int work_y = mon_y + top_inset;
    int work_h = mon_h - top_inset - bottom_inset;
    if (work_h < 1) work_h = mon_h;

    int corner_x = mon_w / 4;
    int corner_y = work_h / 4;
    if (corner_x < th * 2) corner_x = th * 2;
    if (corner_y < th * 2) corner_y = th * 2;

    int near_left = (root_x <= mon_x + th);
    int near_right = (root_x >= mon_x + mon_w - th);
    int near_top = (root_y <= work_y + th);
    int near_bottom = (root_y >= mon_y + mon_h - bottom_inset - th);

    if (near_top && near_left) return SNAP_TOP_LEFT;
    if (near_top && near_right) return SNAP_TOP_RIGHT;
    if (near_bottom && near_left) return SNAP_BOTTOM_LEFT;
    if (near_bottom && near_right) return SNAP_BOTTOM_RIGHT;

    if (near_top) {
        if (root_x <= mon_x + corner_x) return SNAP_TOP_LEFT;
        if (root_x >= mon_x + mon_w - corner_x) return SNAP_TOP_RIGHT;
        return SNAP_TOP;
    }
    if (near_bottom) {
        if (root_x <= mon_x + corner_x) return SNAP_BOTTOM_LEFT;
        if (root_x >= mon_x + mon_w - corner_x) return SNAP_BOTTOM_RIGHT;
        return SNAP_BOTTOM;
    }
    if (near_left) {
        if (root_y <= work_y + corner_y) return SNAP_TOP_LEFT;
        if (root_y >= mon_y + mon_h - bottom_inset - corner_y) return SNAP_BOTTOM_LEFT;
        return SNAP_LEFT;
    }
    if (near_right) {
        if (root_y <= work_y + corner_y) return SNAP_TOP_RIGHT;
        if (root_y >= mon_y + mon_h - bottom_inset - corner_y) return SNAP_BOTTOM_RIGHT;
        return SNAP_RIGHT;
    }
    return SNAP_NONE;
}

void snap_preview_calculate_rect_in_monitor(SnapState snap,
                                            int mon_x, int mon_y, int mon_w, int mon_h,
                                            int left_inset, int right_inset, int top_inset, int bottom_inset,
                                            int *out_x, int *out_y, int *out_w, int *out_h) {
    int avail_w = mon_w - left_inset - right_inset;
    int avail_h = mon_h - top_inset - bottom_inset;
    if (avail_w < 100) avail_w = 100;
    if (avail_h < 100) avail_h = 100;

    int half_w = avail_w / 2;
    int rem_w = avail_w - half_w;
    int half_h = avail_h / 2;
    int rem_h = avail_h - half_h;
    int x = 0, y = 0, w = 0, h = 0;

    switch (snap) {
        case SNAP_LEFT:
            x = mon_x + left_inset;
            y = mon_y + top_inset;
            w = half_w;
            h = avail_h;
            break;
        case SNAP_RIGHT:
            x = mon_x + left_inset + half_w;
            y = mon_y + top_inset;
            w = rem_w;
            h = avail_h;
            break;
        case SNAP_TOP:
            x = mon_x + left_inset;
            y = mon_y + top_inset;
            w = avail_w;
            h = avail_h;
            break;
        case SNAP_BOTTOM:
            x = mon_x + left_inset;
            y = mon_y + top_inset + half_h;
            w = avail_w;
            h = rem_h;
            break;
        case SNAP_TOP_LEFT:
            x = mon_x + left_inset;
            y = mon_y + top_inset;
            w = half_w;
            h = half_h;
            break;
        case SNAP_TOP_RIGHT:
            x = mon_x + left_inset + half_w;
            y = mon_y + top_inset;
            w = rem_w;
            h = half_h;
            break;
        case SNAP_BOTTOM_LEFT:
            x = mon_x + left_inset;
            y = mon_y + top_inset + half_h;
            w = half_w;
            h = rem_h;
            break;
        case SNAP_BOTTOM_RIGHT:
            x = mon_x + left_inset + half_w;
            y = mon_y + top_inset + half_h;
            w = rem_w;
            h = rem_h;
            break;
        case SNAP_NONE:
        default:
            break;
    }

    if (out_x) *out_x = x;
    if (out_y) *out_y = y;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

void snap_preview_calculate_rect(SnapState snap, int screen_w, int screen_h,
                                 int left_inset, int right_inset, int top_inset, int bottom_inset,
                                 int *out_x, int *out_y, int *out_w, int *out_h) {
    snap_preview_calculate_rect_in_monitor(snap, 0, 0, screen_w, screen_h,
                                           left_inset, right_inset, top_inset, bottom_inset,
                                           out_x, out_y, out_w, out_h);
}

static const GtkTheme *snap_preview_effective_theme(const SnapPreview *preview, GtkTheme *fallback_buf) {
    if (preview && preview->theme) {
        return preview->theme;
    }
    theme_load(fallback_buf, "light", "cairo");
    return fallback_buf;
}

static void snap_preview_resolve_pixels(Display *dpy, const SnapPreview *preview,
                                      unsigned long *bg_out, unsigned long *border_out) {
    GtkTheme fallback;
    const GtkTheme *theme = snap_preview_effective_theme(preview, &fallback);
    *bg_out = theme_color_to_xpixel(dpy, theme->accent_color, 0x4a4a4aUL);
    *border_out = theme_color_to_xpixel(dpy, theme->border_color, 0xd0d0d0UL);
}

static int snap_preview_ensure_window(Display *dpy, SnapPreview *preview) {
    if (!dpy || !preview) return 0;
    if (preview->win != None) return 1;

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    unsigned long bg_px = 0, border_px = 0;
    snap_preview_resolve_pixels(dpy, preview, &bg_px, &border_px);

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.override_redirect = True;
    attrs.background_pixel = bg_px;
    attrs.border_pixel = border_px;

    preview->win = XCreateWindow(dpy, root, 0, 0, 100, 100, 2,
                                 CopyFromParent, InputOutput, CopyFromParent,
                                 CWOverrideRedirect | CWBackPixel | CWBorderPixel,
                                 &attrs);
    if (preview->win == None) return 0;

    static Display *s_sp_dpy = NULL;
    static Atom s_opacity_atom = None;
    if (s_sp_dpy != dpy) {
        s_sp_dpy = dpy;
        s_opacity_atom = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);
    }
    unsigned long opacity = (unsigned long)(0.40 * 0xFFFFFFFF);
    XChangeProperty(dpy, preview->win, s_opacity_atom, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)&opacity, 1);
    return 1;
}

void snap_preview_init(Display *dpy, Window root, SnapPreview *preview) {
    (void)dpy;
    (void)root;
    if (!preview) return;
    preview->win = None;
    preview->is_visible = 0;
    preview->current_snap = SNAP_NONE;
    preview->x = 0;
    preview->y = 0;
    preview->width = 100;
    preview->height = 100;
    preview->theme = NULL;
}

void snap_preview_apply_theme(Display *dpy, SnapPreview *preview, const GtkTheme *theme) {
    if (!preview) return;
    preview->theme = theme;
    if (dpy && preview->win != None) {
        unsigned long bg_px = 0, border_px = 0;
        snap_preview_resolve_pixels(dpy, preview, &bg_px, &border_px);
        XSetWindowBackground(dpy, preview->win, bg_px);
        XSetWindowBorder(dpy, preview->win, border_px);
        XClearWindow(dpy, preview->win);
    }
}

void snap_preview_update_in_monitor(Display *dpy, SnapPreview *preview, SnapState snap,
                                    int mon_x, int mon_y, int mon_w, int mon_h,
                                    int left_inset, int right_inset, int top_inset, int bottom_inset) {
    if (!preview) return;
    if (snap == SNAP_NONE) {
        snap_preview_hide(dpy, preview);
        return;
    }

    int x = 0, y = 0, w = 0, h = 0;
    snap_preview_calculate_rect_in_monitor(snap, mon_x, mon_y, mon_w, mon_h,
                                           left_inset, right_inset, top_inset, bottom_inset,
                                           &x, &y, &w, &h);

    preview->current_snap = snap;
    preview->x = x;
    preview->y = y;
    preview->width = w;
    preview->height = h;

    if (dpy && snap_preview_ensure_window(dpy, preview)) {
        XMoveResizeWindow(dpy, preview->win, x, y, (unsigned int)w, (unsigned int)h);
        if (!preview->is_visible) {
            XMapRaised(dpy, preview->win);
            preview->is_visible = 1;
        } else {
            XRaiseWindow(dpy, preview->win);
        }
    }
}

void snap_preview_update(Display *dpy, SnapPreview *preview, SnapState snap,
                         int screen_w, int screen_h,
                         int left_inset, int right_inset, int top_inset, int bottom_inset) {
    snap_preview_update_in_monitor(dpy, preview, snap, 0, 0, screen_w, screen_h,
                                   left_inset, right_inset, top_inset, bottom_inset);
}

void snap_preview_hide(Display *dpy, SnapPreview *preview) {
    if (!preview) return;
    if (dpy && preview->win != None && preview->is_visible) {
        XUnmapWindow(dpy, preview->win);
    }
    preview->is_visible = 0;
    preview->current_snap = SNAP_NONE;
}

void snap_preview_destroy(Display *dpy, SnapPreview *preview) {
    if (!preview) return;
    snap_preview_hide(dpy, preview);
    if (dpy && preview->win != None) {
        XDestroyWindow(dpy, preview->win);
        preview->win = None;
    }
}
