#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <glib.h>

#include "client_props.h"
#include "frame.h"
#include "framerender.h"

int frame_icon_rgba_from_cairo(cairo_surface_t *surf, RrPixel32 **out_data, int *out_w, int *out_h) {
    if (out_data) *out_data = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (!surf || !out_data || cairo_surface_status(surf) != CAIRO_STATUS_SUCCESS) return 0;

    cairo_surface_flush(surf);
    if (cairo_image_surface_get_format(surf) != CAIRO_FORMAT_ARGB32) return 0;
    int w = cairo_image_surface_get_width(surf);
    int h = cairo_image_surface_get_height(surf);
    int stride = cairo_image_surface_get_stride(surf);
    const unsigned char *src = cairo_image_surface_get_data(surf);
    if (!src || w <= 0 || h <= 0 || stride < w * 4) return 0;

    RrPixel32 *buf = g_new(RrPixel32, (size_t)w * (size_t)h);
    if (!buf) return 0;

    for (int y = 0; y < h; y++) {
        const guint32 *row = (const guint32 *)(src + (size_t)y * (size_t)stride);
        for (int x = 0; x < w; x++) {
            guint32 px = row[x];
            guint32 a = (px >> 24) & 0xFFU;
            guint32 r = (px >> 16) & 0xFFU;
            guint32 g = (px >> 8) & 0xFFU;
            guint32 b = px & 0xFFU;
            if (a > 0 && a < 255) {
                r = MIN(255U, (r * 255U + a / 2U) / a);
                g = MIN(255U, (g * 255U + a / 2U) / a);
                b = MIN(255U, (b * 255U + a / 2U) / a);
            }
            buf[y * w + x] = (a << RrDefaultAlphaOffset) |
                             (r << RrDefaultRedOffset) |
                             (g << RrDefaultGreenOffset) |
                             (b << RrDefaultBlueOffset);
        }
    }

    *out_data = buf;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    return 1;
}

static void sync_parent_offset(Display *dpy, Window child, RrAppearance *parent_a,
                               RrAppearance *child_a, int *out_w, int *out_h) {
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, child, &wa) || wa.map_state == IsUnmapped ||
        wa.width <= 0 || wa.height <= 0) {
        if (out_w) *out_w = 0;
        if (out_h) *out_h = 0;
        return;
    }
    child_a->surface.parent = parent_a;
    child_a->surface.parentx = wa.x;
    child_a->surface.parenty = wa.y;
    if (out_w) *out_w = wa.width;
    if (out_h) *out_h = wa.height;
}

static RrAppearance *pick_button_appearance(const RrButton *rb, int focused,
                                            int disabled, int pressed, int hover, int toggled) {
    if (!rb) return NULL;
    if (disabled) {
        return focused ? rb->a_focused_disabled : rb->a_unfocused_disabled;
    }
    if (toggled) {
        if (pressed) return focused ? rb->a_focused_pressed_toggled : rb->a_unfocused_pressed_toggled;
        if (hover) return focused ? rb->a_focused_hover_toggled : rb->a_unfocused_hover_toggled;
        return focused ? rb->a_focused_unpressed_toggled : rb->a_unfocused_unpressed_toggled;
    }
    if (pressed) return focused ? rb->a_focused_pressed : rb->a_unfocused_pressed;
    if (hover) return focused ? rb->a_focused_hover : rb->a_unfocused_hover;
    return focused ? rb->a_focused_unpressed : rb->a_unfocused_unpressed;
}

static void render_one_btn(WmState *st, Client *c, RrAppearance *title_a, int btn) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->frame == None || c->is_fullscreen) return;
    const RrTheme *t = st->ob_theme;
    Window win = None;
    const RrButton *rb = NULL;
    int disabled = 0;
    int toggled = 0;

    if (btn == FRAME_BTN_DESK) {
        win = c->btn_desk;
        rb = t->btn_desk;
        disabled = 0;
        toggled = (int)c->is_sticky;
    } else if (btn == FRAME_BTN_ICONIFY) {
        win = c->btn_iconify;
        rb = t->btn_iconify;
        disabled = !(c->mwm_funcs & MWM_ALLOW_MIN);
    } else if (btn == FRAME_BTN_MAX) {
        win = c->btn_max;
        rb = t->btn_max;
        disabled = (!c->can_fullscreen || !(c->mwm_funcs & MWM_ALLOW_MAX));
        toggled = (int)c->is_maximized;
    } else if (btn == FRAME_BTN_CLOSE) {
        win = c->btn_close;
        rb = t->btn_close;
        disabled = !(c->mwm_funcs & MWM_ALLOW_CLOSE);
    } else {
        return;
    }
    if (win == None || !rb) return;

    int focused = (int)c->is_focused;
    int pressed = ((int)c->pressed_btn == btn);
    int hover = ((int)c->hover_btn == btn);
    RrAppearance *a = pick_button_appearance(rb, focused, disabled, pressed, hover, toggled);
    if (!a) return;

    int w = 0, h = 0;
    sync_parent_offset(st->dpy, win, title_a, a, &w, &h);
    if (w <= 0 || h <= 0) return;
    RrPaint(a, win, w, h);
}

