// this for MUZU made in 2026-10-22 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include "alttab.h"
#include "theme.h"

void alttab_init(Display *dpy, AltTab *at, const GtkTheme *theme) {
    (void)dpy;
    if (!at) return;
    memset(at, 0, sizeof(AltTab));
    at->theme = theme;
}

void alttab_set_theme(AltTab *at, const GtkTheme *theme) {
    if (!at) return;
    at->theme = theme;
}

void alttab_set_ob_theme(AltTab *at, RrTheme *ob_theme) {
    if (!at) return;
    at->ob_theme = ob_theme;
}

static void sanitize_app_name(const char *raw, char *out, size_t out_sz) {
    if (!raw || !out || out_sz == 0) return;
    size_t i = 0;
    while (raw[i] && i + 1 < out_sz) {
        if (raw[i] == '-' || raw[i] == ':') break;
        out[i] = raw[i];
        i++;
    }
    while (i > 0 && (out[i - 1] == ' ' || out[i - 1] == '\t' || (out[i - 1] >= '0' && out[i - 1] <= '9'))) {
        i--;
    }
    out[i] = '\0';
    if (out[0] == '\0') snprintf(out, out_sz, "Application");
}

static void alttab_release_apps(AltTab *at, int free_array) {
    if (!at) return;
    if (at->apps) {
        for (int i = 0; i < at->app_count; i++) {
            if (at->apps[i].owns_icon && at->apps[i].icon_data) {
                free(at->apps[i].icon_data);
            }
            at->apps[i].icon_data = NULL;
            at->apps[i].icon_w = at->apps[i].icon_h = at->apps[i].owns_icon = 0;
        }
        if (free_array) {
            free(at->apps);
            at->apps = NULL;
            at->app_capacity = 0;
        }
    }
    at->app_count = 0;
    at->selected_idx = 0;
}

static int alttab_ensure_capacity(AltTab *at, int needed) {
    if (!at || needed <= 0) return 0;
    if (needed > ALTTAB_MAX_APPS) needed = ALTTAB_MAX_APPS;
    if (at->apps && at->app_capacity >= needed) return 1;
    int new_cap = (at->app_capacity > 0) ? at->app_capacity * 2 : 8;
    if (new_cap < needed) new_cap = needed;
    if (new_cap > ALTTAB_MAX_APPS) new_cap = ALTTAB_MAX_APPS;
    AltTabApp *grown = realloc(at->apps, (size_t)new_cap * sizeof(AltTabApp));
    if (!grown) return 0;
    at->apps = grown;
    at->app_capacity = new_cap;
    return 1;
}

uint32_t *alttab_load_icon(Display *dpy, Window win, int target_size, int *out_w, int *out_h) {
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (!dpy || win == None || target_size <= 0) return NULL;
    static Display *s_icon_dpy = NULL;
    static Atom s_icon_atom = None;
    if (s_icon_dpy != dpy) {
        s_icon_dpy = dpy;
        s_icon_atom = XInternAtom(dpy, "_NET_WM_ICON", False);
    }
    if (s_icon_atom == None) return NULL;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, win, s_icon_atom, 0, 65536, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop) != Success ||
        !prop || actual_type != XA_CARDINAL || actual_format != 32 || nitems < 3) {
        if (prop) XFree(prop);
        return NULL;
    }

    const unsigned long *data = (const unsigned long *)prop;
    unsigned long pos = 0;
    const unsigned long *best_pixels = NULL;
    int best_w = 0, best_h = 0, best_score = 0;

    while (pos + 2 <= nitems) {
        unsigned long w = data[pos], h = data[pos + 1];
        if (w == 0 || h == 0 || w > 512 || h > 512) break;
        unsigned long count = w * h;
        if (count > nitems - (pos + 2)) break;
        int diff = abs((int)w - target_size) + abs((int)h - target_size);
        int score = diff * 2 + (((int)w < target_size || (int)h < target_size) ? 1 : 0);
        if (!best_pixels || score < best_score) {
            best_pixels = data + pos + 2;
            best_w = (int)w;
            best_h = (int)h;
            best_score = score;
        }
        pos += 2 + count;
    }

    uint32_t *out = NULL;
    if (best_pixels && best_w > 0 && best_h > 0) {
        size_t total = (size_t)best_w * (size_t)best_h;
        out = malloc(total * sizeof(uint32_t));
        if (out) {
            /* _NET_WM_ICON is already unpremultiplied ARGB32, matching RrPixel32. */
            for (size_t i = 0; i < total; i++) out[i] = (uint32_t)(best_pixels[i] & 0xFFFFFFFFu);
            if (out_w) *out_w = best_w;
            if (out_h) *out_h = best_h;
        }
    }
    XFree(prop);
    return out;
}

