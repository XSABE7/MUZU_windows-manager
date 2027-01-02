#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <glib.h>

#include "prompt.h"
#include "i18n.h"

#define PROMPT_MIN_WIDTH   320
#define PROMPT_MAX_WIDTH   520
#define PROMPT_PAD_X        20
#define PROMPT_PAD_Y        16
#define PROMPT_GAP_Y        10
#define PROMPT_BTN_PAD_X    18
#define PROMPT_BTN_PAD_Y     8
#define PROMPT_BTN_GAP_X    12
#define PROMPT_MIN_BTN_W   100
#define PROMPT_FALLBACK_FH  16

static void safe_copy(char *dst, const char *src, size_t dst_sz) {
    if (!dst || dst_sz == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (i + 1 < dst_sz && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int measure_text(const RrFont *font, const char *text, int maxwidth, int *out_h) {
    if (!text || text[0] == '\0') {
        if (out_h) *out_h = 0;
        return 0;
    }
    if (font) {
        RrSize *sz = RrFontMeasureString(font, text, 0, 0, FALSE, maxwidth);
        if (sz) {
            int w = sz->width;
            if (out_h) *out_h = (sz->height > 0) ? sz->height : PROMPT_FALLBACK_FH;
            g_slice_free(RrSize, sz);
            return (w > 0) ? w : 0;
        }
    }
    if (out_h) *out_h = PROMPT_FALLBACK_FH;
    return (int)strlen(text) * 8;
}

static int point_in_rect(int px, int py, int rx, int ry, int rw, int rh) {
    return (px >= rx && px < rx + rw && py >= ry && py < ry + rh) ? 1 : 0;
}

static void prompt_layout(PromptDialog *p, int screen_w, int screen_h) {
    const RrTheme *t = p->ob_theme;
    const RrFont *font_hi = (t && t->osd_font_hilite) ? t->osd_font_hilite : (t ? t->osd_font_unhilite : NULL);
    const RrFont *font_lo = (t && t->osd_font_unhilite) ? t->osd_font_unhilite : font_hi;

    const char *heading = _("Application is not responding");
    const char *wait_lbl = _("Wait");
    const char *kill_lbl = _("Force Kill");

    int heading_h = PROMPT_FALLBACK_FH;
    int title_h = 0;
    int wait_th = PROMPT_FALLBACK_FH;
    int kill_th = PROMPT_FALLBACK_FH;

    int heading_w = measure_text(font_hi, heading, PROMPT_MAX_WIDTH - 2 * PROMPT_PAD_X, &heading_h);
    int title_w = p->title[0] ? measure_text(font_lo, p->title, PROMPT_MAX_WIDTH - 2 * PROMPT_PAD_X, &title_h) : 0;
    int wait_tw = measure_text(font_hi, wait_lbl, 0, &wait_th);
    int kill_tw = measure_text(font_hi, kill_lbl, 0, &kill_th);

    if (heading_h < PROMPT_FALLBACK_FH) heading_h = PROMPT_FALLBACK_FH;
    if (p->title[0] && title_h < PROMPT_FALLBACK_FH) title_h = PROMPT_FALLBACK_FH;
    int btn_th = (wait_th > kill_th) ? wait_th : kill_th;
    if (btn_th < PROMPT_FALLBACK_FH) btn_th = PROMPT_FALLBACK_FH;

    int btn_w = ((wait_tw > kill_tw) ? wait_tw : kill_tw) + 2 * PROMPT_BTN_PAD_X;
    if (btn_w < PROMPT_MIN_BTN_W) btn_w = PROMPT_MIN_BTN_W;
    int btn_h = btn_th + 2 * PROMPT_BTN_PAD_Y;

    int content_w = heading_w;
    if (title_w > content_w) content_w = title_w;
    int btns_row_w = btn_w * 2 + PROMPT_BTN_GAP_X;
    if (btns_row_w > content_w) content_w = btns_row_w;

    int w = content_w + 2 * PROMPT_PAD_X;
    if (w < PROMPT_MIN_WIDTH) w = PROMPT_MIN_WIDTH;
    if (w > PROMPT_MAX_WIDTH) w = PROMPT_MAX_WIDTH;
    if (screen_w > 0 && w > screen_w - 16) {
        w = (screen_w > 32) ? (screen_w - 16) : screen_w;
    }

    int h = PROMPT_PAD_Y + heading_h + PROMPT_GAP_Y;
    if (p->title[0]) {
        h += title_h + PROMPT_GAP_Y;
    }
    h += btn_h + PROMPT_PAD_Y;

    int bw = (t && t->obwidth > 0) ? t->obwidth : 1;
    int x = (screen_w > 0) ? (screen_w - (w + 2 * bw)) / 2 : 0;
    int y = (screen_h > 0) ? (screen_h - (h + 2 * bw)) / 2 : 0;
    if (x < 0) x = 0;
    if (y < 0) y = 0;

    int btn_y = h - PROMPT_PAD_Y - btn_h;
    int total_bw = btn_w * 2 + PROMPT_BTN_GAP_X;
    if (total_bw > w - 2 * PROMPT_PAD_X && w > PROMPT_BTN_GAP_X + 2 * PROMPT_PAD_X) {
        btn_w = (w - 2 * PROMPT_PAD_X - PROMPT_BTN_GAP_X) / 2;
        total_bw = btn_w * 2 + PROMPT_BTN_GAP_X;
    }
    int btn_x0 = (w - total_bw) / 2;
    if (btn_x0 < 0) btn_x0 = 0;

    p->x = x;
    p->y = y;
    p->width = w;
    p->height = h;
    p->heading_h = heading_h;
    p->title_h = title_h;
    p->wait_x = btn_x0;
    p->wait_y = btn_y;
    p->wait_w = btn_w;
    p->wait_h = btn_h;
    p->kill_x = btn_x0 + btn_w + PROMPT_BTN_GAP_X;
    p->kill_y = btn_y;
    p->kill_w = btn_w;
    p->kill_h = btn_h;
}

static void paint_copy(Display *dpy, RrAppearance *a, int w, int h,
                       Pixmap dst, GC gc, int dx, int dy) {
    if (!a || w <= 0 || h <= 0) return;
    Pixmap oldp = RrPaintPixmap(a, w, h);
    if (a->pixmap != None) {
        XCopyArea(dpy, a->pixmap, dst, gc, 0, 0,
                  (unsigned int)w, (unsigned int)h, dx, dy);
    }
    if (oldp != None) {
        XFreePixmap(dpy, oldp);
    }
}

static void paint_label(Display *dpy, RrAppearance *lbl, RrAppearance *parent,
                        const char *text, RrJustify justify,
                        int x, int y, int w, int h,
                        Pixmap canvas, GC gc) {
    if (!lbl || lbl->textures <= 0 || !text || text[0] == '\0' || w <= 0 || h <= 0) return;
    lbl->surface.parent = parent;
    lbl->surface.parentx = x;
    lbl->surface.parenty = y;
    lbl->texture[0].type = RR_TEXTURE_TEXT;
    lbl->texture[0].data.text.string = text;
    lbl->texture[0].data.text.maxwidth = w;
    lbl->texture[0].data.text.justify = justify;
    paint_copy(dpy, lbl, w, h, canvas, gc, x, y);
    lbl->texture[0].data.text.string = NULL;
}

static void draw_button(Display *dpy, RrTheme *t,
                        const char *label, int is_sel,
                        int bx, int by, int bw, int bh,
                        Pixmap canvas, GC gc) {
    RrAppearance *bg = is_sel ? t->osd_hilite_bg : t->osd_unhilite_bg;
    RrAppearance *lbl = is_sel ? t->osd_hilite_label : t->osd_unhilite_label;

    if (bg) {
        int saved_tex_type = -1;
        if (bg->textures > 0 && bg->texture[0].type == RR_TEXTURE_TEXT &&
            !bg->texture[0].data.text.string) {
            saved_tex_type = (int)bg->texture[0].type;
            bg->texture[0].type = RR_TEXTURE_NONE;
        }
        bg->surface.parent = t->osd_bg;
        bg->surface.parentx = bx;
        bg->surface.parenty = by;
        paint_copy(dpy, bg, bw, bh, canvas, gc, bx, by);
        if (saved_tex_type >= 0) {
            bg->texture[0].type = (RrTextureType)saved_tex_type;
        }
    }
    if (t->osd_border_color) {
        XDrawRectangle(dpy, canvas, RrColorGC(t->osd_border_color),
                       bx, by, (unsigned int)(bw > 0 ? bw - 1 : 0),
                       (unsigned int)(bh > 0 ? bh - 1 : 0));
    }

    int tx = bx + 4;
    int ty = by + 2;
    int tw = (bw > 8) ? (bw - 8) : bw;
    int th = (bh > 4) ? (bh - 4) : bh;
    RrAppearance *par = bg ? bg : t->osd_bg;
    int par_x = bg ? (tx - bx) : tx;
    int par_y = bg ? (ty - by) : ty;
    if (lbl && lbl->textures > 0 && tw > 0 && th > 0) {
        lbl->surface.parent = par;
        lbl->surface.parentx = par_x;
        lbl->surface.parenty = par_y;
        lbl->texture[0].type = RR_TEXTURE_TEXT;
        lbl->texture[0].data.text.string = label;
        lbl->texture[0].data.text.maxwidth = tw;
        lbl->texture[0].data.text.justify = RR_JUSTIFY_CENTER;
        paint_copy(dpy, lbl, tw, th, canvas, gc, tx, ty);
        lbl->texture[0].data.text.string = NULL;
    }
}

void prompt_init(PromptDialog *p, RrTheme *ob_theme, PromptCallback cb, void *userdata) {
    if (!p) return;
    memset(p, 0, sizeof(*p));
    p->has_kbd_grab = 0;
    p->selected = PROMPT_WAIT;
    p->ob_theme = ob_theme;
    p->callback = cb;
    p->userdata = userdata;
}

void prompt_set_ob_theme(PromptDialog *p, RrTheme *ob_theme) {
    if (!p) return;
    p->ob_theme = ob_theme;
}

void prompt_render(Display *dpy, PromptDialog *p) {
    if (!dpy || !p || p->win == None || p->width <= 0 || p->height <= 0) return;

    RrTheme *t = p->ob_theme;
    if (!t || !t->inst || !t->osd_bg) {
        int screen = DefaultScreen(dpy);
        XSetWindowBackground(dpy, p->win, WhitePixel(dpy, screen));
        XSetWindowBorder(dpy, p->win, BlackPixel(dpy, screen));
        XClearWindow(dpy, p->win);
        return;
    }

    int w = p->width;
    int h = p->height;
    int depth = RrDepth(t->inst);
    Pixmap canvas = XCreatePixmap(dpy, p->win, (unsigned int)w, (unsigned int)h, (unsigned int)depth);
    if (canvas == None) return;
    GC gc = XCreateGC(dpy, canvas, 0, NULL);
    if (!gc) {
        XFreePixmap(dpy, canvas);
        return;
    }

    paint_copy(dpy, t->osd_bg, w, h, canvas, gc, 0, 0);

    int text_x = PROMPT_PAD_X;
    int text_w = (w > 2 * PROMPT_PAD_X) ? (w - 2 * PROMPT_PAD_X) : w;
    int cur_y = PROMPT_PAD_Y;

    paint_label(dpy, t->osd_hilite_label, t->osd_bg,
                _("Application is not responding"), RR_JUSTIFY_CENTER,
                text_x, cur_y, text_w, p->heading_h, canvas, gc);
    cur_y += p->heading_h + PROMPT_GAP_Y;

    if (p->title[0] && p->title_h > 0) {
        RrAppearance *sub_lbl = t->osd_unhilite_label ? t->osd_unhilite_label : t->osd_hilite_label;
        paint_label(dpy, sub_lbl, t->osd_bg,
                    p->title, RR_JUSTIFY_CENTER,
                    text_x, cur_y, text_w, p->title_h, canvas, gc);
    }

    draw_button(dpy, t, _("Wait"), p->selected == PROMPT_WAIT,
                p->wait_x, p->wait_y, p->wait_w, p->wait_h, canvas, gc);
    draw_button(dpy, t, _("Force Kill"), p->selected == PROMPT_KILL,
                p->kill_x, p->kill_y, p->kill_w, p->kill_h, canvas, gc);

    if (t->osd_border_color) {
        XSetWindowBorder(dpy, p->win, RrColorPixel(t->osd_border_color));
    }
    XSetWindowBackgroundPixmap(dpy, p->win, canvas);
    XClearWindow(dpy, p->win);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, canvas);
}

int prompt_show(Display *dpy, PromptDialog *p, Window target_win, const char *title,
                int screen_w, int screen_h) {
    if (!dpy || !p) return 0;

    prompt_hide(dpy, p);

    p->target_win = target_win;
    p->selected = PROMPT_WAIT;
    safe_copy(p->title, title, sizeof(p->title));
    prompt_layout(p, screen_w, screen_h);

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    const RrTheme *t = p->ob_theme;
    int bw = (t && t->obwidth > 0) ? t->obwidth : 1;
    Visual *vis = (t && t->inst) ? RrVisual(t->inst) : DefaultVisual(dpy, screen);
    int depth = (t && t->inst) ? RrDepth(t->inst) : DefaultDepth(dpy, screen);
    Colormap cmap = (t && t->inst) ? RrColormap(t->inst) : DefaultColormap(dpy, screen);

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.override_redirect = True;
    attrs.save_under = True;
    attrs.colormap = cmap;
    attrs.border_pixel = (t && t->osd_border_color) ? RrColorPixel(t->osd_border_color) : BlackPixel(dpy, screen);
    attrs.background_pixel = WhitePixel(dpy, screen);
    attrs.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | PointerMotionMask;

    p->win = XCreateWindow(dpy, root, p->x, p->y,
                           (unsigned int)p->width, (unsigned int)p->height,
                           (unsigned int)bw, depth, InputOutput, vis,
                           CWOverrideRedirect | CWSaveUnder | CWColormap |
                           CWBackPixel | CWBorderPixel | CWEventMask,
                           &attrs);
    if (p->win == None) {
        p->target_win = None;
        return 0;
    }

    p->is_visible = 1;
    prompt_render(dpy, p);
    XMapRaised(dpy, p->win);
    XFlush(dpy);
    return 1;
}

void prompt_hide(Display *dpy, PromptDialog *p) {
    if (!p) return;
    if (dpy && p->has_kbd_grab) {
        XUngrabKeyboard(dpy, CurrentTime);
    }
    p->has_kbd_grab = 0;
    if (dpy && p->win != None) {
        XDestroyWindow(dpy, p->win);
    }
    p->win = None;
    p->is_visible = 0;
    p->target_win = None;
    p->selected = PROMPT_WAIT;
}

void prompt_select_step(Display *dpy, PromptDialog *p, int delta) {
    if (!p || !p->is_visible || delta == 0) return;
    int dir = (delta > 0) ? 1 : -1;
    PromptChoice next = (PromptChoice)((((int)p->selected + dir) % 2 + 2) % 2);
    if (next != p->selected) {
        p->selected = next;
        prompt_render(dpy, p);
    }
}

void prompt_activate_selected(Display *dpy, PromptDialog *p) {
    if (!p || !p->is_visible) return;
    Window target = p->target_win;
    PromptChoice choice = p->selected;
    PromptCallback cb = p->callback;
    void *ud = p->userdata;
    prompt_hide(dpy, p);
    if (cb) cb(target, choice, ud);
}

int prompt_handle_event(Display *dpy, PromptDialog *p, const XEvent *ev) {
    if (!p || !p->is_visible || !ev) return 0;

    switch (ev->type) {
        case Expose:
            if (ev->xexpose.window == p->win) {
                prompt_render(dpy, p);
                return 1;
            }
            return 0;
        case MotionNotify:
            if (ev->xmotion.window == p->win) {
                PromptChoice next = p->selected;
                if (point_in_rect(ev->xmotion.x, ev->xmotion.y,
                                  p->wait_x, p->wait_y, p->wait_w, p->wait_h)) {
                    next = PROMPT_WAIT;
                } else if (point_in_rect(ev->xmotion.x, ev->xmotion.y,
                                         p->kill_x, p->kill_y, p->kill_w, p->kill_h)) {
                    next = PROMPT_KILL;
                }
                if (next != p->selected) {
                    p->selected = next;
                    prompt_render(dpy, p);
                }
                return 1;
            }
            return 0;
        case ButtonPress:
            if (ev->xbutton.window == p->win) {
                if (ev->xbutton.button == Button1) {
                    if (point_in_rect(ev->xbutton.x, ev->xbutton.y,
                                      p->wait_x, p->wait_y, p->wait_w, p->wait_h)) {
                        p->selected = PROMPT_WAIT;
                        prompt_activate_selected(dpy, p);
                    } else if (point_in_rect(ev->xbutton.x, ev->xbutton.y,
                                             p->kill_x, p->kill_y, p->kill_w, p->kill_h)) {
                        p->selected = PROMPT_KILL;
                        prompt_activate_selected(dpy, p);
                    }
                }
                return 1;
            }
            return 0;
        case KeyPress: {
            if ((ev->xkey.state & (Mod1Mask | Mod4Mask | ControlMask)) != 0) {
                return 0;
            }
            XKeyEvent ke = ev->xkey;
            KeySym sym = XLookupKeysym(&ke, 0);
            if (sym == XK_Left || sym == XK_Up || sym == XK_ISO_Left_Tab) {
                prompt_select_step(dpy, p, -1);
                return 1;
            }
            if (sym == XK_Right || sym == XK_Down || sym == XK_Tab) {
                prompt_select_step(dpy, p, 1);
                return 1;
            }
            if (sym == XK_Return || sym == XK_KP_Enter || sym == XK_space) {
                prompt_activate_selected(dpy, p);
                return 1;
            }
            if (sym == XK_Escape) {
                p->selected = PROMPT_WAIT;
                prompt_activate_selected(dpy, p);
                return 1;
            }
            return 0;
        }
        default:
            return 0;
    }
}