static int ensure_title_rendered(WmState *st, Client *c, RrAppearance *title_a) {
    if (!st || !st->dpy || !c || !title_a || c->title_win == None) return 0;
    XWindowAttributes twa;
    if (!XGetWindowAttributes(st->dpy, c->title_win, &twa) ||
        twa.map_state == IsUnmapped || twa.width <= 0 || twa.height <= 0) {
        return 0;
    }
    if (title_a->w != twa.width || title_a->h != twa.height || !title_a->surface.pixel_data) {
        Pixmap oldp = RrPaintPixmap(title_a, twa.width, twa.height);
        if (oldp) XFreePixmap(st->dpy, oldp);
        if (!title_a->surface.pixel_data || title_a->w <= 0 || title_a->h <= 0) return 0;
    }
    return 1;
}

void frame_render_button(WmState *st, Client *c, int btn) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->frame == None || c->is_fullscreen) return;
    RrAppearance *title_a = c->is_focused ? st->ob_theme->a_focused_title
                                          : st->ob_theme->a_unfocused_title;
    if (!ensure_title_rendered(st, c, title_a)) return;
    render_one_btn(st, c, title_a, btn);
}

static void render_label_with_title(WmState *st, Client *c, RrAppearance *title_a) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->label == None) return;
    RrAppearance *a = c->is_focused ? st->ob_theme->a_focused_label
                                    : st->ob_theme->a_unfocused_label;
    if (!a) return;
    int w = 0, h = 0;
    sync_parent_offset(st->dpy, c->label, title_a, a, &w, &h);
    if (w <= 0 || h <= 0) return;
    a->texture[0].data.text.string = (c->title[0] != '\0') ? c->title : "MUZUwm";
    RrPaint(a, c->label, w, h);
}

void frame_render_title(WmState *st, Client *c) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->frame == None || c->is_fullscreen) return;
    RrAppearance *title_a = c->is_focused ? st->ob_theme->a_focused_title
                                          : st->ob_theme->a_unfocused_title;
    if (!ensure_title_rendered(st, c, title_a)) return;
    render_label_with_title(st, c, title_a);
}

static void render_icon(WmState *st, Client *c, RrAppearance *title_a) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->icon == None) return;
    RrAppearance *a = st->ob_theme->a_icon;
    if (!a) return;
    int w = 0, h = 0;
    sync_parent_offset(st->dpy, c->icon, title_a, a, &w, &h);
    if (w <= 0 || h <= 0) return;

    RrPixel32 *tmp_rgba = NULL;
    int iw = 0, ih = 0;
    if (c->icon_surface && frame_icon_rgba_from_cairo(c->icon_surface, &tmp_rgba, &iw, &ih)) {
        a->texture[0].type = RR_TEXTURE_RGBA;
        a->texture[0].data.rgba.width = iw;
        a->texture[0].data.rgba.height = ih;
        a->texture[0].data.rgba.alpha = 0xFF;
        a->texture[0].data.rgba.data = tmp_rgba;
        a->texture[0].data.rgba.tx = 0;
        a->texture[0].data.rgba.ty = 0;
        a->texture[0].data.rgba.twidth = w;
        a->texture[0].data.rgba.theight = h;
    } else if (st->ob_theme->def_win_icon &&
               st->ob_theme->def_win_icon_w > 0 && st->ob_theme->def_win_icon_h > 0) {
        a->texture[0].type = RR_TEXTURE_RGBA;
        a->texture[0].data.rgba.width = st->ob_theme->def_win_icon_w;
        a->texture[0].data.rgba.height = st->ob_theme->def_win_icon_h;
        a->texture[0].data.rgba.alpha = 0xFF;
        a->texture[0].data.rgba.data = st->ob_theme->def_win_icon;
        a->texture[0].data.rgba.tx = 0;
        a->texture[0].data.rgba.ty = 0;
        a->texture[0].data.rgba.twidth = w;
        a->texture[0].data.rgba.theight = h;
    } else {
        a->texture[0].type = RR_TEXTURE_NONE;
    }

    RrPaint(a, c->icon, w, h);
    a->texture[0].type = RR_TEXTURE_NONE;
    a->texture[0].data.rgba.data = NULL;
    g_free(tmp_rgba);
}