static void alttab_ensure_app_icon(Display *dpy, AltTabApp *app, Client *c) {
    if (!app || app->icon_data) return;
    if (c && c->icon_data && c->icon_w > 0 && c->icon_h > 0) {
        app->icon_data = c->icon_data;
        app->icon_w = c->icon_w;
        app->icon_h = c->icon_h;
        app->owns_icon = 0;
        return;
    }
    if (dpy && c && c->win != None) {
        int iw = 0, ih = 0;
        uint32_t *loaded = alttab_load_icon(dpy, c->win, ALTTAB_ICON_SIZE, &iw, &ih);
        if (loaded) {
            app->icon_data = loaded;
            app->icon_w = iw;
            app->icon_h = ih;
            app->owns_icon = 1;
        }
    }
}

void alttab_populate_workspace(Display *dpy, AltTab *at, Client *clients, int workspace) {
    if (!at) return;
    alttab_release_apps(at, 0);

    for (Client *c = clients; c; c = c->next) {
        if (workspace >= 0 && !c->is_sticky && c->workspace != workspace) continue;
        char cls[128] = {0}, name[128] = {0};

        if (dpy && c->win) {
            XClassHint hint = {0};
            if (XGetClassHint(dpy, c->win, &hint)) {
                if (hint.res_class) strncpy(cls, hint.res_class, sizeof(cls) - 1);
                if (hint.res_name) strncpy(name, hint.res_name, sizeof(name) - 1);
                if (hint.res_class) XFree(hint.res_class);
                if (hint.res_name) XFree(hint.res_name);
            }
        }
        if (cls[0] == '\0') sanitize_app_name(c->title, cls, sizeof(cls));
        if (name[0] == '\0') snprintf(name, sizeof(name), "%s", cls);

        int found = -1;
        for (int i = 0; i < at->app_count; i++) {
            if (strcasecmp(at->apps[i].app_class, cls) == 0) { found = i; break; }
        }
        if (found >= 0) {
            AltTabApp *app = &at->apps[found];
            if (app->win_count < ALTTAB_MAX_WINS_PER_APP) {
                app->wins[app->win_count] = c->win;
                snprintf(app->win_titles[app->win_count], sizeof(app->win_titles[0]),
                         "%.*s", (int)(sizeof(app->win_titles[0]) - 1), c->title);
            }
            app->win_count++;
            alttab_ensure_app_icon(dpy, app, c);
        } else if (at->app_count < ALTTAB_MAX_APPS && alttab_ensure_capacity(at, at->app_count + 1)) {
            AltTabApp *app = &at->apps[at->app_count++];
            memset(app, 0, sizeof(AltTabApp));
            snprintf(app->app_class, sizeof(app->app_class), "%s", cls);
            snprintf(app->app_name, sizeof(app->app_name), "%s", name);
            app->wins[0] = c->win;
            snprintf(app->win_titles[0], sizeof(app->win_titles[0]),
                     "%.*s", (int)(sizeof(app->win_titles[0]) - 1), c->title);
            app->win_count = 1;
            alttab_ensure_app_icon(dpy, app, c);
        }
    }
}

void alttab_populate(Display *dpy, AltTab *at, Client *clients) {
    alttab_populate_workspace(dpy, at, clients, -1);
}

void alttab_calculate_geometry(AltTab *at, int screen_w, int screen_h) {
    if (!at) return;
    int count = (at->app_count > 0) ? at->app_count : 1;
    int max_w = (screen_w > 0) ? (int)((double)screen_w * ALTTAB_MAX_RATIO) : (count * ALTTAB_ITEM_WIDTH + ALTTAB_PADDING_X * 2);
    int max_cols = (max_w - ALTTAB_PADDING_X * 2) / ALTTAB_ITEM_WIDTH;
    if (max_cols < 1) max_cols = 1;
    int cols = (count < max_cols) ? count : max_cols;
    int rows = (count + cols - 1) / cols;
    at->cols = cols;
    at->rows = rows;
    at->width = cols * ALTTAB_ITEM_WIDTH + ALTTAB_PADDING_X * 2;
    if (at->width < 280 && max_w >= 280) at->width = 280;
    at->height = rows * ALTTAB_ITEM_HEIGHT + ALTTAB_LABEL_HEIGHT + ALTTAB_PADDING_Y * 2;
    at->x = (screen_w - at->width) / 2;
    at->y = (screen_h - at->height) / 2;
}

