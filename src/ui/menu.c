#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <glib.h>

#include "menu.h"
#include "theme.h"

#define MENU_MIN_WIDTH 140
#define MENU_FALLBACK_ITEM_H 24
#define MENU_FALLBACK_SEP_H 7

static void safe_copy(char *dst, const char *src, size_t dst_size) {
    if (!dst || dst_size == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t i = 0;
    while (i + 1 < dst_size && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void menu_metrics(const Menu *menu, int *pad_x, int *pad_y,
                         int *sep_w, int *sep_px, int *sep_py, int *item_h) {
    const RrTheme *t = menu ? menu->ob_theme : NULL;
    if (t) {
        *pad_x = (t->paddingx > 0) ? t->paddingx + 6 : 10;
        *pad_y = (t->paddingy > 0) ? t->paddingy + 2 : 4;
        *sep_w = (t->menu_sep_width > 0) ? t->menu_sep_width : 1;
        *sep_px = (t->menu_sep_paddingx >= 0) ? t->menu_sep_paddingx : 6;
        *sep_py = (t->menu_sep_paddingy >= 0) ? t->menu_sep_paddingy : 3;
        int fh = (t->menu_font_height > 0) ? t->menu_font_height : 14;
        *item_h = fh + 2 * (*pad_y);
    } else {
        *pad_x = 10;
        *pad_y = 4;
        *sep_w = 1;
        *sep_px = 6;
        *sep_py = 3;
        *item_h = MENU_FALLBACK_ITEM_H;
    }
}

static void menu_layout(Menu *menu, int screen_w, int screen_h, int cursor_x, int cursor_y) {
    int pad_x, pad_y, sep_w, sep_px, sep_py, norm_h;
    menu_metrics(menu, &pad_x, &pad_y, &sep_w, &sep_px, &sep_py, &norm_h);

    const RrTheme *t = menu->ob_theme;
    int max_text_w = 0;
    int y = pad_y;
    for (int i = 0; i < menu->item_count; i++) {
        menu->item_y[i] = y;
        if (menu->items[i].is_separator) {
            menu->item_h[i] = sep_w + 2 * sep_py;
        } else {
            menu->item_h[i] = norm_h;
            if (t && t->menu_font) {
                RrSize *sz = RrFontMeasureString(t->menu_font, menu->items[i].label,
                                                 0, 0, FALSE, 0);
                if (sz) {
                    if (sz->width > max_text_w) max_text_w = sz->width;
                    g_slice_free(RrSize, sz);
                }
            } else {
                int approx = (int)strlen(menu->items[i].label) * 8;
                if (approx > max_text_w) max_text_w = approx;
            }
        }
        y += menu->item_h[i];
    }

    int w = max_text_w + 2 * pad_x;
    if (w < MENU_MIN_WIDTH) w = MENU_MIN_WIDTH;
    int h = y + pad_y;
    if (h < norm_h) h = norm_h;

    int bw = (t && t->mbwidth > 0) ? t->mbwidth : 1;
    int x = cursor_x;
    int pos_y = cursor_y;
    if (screen_w > 0 && x + w + 2 * bw > screen_w) x = screen_w - w - 2 * bw;
    if (screen_h > 0 && pos_y + h + 2 * bw > screen_h) pos_y = screen_h - h - 2 * bw;
    if (x < 0) x = 0;
    if (pos_y < 0) pos_y = 0;

    menu->x = x;
    menu->y = pos_y;
    menu->width = w;
    menu->height = h;
}

static void menu_paint_and_free(Display *dpy, RrAppearance *a, int w, int h,
                                Pixmap dst, GC gc, int dst_x, int dst_y) {
    if (!a || w <= 0 || h <= 0) return;
    Pixmap oldp = RrPaintPixmap(a, w, h);
    if (a->pixmap != None) {
        XCopyArea(dpy, a->pixmap, dst, gc, 0, 0, (unsigned int)w, (unsigned int)h, dst_x, dst_y);
    }
    if (oldp != None) {
        XFreePixmap(dpy, oldp);
    }
}

void menu_render(Display *dpy, Menu *menu) {
    if (!dpy || !menu || menu->win == None || menu->width <= 0 || menu->height <= 0) return;

    RrTheme *t = menu->ob_theme;
    if (!t || !t->inst || !t->a_menu) {
        unsigned long bg = menu->theme
            ? theme_color_to_xpixel(dpy, menu->theme->bg_surface, 0xf5f5f5UL)
            : 0xf5f5f5UL;
        unsigned long bd = menu->theme
            ? theme_color_to_xpixel(dpy, menu->theme->border_color, 0x3d3d3dUL)
            : 0x3d3d3dUL;
        XSetWindowBackground(dpy, menu->win, bg);
        XSetWindowBorder(dpy, menu->win, bd);
        XClearWindow(dpy, menu->win);
        return;
    }

    int pad_x, pad_y, sep_w, sep_px, sep_py, norm_h;
    menu_metrics(menu, &pad_x, &pad_y, &sep_w, &sep_px, &sep_py, &norm_h);
    int w = menu->width;
    int h = menu->height;
    int depth = RrDepth(t->inst);

    Pixmap canvas = XCreatePixmap(dpy, menu->win, (unsigned int)w, (unsigned int)h, (unsigned int)depth);
    if (canvas == None) return;
    GC gc = XCreateGC(dpy, canvas, 0, NULL);
    if (!gc) {
        XFreePixmap(dpy, canvas);
        return;
    }

    menu_paint_and_free(dpy, t->a_menu, w, h, canvas, gc, 0, 0);

    for (int i = 0; i < menu->item_count; i++) {
        int iy = menu->item_y[i];
        int ih = menu->item_h[i];
        if (menu->items[i].is_separator) {
            int sep_len = w - 2 * sep_px;
            if (sep_len > 0 && t->menu_sep_color) {
                XFillRectangle(dpy, canvas, RrColorGC(t->menu_sep_color),
                               sep_px, iy + sep_py, (unsigned int)sep_len, (unsigned int)sep_w);
            }
            continue;
        }

        int sel = (i == menu->hovered_idx);
        RrAppearance *bg_a = sel ? t->a_menu_selected : t->a_menu_normal;
        RrAppearance *tx_a = sel ? t->a_menu_text_selected : t->a_menu_text_normal;

        if (bg_a) {
            bg_a->surface.parent = t->a_menu;
            bg_a->surface.parentx = 0;
            bg_a->surface.parenty = iy;
            menu_paint_and_free(dpy, bg_a, w, ih, canvas, gc, 0, iy);
        }

        int text_w = w - 2 * pad_x;
        int text_h = ih - 2 * pad_y;
        if (tx_a && tx_a->textures > 0 && text_w > 0 && text_h > 0) {
            tx_a->texture[0].type = RR_TEXTURE_TEXT;
            tx_a->texture[0].data.text.string = menu->items[i].label;
            tx_a->texture[0].data.text.maxwidth = text_w;
            if (sel && bg_a) {
                tx_a->surface.parent = bg_a;
                tx_a->surface.parentx = pad_x;
                tx_a->surface.parenty = pad_y;
            } else {
                tx_a->surface.parent = t->a_menu;
                tx_a->surface.parentx = pad_x;
                tx_a->surface.parenty = iy + pad_y;
            }
            menu_paint_and_free(dpy, tx_a, text_w, text_h, canvas, gc, pad_x, iy + pad_y);
            tx_a->texture[0].data.text.string = NULL;
        }
    }

    if (t->menu_border_color) {
        XSetWindowBorder(dpy, menu->win, RrColorPixel(t->menu_border_color));
    }
    XSetWindowBackgroundPixmap(dpy, menu->win, canvas);
    XClearWindow(dpy, menu->win);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, canvas);
}

static void menu_destroy_win(Display *dpy, Menu *menu) {
    if (!menu) return;
    if (dpy && menu->grabbed_pointer) {
        XUngrabPointer(dpy, CurrentTime);
        menu->grabbed_pointer = 0;
    }
    if (dpy && menu->win != None) {
        XDestroyWindow(dpy, menu->win);
    }
    menu->win = None;
}

void menu_init(Display *dpy, Menu *menu, const GtkTheme *theme, MenuCallback cb, void *userdata) {
    (void)dpy;
    if (!menu) return;
    memset(menu, 0, sizeof(Menu));
    menu->theme = theme;
    menu->callback = cb;
    menu->userdata = userdata;
    menu->hovered_idx = -1;
}

void menu_set_theme(Menu *menu, const GtkTheme *theme) {
    if (!menu) return;
    menu->theme = theme;
}

void menu_set_ob_theme(Menu *menu, RrTheme *ob_theme) {
    if (!menu) return;
    menu->ob_theme = ob_theme;
}

void menu_cleanup(Menu *menu) {
    if (!menu) return;
    menu->is_visible = 0;
    menu->hovered_idx = -1;
    menu->win = None;
    menu->grabbed_pointer = 0;
}

void menu_clear(Menu *menu) {
    if (!menu) return;
    menu->item_count = 0;
    menu->hovered_idx = -1;
}

void menu_add_item(Menu *menu, const char *label, int action_id) {
    if (!menu || menu->item_count >= MENU_MAX_ITEMS) return;
    MenuItem *item = &menu->items[menu->item_count++];
    safe_copy(item->label, label, sizeof(item->label));
    item->action_id = action_id;
    item->is_separator = 0;
}

void menu_add_separator(Menu *menu) {
    if (!menu || menu->item_count >= MENU_MAX_ITEMS) return;
    MenuItem *item = &menu->items[menu->item_count++];
    item->label[0] = '\0';
    item->action_id = -1;
    item->is_separator = 1;
}

int menu_hit_test(const Menu *menu, int px, int py) {
    if (!menu || !menu->is_visible) return -1;
    if (px < 0 || px >= menu->width || py < 0 || py >= menu->height) return -1;
    for (int i = 0; i < menu->item_count; i++) {
        if (menu->items[i].is_separator) continue;
        if (py >= menu->item_y[i] && py < menu->item_y[i] + menu->item_h[i]) {
            return i;
        }
    }
    return -1;
}

void menu_show(Display *dpy, Menu *menu, int cursor_x, int cursor_y, int screen_w, int screen_h, Time event_time) {
    (void)event_time;
    if (!menu) return;
    menu->is_visible = 0;
    menu->hovered_idx = -1;
    if (!dpy) return;

    menu_destroy_win(dpy, menu);
    menu_layout(menu, screen_w, screen_h, cursor_x, cursor_y);

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    const RrTheme *t = menu->ob_theme;
    int bw = (t && t->mbwidth > 0) ? t->mbwidth : 1;
    Visual *vis = (t && t->inst) ? RrVisual(t->inst) : DefaultVisual(dpy, screen);
    int depth = (t && t->inst) ? RrDepth(t->inst) : DefaultDepth(dpy, screen);
    Colormap cmap = (t && t->inst) ? RrColormap(t->inst) : DefaultColormap(dpy, screen);

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.override_redirect = True;
    attrs.save_under = True;
    attrs.colormap = cmap;
    attrs.border_pixel = (t && t->menu_border_color) ? RrColorPixel(t->menu_border_color) : BlackPixel(dpy, screen);
    attrs.background_pixel = (t && t->menu_color) ? RrColorPixel(t->menu_color) : WhitePixel(dpy, screen);
    attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                       PointerMotionMask | LeaveWindowMask;

    menu->win = XCreateWindow(dpy, root, menu->x, menu->y,
                              (unsigned int)menu->width, (unsigned int)menu->height,
                              (unsigned int)bw, depth, InputOutput, vis,
                              CWOverrideRedirect | CWSaveUnder | CWColormap |
                              CWBackPixel | CWBorderPixel | CWEventMask,
                              &attrs);
    if (menu->win == None) return;

    menu->is_visible = 1;
    menu_render(dpy, menu);
    XMapRaised(dpy, menu->win);
    if (XGrabPointer(dpy, root, True,
                     ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                     GrabModeAsync, GrabModeAsync, None, None, CurrentTime) == GrabSuccess) {
        menu->grabbed_pointer = 1;
    }
    XFlush(dpy);
}

void menu_hide(Display *dpy, Menu *menu) {
    if (!menu) return;
    menu->is_visible = 0;
    menu->hovered_idx = -1;
    menu_destroy_win(dpy, menu);
}

void menu_select_step(Display *dpy, Menu *menu, int delta) {
    if (!menu || !menu->is_visible || menu->item_count <= 0 || delta == 0) return;
    int dir = (delta > 0) ? 1 : -1;
    int start = (menu->hovered_idx >= 0) ? menu->hovered_idx : (dir > 0 ? -1 : 0);
    for (int step = 0; step < menu->item_count; step++) {
        start = (start + dir + menu->item_count) % menu->item_count;
        if (!menu->items[start].is_separator) {
            if (menu->hovered_idx != start) {
                menu->hovered_idx = start;
                menu_render(dpy, menu);
            }
            return;
        }
    }
}

void menu_activate_hovered(Display *dpy, Menu *menu) {
    if (!menu || !menu->is_visible) return;
    int idx = menu->hovered_idx;
    if (idx < 0 || idx >= menu->item_count || menu->items[idx].is_separator) return;
    int action_id = menu->items[idx].action_id;
    MenuCallback cb = menu->callback;
    void *ud = menu->userdata;
    menu_hide(dpy, menu);
    if (cb) cb(action_id, ud);
}