void frame_render(WmState *st, Client *c) {
    if (!st || !st->dpy || !st->ob_theme || !c || c->frame == None) return;
    Display *d = st->dpy;
    const RrTheme *t = st->ob_theme;
    int focused = (int)c->is_focused;

    RrColor *border_col = focused ? t->frame_focused_border_color : t->frame_unfocused_border_color;
    if (border_col) {
        XSetWindowBackground(d, c->frame, RrColorPixel(border_col));
        XClearWindow(d, c->frame);
    }
    if (c->is_fullscreen) return;

    RrColor *sep_col = focused ? t->title_separator_focused_color : t->title_separator_unfocused_color;
    if (!sep_col) sep_col = border_col;
    if (sep_col && c->title_sep != None) {
        XSetWindowBackground(d, c->title_sep, RrColorPixel(sep_col));
        XClearWindow(d, c->title_sep);
    }

    RrColor *cb_col = focused ? t->cb_focused_color : t->cb_unfocused_color;
    if (cb_col) {
        unsigned long cb_px = RrColorPixel(cb_col);
        Window cbs[4] = { c->cb_top, c->cb_bottom, c->cb_left, c->cb_right };
        for (int i = 0; i < 4; i++) {
            if (cbs[i] != None) {
                XSetWindowBackground(d, cbs[i], cb_px);
                XClearWindow(d, cbs[i]);
            }
        }
    }

    RrAppearance *title_a = focused ? t->a_focused_title : t->a_unfocused_title;
    XWindowAttributes twa;
    if (title_a && c->title_win != None &&
        XGetWindowAttributes(d, c->title_win, &twa) &&
        twa.map_state != IsUnmapped && twa.width > 0 && twa.height > 0) {
        RrPaint(title_a, c->title_win, twa.width, twa.height);
        render_label_with_title(st, c, title_a);
        render_icon(st, c, title_a);
        render_one_btn(st, c, title_a, FRAME_BTN_DESK);
        render_one_btn(st, c, title_a, FRAME_BTN_ICONIFY);
        render_one_btn(st, c, title_a, FRAME_BTN_MAX);
        render_one_btn(st, c, title_a, FRAME_BTN_CLOSE);
    }

    RrAppearance *handle_a = focused ? t->a_focused_handle : t->a_unfocused_handle;
    RrAppearance *grip_a = focused ? t->a_focused_grip : t->a_unfocused_grip;
    XWindowAttributes hwa, gwa;
    int handle_ok = 0;
    int handle_x = 0;
    if (handle_a && c->handle != None &&
        XGetWindowAttributes(d, c->handle, &hwa) &&
        hwa.map_state != IsUnmapped && hwa.width > 0 && hwa.height > 0) {
        RrPaint(handle_a, c->handle, hwa.width, hwa.height);
        handle_ok = (handle_a->w > 0 && handle_a->h > 0 && handle_a->surface.pixel_data != NULL);
        handle_x = hwa.x;
    }
    int grip_needs_parent = (grip_a && grip_a->surface.grad == RR_SURFACE_PARENTREL);
    if (grip_a && (!grip_needs_parent || handle_ok)) {
        if (c->left_grip != None &&
            XGetWindowAttributes(d, c->left_grip, &gwa) &&
            gwa.map_state != IsUnmapped && gwa.width > 0 && gwa.height > 0) {
            grip_a->surface.parent = handle_ok ? handle_a : NULL;
            grip_a->surface.parentx = 0;
            grip_a->surface.parenty = 0;
            RrPaint(grip_a, c->left_grip, gwa.width, gwa.height);
        }
        if (c->right_grip != None &&
            XGetWindowAttributes(d, c->right_grip, &gwa) &&
            gwa.map_state != IsUnmapped && gwa.width > 0 && gwa.height > 0) {
            grip_a->surface.parent = handle_ok ? handle_a : NULL;
            int px = gwa.x - handle_x;
            if (handle_ok && px >= handle_a->w) px = handle_a->w - 1;
            if (px < 0) px = 0;
            grip_a->surface.parentx = px;
            grip_a->surface.parenty = 0;
            RrPaint(grip_a, c->right_grip, gwa.width, gwa.height);
        }
    }
}