void alttab_select_next(AltTab *at) {
    if (at && at->app_count > 0) at->selected_idx = (at->selected_idx + 1) % at->app_count;
}

void alttab_select_prev(AltTab *at) {
    if (at && at->app_count > 0) at->selected_idx = (at->selected_idx - 1 + at->app_count) % at->app_count;
}

static int app_stored_wins(const AltTabApp *app) {
    if (!app || app->win_count <= 0) return 0;
    return (app->win_count < ALTTAB_MAX_WINS_PER_APP) ? app->win_count : ALTTAB_MAX_WINS_PER_APP;
}

void alttab_select_next_win(AltTab *at) {
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) return;
    int n = app_stored_wins(&at->apps[at->selected_idx]);
    if (n > 0) at->apps[at->selected_idx].selected_win = (at->apps[at->selected_idx].selected_win + 1) % n;
}

void alttab_select_prev_win(AltTab *at) {
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) return;
    int n = app_stored_wins(&at->apps[at->selected_idx]);
    if (n > 0) at->apps[at->selected_idx].selected_win = (at->apps[at->selected_idx].selected_win - 1 + n) % n;
}

void alttab_select_window(AltTab *at, Window win) {
    if (!at || !at->apps || win == None) return;
    for (int i = 0; i < at->app_count; i++) {
        int n = app_stored_wins(&at->apps[i]);
        for (int j = 0; j < n; j++) {
            if (at->apps[i].wins[j] == win) {
                at->selected_idx = i;
                at->apps[i].selected_win = j;
                return;
            }
        }
    }
}

Window alttab_get_selected_window(const AltTab *at) {
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) return None;
    const AltTabApp *app = &at->apps[at->selected_idx];
    int n = app_stored_wins(app);
    if (n <= 0) return None;
    int widx = (app->selected_win >= 0 && app->selected_win < n) ? app->selected_win : 0;
    return app->wins[widx];
}

static void paint_copy(Display *dpy, RrAppearance *a, int w, int h,
                       Pixmap dst, GC gc, int dx, int dy) {
    if (!a || w <= 0 || h <= 0) return;
    Pixmap oldp = RrPaintPixmap(a, w, h);
    if (a->pixmap != None) XCopyArea(dpy, a->pixmap, dst, gc, 0, 0, (unsigned int)w, (unsigned int)h, dx, dy);
    if (oldp != None) XFreePixmap(dpy, oldp);
}

void alttab_render(Display *dpy, AltTab *at) {
    if (!dpy || !at || at->win == None || !at->apps || at->width <= 0 || at->height <= 0) return;

    RrTheme *t = at->ob_theme;
    if (!t || !t->inst || !t->osd_bg) {
        GtkTheme fb;
        const GtkTheme *gt = at->theme ? at->theme : (theme_load(&fb, "light"), &fb);
        XSetWindowBackground(dpy, at->win, theme_color_to_xpixel(dpy, gt->bg_surface, 0xf5f5f5UL));
        XSetWindowBorder(dpy, at->win, theme_color_to_xpixel(dpy, gt->border_color, 0x3d3d3dUL));
        XClearWindow(dpy, at->win);
        return;
    }

    int w = at->width, h = at->height;
    Pixmap canvas = XCreatePixmap(dpy, at->win, (unsigned int)w, (unsigned int)h, (unsigned int)RrDepth(t->inst));
    if (canvas == None) return;
    GC gc = XCreateGC(dpy, canvas, 0, NULL);
    if (!gc) { XFreePixmap(dpy, canvas); return; }

    paint_copy(dpy, t->osd_bg, w, h, canvas, gc, 0, 0);

    int cols = (at->cols > 0) ? at->cols : (at->app_count > 0 ? at->app_count : 1);
    int rows = (at->rows > 0) ? at->rows : 1;
    int grid_x0 = (w - cols * ALTTAB_ITEM_WIDTH) / 2;

    for (int i = 0; i < at->app_count; i++) {
        const AltTabApp *app = &at->apps[i];
        int row = i / cols, col = i % cols;
        int ix = grid_x0 + col * ALTTAB_ITEM_WIDTH;
        int iy = ALTTAB_PADDING_Y + row * ALTTAB_ITEM_HEIGHT;
        if (row == rows - 1) {
            int in_last = at->app_count - row * cols;
            if (in_last < cols) ix = (w - in_last * ALTTAB_ITEM_WIDTH) / 2 + col * ALTTAB_ITEM_WIDTH;
        }
        int is_sel = (i == at->selected_idx);
        int cell_x = ix + 5, cell_y = iy + 3;
        int cell_w = ALTTAB_ITEM_WIDTH - 10, cell_h = ALTTAB_ITEM_HEIGHT - 6;
        RrAppearance *cell_bg = is_sel ? t->osd_hilite_bg : t->osd_unhilite_bg;
        if (is_sel && cell_bg) {
            cell_bg->surface.parent = t->osd_bg;
            cell_bg->surface.parentx = cell_x;
            cell_bg->surface.parenty = cell_y;
            paint_copy(dpy, cell_bg, cell_w, cell_h, canvas, gc, cell_x, cell_y);
        }

        int icon_x = ix + (ALTTAB_ITEM_WIDTH - ALTTAB_ICON_SIZE) / 2;
        int icon_y = iy + 10;
        RrAppearance *par = (is_sel && cell_bg) ? cell_bg : t->osd_bg;
        int par_ix = (is_sel && cell_bg) ? (icon_x - cell_x) : icon_x;
        int par_iy = (is_sel && cell_bg) ? (icon_y - cell_y) : icon_y;

        if (app->icon_data && app->icon_w > 0 && app->icon_h > 0 && t->a_icon && t->a_icon->textures > 0) {
            t->a_icon->surface.parent = par;
            t->a_icon->surface.parentx = par_ix;
            t->a_icon->surface.parenty = par_iy;
            t->a_icon->texture[0].type = RR_TEXTURE_RGBA;
            t->a_icon->texture[0].data.rgba = (RrTextureRGBA){
                .width = app->icon_w, .height = app->icon_h,
                .alpha = is_sel ? 0xFF : 0xCC, .data = app->icon_data,
                .tx = 0, .ty = 0, .twidth = ALTTAB_ICON_SIZE, .theight = ALTTAB_ICON_SIZE
            };
            paint_copy(dpy, t->a_icon, ALTTAB_ICON_SIZE, ALTTAB_ICON_SIZE, canvas, gc, icon_x, icon_y);
            t->a_icon->texture[0].type = RR_TEXTURE_NONE;
            t->a_icon->texture[0].data.rgba.data = NULL;
        } else {
            RrAppearance *lbl = is_sel ? t->osd_hilite_label : t->osd_unhilite_label;
            if (lbl && lbl->textures > 0) {
                char initial[2] = { app->app_name[0] ? app->app_name[0] : 'A', '\0' };
                lbl->surface.parent = par;
                lbl->surface.parentx = par_ix;
                lbl->surface.parenty = par_iy;
                lbl->texture[0].type = RR_TEXTURE_TEXT;
                lbl->texture[0].data.text.string = initial;
                lbl->texture[0].data.text.maxwidth = ALTTAB_ICON_SIZE;
                lbl->texture[0].data.text.justify = RR_JUSTIFY_CENTER;
                paint_copy(dpy, lbl, ALTTAB_ICON_SIZE, ALTTAB_ICON_SIZE, canvas, gc, icon_x, icon_y);
                lbl->texture[0].data.text.string = NULL;
            }
        }

        int dots = app->win_count > ALTTAB_MAX_DOTS ? ALTTAB_MAX_DOTS : app->win_count;
        int active_dot = (app->selected_win >= 0 && app->selected_win < dots) ? app->selected_win : 0;
        if (dots > 1) {
            int step = 9, total_w = dots * step - 4;
            int dx = ix + (ALTTAB_ITEM_WIDTH - total_w) / 2;
            int dy = icon_y + ALTTAB_ICON_SIZE + 8;
            GC dot_hi = t->osd_border_color ? RrColorGC(t->osd_border_color) : gc;
            GC dot_lo = t->menu_sep_color ? RrColorGC(t->menu_sep_color) : gc;
            for (int d = 0; d < dots; d++) {
                int sz = (is_sel && d == active_dot) ? 6 : 4;
                XFillRectangle(dpy, canvas, (is_sel && d == active_dot) ? dot_hi : dot_lo,
                               dx + d * step, dy + (6 - sz) / 2, (unsigned int)sz, (unsigned int)sz);
            }
        }
    }

    if (at->selected_idx >= 0 && at->selected_idx < at->app_count) {
        const AltTabApp *sel = &at->apps[at->selected_idx];
        int sw = (sel->selected_win >= 0 && sel->selected_win < ALTTAB_MAX_WINS_PER_APP) ? sel->selected_win : 0;
        const char *win_title = sel->win_titles[sw][0] ? sel->win_titles[sw] : sel->app_name;
        int bar_y = h - ALTTAB_PADDING_Y - ALTTAB_LABEL_HEIGHT;
        if (t->menu_sep_color) {
            XFillRectangle(dpy, canvas, RrColorGC(t->menu_sep_color),
                           ALTTAB_PADDING_X, bar_y + 4, (unsigned int)(w - ALTTAB_PADDING_X * 2), 1);
        }
        char full_label[192];
        if (sel->win_count > 1) snprintf(full_label, sizeof(full_label), "%s  [%d/%d]", win_title, sw + 1, sel->win_count);
        else snprintf(full_label, sizeof(full_label), "%s", win_title);

        RrAppearance *lbl = t->osd_hilite_label;
        if (lbl && lbl->textures > 0) {
            int lw = w - ALTTAB_PADDING_X * 2 - 8, lh = ALTTAB_LABEL_HEIGHT - 8;
            lbl->surface.parent = t->osd_bg;
            lbl->surface.parentx = ALTTAB_PADDING_X + 4;
            lbl->surface.parenty = bar_y + 6;
            lbl->texture[0].type = RR_TEXTURE_TEXT;
            lbl->texture[0].data.text.string = full_label;
            lbl->texture[0].data.text.maxwidth = lw;
            lbl->texture[0].data.text.justify = RR_JUSTIFY_CENTER;
            paint_copy(dpy, lbl, lw, lh, canvas, gc, ALTTAB_PADDING_X + 4, bar_y + 6);
            lbl->texture[0].data.text.string = NULL;
        }
    }

    if (t->osd_border_color) XSetWindowBorder(dpy, at->win, RrColorPixel(t->osd_border_color));
    XSetWindowBackgroundPixmap(dpy, at->win, canvas);
    XClearWindow(dpy, at->win);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, canvas);
}

void alttab_show(Display *dpy, AltTab *at, int screen_w, int screen_h) {
    if (!at || !dpy || at->app_count <= 0) return;
    alttab_calculate_geometry(at, screen_w, screen_h);

    RrTheme *t = at->ob_theme;
    int bw = (t && t->obwidth > 0) ? t->obwidth : 1;
    Visual *vis = (t && t->inst) ? RrVisual(t->inst) : DefaultVisual(dpy, DefaultScreen(dpy));
    int depth = (t && t->inst) ? RrDepth(t->inst) : DefaultDepth(dpy, DefaultScreen(dpy));
    Colormap cmap = (t && t->inst) ? RrColormap(t->inst) : DefaultColormap(dpy, DefaultScreen(dpy));
    unsigned long bd = (t && t->osd_border_color) ? RrColorPixel(t->osd_border_color) : BlackPixel(dpy, DefaultScreen(dpy));

    if (!at->win) {
        XSetWindowAttributes wa = {
            .override_redirect = True, .colormap = cmap,
            .border_pixel = bd, .background_pixel = WhitePixel(dpy, DefaultScreen(dpy)),
            .event_mask = ExposureMask | KeyPressMask | KeyReleaseMask
        };
        at->win = XCreateWindow(dpy, DefaultRootWindow(dpy),
                                at->x, at->y, (unsigned int)at->width, (unsigned int)at->height,
                                (unsigned int)bw, depth, InputOutput, vis,
                                CWOverrideRedirect | CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &wa);
        if (at->win == None) return;
    } else {
        XMoveResizeWindow(dpy, at->win, at->x, at->y, (unsigned int)at->width, (unsigned int)at->height);
    }
    XMapRaised(dpy, at->win);
    at->is_visible = 1;
    alttab_render(dpy, at);
}

void alttab_hide(Display *dpy, AltTab *at) {
    if (!at) return;
    if (at->win && dpy) XUnmapWindow(dpy, at->win);
    alttab_release_apps(at, 1);
    at->is_visible = 0;
}

void alttab_cleanup(AltTab *at) {
    if (!at) return;
    alttab_release_apps(at, 1);
    at->win = None;
    at->is_visible = 0;
}
