// this for MUZU made in 2026-10-22 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <cairo/cairo-xlib.h>
#include "alttab.h"
#include "theme.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const GtkTheme *alttab_effective_theme(const AltTab *at, GtkTheme *fallback_buf) {
    if (at && at->theme) {
        return at->theme;
    }
    theme_load(fallback_buf, "light", "cairo");
    return fallback_buf;
}

static void draw_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    if (r <= 0.0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    if (r * 2.0 > w) r = w / 2.0;
    if (r * 2.0 > h) r = h / 2.0;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2.0, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2.0);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2.0, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3.0 * M_PI / 2.0);
    cairo_close_path(cr);
}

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

static void sanitize_app_name(const char *raw, char *out, size_t out_sz) {
    if (!raw || !out || out_sz == 0) return;
    size_t i = 0;
    while (raw[i] && i + 1 < out_sz) {
        if (raw[i] == '-' || raw[i] == ':') {
            // Cut off window title specifics (e.g. "Terminal - bash" -> "Terminal")
            break;
        }
        out[i] = raw[i];
        i++;
    }
    // Trim trailing whitespace and numbers (e.g. "Terminal 1" -> "Terminal")
    while (i > 0 && (out[i - 1] == ' ' || out[i - 1] == '\t' || (out[i - 1] >= '0' && out[i - 1] <= '9'))) {
        i--;
    }
    out[i] = '\0';
    if (out[0] == '\0') {
        snprintf(out, out_sz, "Application");
    }
}

static void alttab_release_apps(AltTab *at, int free_array) {
    if (!at) return;
    if (at->apps) {
        for (int i = 0; i < at->app_count; i++) {
            if (at->apps[i].icon_surface) {
                cairo_surface_destroy(at->apps[i].icon_surface);
                at->apps[i].icon_surface = NULL;
            }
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

static cairo_surface_t *alttab_load_net_wm_icon(Display *dpy, Window win, int target_size) {
    if (!dpy || win == None || target_size <= 0) return NULL;
    Atom icon_atom = XInternAtom(dpy, "_NET_WM_ICON", False);
    if (icon_atom == None) return NULL;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, win, icon_atom, 0, 65536, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop) != Success ||
        !prop || actual_type != XA_CARDINAL || actual_format != 32 || nitems < 3) {
        if (prop) XFree(prop);
        return NULL;
    }

    const unsigned long *data = (const unsigned long *)prop;
    unsigned long pos = 0;
    const unsigned long *best_pixels = NULL;
    int best_w = 0, best_h = 0;
    int best_score = 0;

    while (pos + 2 <= nitems) {
        unsigned long w = data[pos];
        unsigned long h = data[pos + 1];
        if (w == 0 || h == 0 || w > 512 || h > 512) break;
        unsigned long count = w * h;
        if (count > nitems - (pos + 2)) break;

        int diff = abs((int)w - target_size) + abs((int)h - target_size);
        /* Prefer icons >= target_size slightly on ties so downscaling stays crisp */
        int score = diff * 2 + (((int)w < target_size || (int)h < target_size) ? 1 : 0);
        if (!best_pixels || score < best_score) {
            best_pixels = data + pos + 2;
            best_w = (int)w;
            best_h = (int)h;
            best_score = score;
        }
        pos += 2 + count;
    }

    cairo_surface_t *surf = NULL;
    if (best_pixels && best_w > 0 && best_h > 0) {
        surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, best_w, best_h);
        if (surf && cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS) {
            unsigned char *dst = cairo_image_surface_get_data(surf);
            int stride = cairo_image_surface_get_stride(surf);
            for (int y = 0; y < best_h; y++) {
                unsigned int *row = (unsigned int *)(dst + (size_t)y * (size_t)stride);
                for (int x = 0; x < best_w; x++) {
                    unsigned long px = best_pixels[(size_t)y * (size_t)best_w + (size_t)x];
                    unsigned int a = (unsigned int)((px >> 24) & 0xFFu);
                    unsigned int r = (unsigned int)((px >> 16) & 0xFFu);
                    unsigned int g = (unsigned int)((px >> 8) & 0xFFu);
                    unsigned int b = (unsigned int)(px & 0xFFu);
                    /* Cairo ARGB32 expects premultiplied alpha */
                    r = (r * a + 127u) / 255u;
                    g = (g * a + 127u) / 255u;
                    b = (b * a + 127u) / 255u;
                    row[x] = (a << 24) | (r << 16) | (g << 8) | b;
                }
            }
            cairo_surface_mark_dirty(surf);
        } else if (surf) {
            cairo_surface_destroy(surf);
            surf = NULL;
        }
    }

    XFree(prop);
    return surf;
}

static void alttab_ensure_app_icon(Display *dpy, AltTabApp *app, Client *c) {
    if (!app || app->icon_surface) return;
    if (c && c->icon_surface) {
        app->icon_surface = cairo_surface_reference(c->icon_surface);
        app->owns_icon_surface = 1;
        return;
    }
    if (dpy && c && c->win != None) {
        cairo_surface_t *loaded = alttab_load_net_wm_icon(dpy, c->win, ALTTAB_ICON_SIZE);
        if (loaded) {
            app->icon_surface = loaded;
            app->owns_icon_surface = 1;
        }
    }
}

void alttab_populate_workspace(Display *dpy, AltTab *at, Client *clients, int workspace) {
    if (!at) return;
    alttab_release_apps(at, 0);

    for (Client *c = clients; c; c = c->next) {
        if (workspace >= 0 && !c->is_sticky && c->workspace != workspace) continue;
        char cls[128] = {0};
        char name[128] = {0};

        if (dpy && c->win) {
            XClassHint hint = {0};
            if (XGetClassHint(dpy, c->win, &hint)) {
                if (hint.res_class) strncpy(cls, hint.res_class, sizeof(cls) - 1);
                if (hint.res_name) strncpy(name, hint.res_name, sizeof(name) - 1);
                if (hint.res_class) XFree(hint.res_class);
                if (hint.res_name) XFree(hint.res_name);
            }
        }

        if (cls[0] == '\0') {
            sanitize_app_name(c->title, cls, sizeof(cls));
        }
        if (name[0] == '\0') {
            snprintf(name, sizeof(name), "%s", cls);
        }

        // Check if this application class already exists in at->apps
        int found = -1;
        for (int i = 0; i < at->app_count; i++) {
            if (strcasecmp(at->apps[i].app_class, cls) == 0) {
                found = i;
                break;
            }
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
            AltTabApp *app = &at->apps[at->app_count];
            memset(app, 0, sizeof(AltTabApp));
            snprintf(app->app_class, sizeof(app->app_class), "%s", cls);
            snprintf(app->app_name, sizeof(app->app_name), "%s", name);
            app->wins[0] = c->win;
            snprintf(app->win_titles[0], sizeof(app->win_titles[0]),
                     "%.*s", (int)(sizeof(app->win_titles[0]) - 1), c->title);
            app->win_count = 1;
            app->selected_win = 0;
            alttab_ensure_app_icon(dpy, app, c);
            at->app_count++;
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
    /* Keep bottom label banner comfortably wide even for a single window (xfwm4 tabwin feel) */
    if (at->width < 280 && max_w >= 280) {
        at->width = 280;
    }
    at->height = rows * ALTTAB_ITEM_HEIGHT + ALTTAB_LABEL_HEIGHT + ALTTAB_PADDING_Y * 2;
    at->x = (screen_w - at->width) / 2;
    at->y = (screen_h - at->height) / 2;
}

void alttab_select_next(AltTab *at) {
    if (!at || at->app_count <= 0) return;
    at->selected_idx = (at->selected_idx + 1) % at->app_count;
}

void alttab_select_prev(AltTab *at) {
    if (!at || at->app_count <= 0) return;
    at->selected_idx = (at->selected_idx - 1 + at->app_count) % at->app_count;
}

static int app_stored_wins(const AltTabApp *app) {
    if (!app || app->win_count <= 0) return 0;
    return (app->win_count < ALTTAB_MAX_WINS_PER_APP) ? app->win_count : ALTTAB_MAX_WINS_PER_APP;
}

void alttab_select_next_win(AltTab *at) {
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) return;
    AltTabApp *app = &at->apps[at->selected_idx];
    int n = app_stored_wins(app);
    if (n <= 0) return;
    app->selected_win = (app->selected_win + 1) % n;
}

void alttab_select_prev_win(AltTab *at) {
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) return;
    AltTabApp *app = &at->apps[at->selected_idx];
    int n = app_stored_wins(app);
    if (n <= 0) return;
    app->selected_win = (app->selected_win - 1 + n) % n;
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
    if (!at || !at->apps || at->app_count <= 0 || at->selected_idx < 0 || at->selected_idx >= at->app_count) {
        return None;
    }
    const AltTabApp *app = &at->apps[at->selected_idx];
    int n = app_stored_wins(app);
    if (n <= 0) {
        return None;
    }
    int widx = (app->selected_win >= 0 && app->selected_win < n) ? app->selected_win : 0;
    return app->wins[widx];
}

void alttab_render(Display *dpy, AltTab *at) {
    (void)dpy;
    if (!at || !at->surface || !at->apps) return;

    cairo_t *cr = cairo_create(at->surface);
    if (!cr) return;

    GtkTheme fallback;
    const GtkTheme *theme = alttab_effective_theme(at, &fallback);
    const char *font_family = (theme->font_family[0] != '\0') ? theme->font_family : "Sans";
    double card_r = (theme->corner_radius > 0.0) ? theme->corner_radius : 0.0;

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    /* Theme-driven tabwin container */
    cairo_set_source_rgba(cr, theme->bg_surface.r, theme->bg_surface.g,
                          theme->bg_surface.b, theme->bg_surface.a);
    draw_rounded_rect(cr, 0.5, 0.5, at->width - 1.0, at->height - 1.0, card_r);
    cairo_fill_preserve(cr);

    cairo_set_source_rgba(cr, theme->border_color.r, theme->border_color.g,
                          theme->border_color.b, theme->border_color.a);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    int cols = (at->cols > 0) ? at->cols : ((at->app_count > 0) ? at->app_count : 1);
    int rows = (at->rows > 0) ? at->rows : 1;
    double grid_w = (double)cols * ALTTAB_ITEM_WIDTH;
    double grid_x0 = ((double)at->width - grid_w) / 2.0;

    for (int i = 0; i < at->app_count; i++) {
        const AltTabApp *app = &at->apps[i];
        int row = i / cols;
        int col = i % cols;
        double ix = grid_x0 + col * ALTTAB_ITEM_WIDTH;
        double iy = ALTTAB_PADDING_Y + row * ALTTAB_ITEM_HEIGHT;
        double iw = ALTTAB_ITEM_WIDTH;
        double ih = ALTTAB_ITEM_HEIGHT;

        /* Center partial final row horizontally like xfwm4 tabwin */
        if (row == rows - 1) {
            int in_last = at->app_count - row * cols;
            if (in_last < cols) {
                ix = ((double)at->width - (double)in_last * ALTTAB_ITEM_WIDTH) / 2.0 + col * ALTTAB_ITEM_WIDTH;
            }
        }

        int is_selected = (i == at->selected_idx);
        if (is_selected) {
            cairo_set_source_rgba(cr, theme->hover_bg.r, theme->hover_bg.g,
                                  theme->hover_bg.b, theme->hover_bg.a);
            draw_rounded_rect(cr, ix + 5.0, iy + 3.0, iw - 10.0, ih - 6.0, card_r);
            cairo_fill_preserve(cr);

            cairo_set_source_rgba(cr, theme->accent_color.r, theme->accent_color.g,
                                  theme->accent_color.b, theme->accent_color.a);
            cairo_set_line_width(cr, 1.5);
            cairo_stroke(cr);
        }

        /* 48x48 icon (matching xfwm4 WIN_ICON_SIZE) */
        double icon_size = (double)ALTTAB_ICON_SIZE;
        double icon_x = ix + (iw - icon_size) / 2.0;
        double icon_y = iy + 10.0;

        if (app->icon_surface) {
            cairo_save(cr);
            int sw = cairo_image_surface_get_width(app->icon_surface);
            int sh = cairo_image_surface_get_height(app->icon_surface);
            if (sw > 0 && sh > 0) {
                cairo_translate(cr, icon_x, icon_y);
                cairo_scale(cr, icon_size / sw, icon_size / sh);
                cairo_set_source_surface(cr, app->icon_surface, 0, 0);
                cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
                cairo_paint_with_alpha(cr, is_selected ? 1.0 : 0.80);
            }
            cairo_restore(cr);
        } else {
            cairo_set_source_rgba(cr, theme->panel_bg.r, theme->panel_bg.g,
                                  theme->panel_bg.b, is_selected ? 1.0 : 0.85);
            draw_rounded_rect(cr, icon_x, icon_y, icon_size, icon_size, card_r);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, theme->border_color.r, theme->border_color.g,
                                  theme->border_color.b, theme->border_color.a);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);

            char initial[2] = {app->app_name[0] ? app->app_name[0] : 'A', '\0'};
            cairo_set_source_rgba(cr, theme->fg_color.r, theme->fg_color.g,
                                  theme->fg_color.b, is_selected ? 1.0 : 0.85);
            cairo_select_font_face(cr, font_family, CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 22.0);
            cairo_text_extents_t te;
            cairo_text_extents(cr, initial, &te);
            cairo_move_to(cr, icon_x + (icon_size - te.width) / 2.0 - te.x_bearing,
                          icon_y + (icon_size - te.height) / 2.0 - te.y_bearing);
            cairo_show_text(cr, initial);
        }

        /* Compact window indicator dots under icon for grouped windows */
        int dots = app->win_count;
        if (dots > ALTTAB_MAX_DOTS) dots = ALTTAB_MAX_DOTS;
        int active_dot = (app->selected_win >= 0 && app->selected_win < dots)
                         ? app->selected_win : (dots > 0 ? dots - 1 : 0);
        if (dots > 1) {
            double dot_r = 2.4;
            double dot_gap = 4.0;
            double total_dots_w = dots * (dot_r * 2.0) + (dots - 1) * dot_gap;
            double dot_x = ix + (iw - total_dots_w) / 2.0 + dot_r;
            double dot_y = icon_y + icon_size + 11.0;

            for (int d = 0; d < dots; d++) {
                double r = dot_r;
                if (is_selected && d == active_dot) {
                    cairo_set_source_rgba(cr, theme->accent_color.r, theme->accent_color.g,
                                          theme->accent_color.b, 1.0);
                    r = dot_r + 0.8;
                } else {
                    cairo_set_source_rgba(cr, theme->fg_color.r, theme->fg_color.g,
                                          theme->fg_color.b, is_selected ? 0.55 : 0.35);
                }
                cairo_arc(cr, dot_x + d * (dot_r * 2.0 + dot_gap), dot_y, r, 0, 2.0 * M_PI);
                cairo_fill(cr);
            }
        }
    }

    /* Full-width bottom active window title banner (xfwm4 tabwin signature element) */
    if (at->selected_idx >= 0 && at->selected_idx < at->app_count) {
        const AltTabApp *sel = &at->apps[at->selected_idx];
        int sel_w = (sel->selected_win >= 0 && sel->selected_win < ALTTAB_MAX_WINS_PER_APP) ? sel->selected_win : 0;
        const char *win_title = (sel->win_titles[sel_w][0] != '\0') ? sel->win_titles[sel_w] : sel->app_name;

        double bar_y = (double)at->height - ALTTAB_PADDING_Y - ALTTAB_LABEL_HEIGHT;
        cairo_set_source_rgba(cr, theme->separator_color.r, theme->separator_color.g,
                              theme->separator_color.b, theme->separator_color.a);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, ALTTAB_PADDING_X, bar_y + 4.0);
        cairo_line_to(cr, at->width - ALTTAB_PADDING_X, bar_y + 4.0);
        cairo_stroke(cr);

        char full_label[192];
        if (sel->win_count > 1) {
            snprintf(full_label, sizeof(full_label), "%s  [%d/%d]", win_title, sel_w + 1, sel->win_count);
        } else {
            snprintf(full_label, sizeof(full_label), "%s", win_title);
        }

        cairo_select_font_face(cr, font_family, CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13.0);
        cairo_text_extents_t te;
        double max_label_w = (double)at->width - ALTTAB_PADDING_X * 2.0 - 8.0;

        char shown[192];
        snprintf(shown, sizeof(shown), "%s", full_label);
        cairo_text_extents(cr, shown, &te);
        while (te.width > max_label_w && strlen(shown) > 6) {
            size_t len = strlen(shown);
            size_t cut = len - 4;
            while (cut > 0 && (((unsigned char)shown[cut] & 0xC0u) == 0x80u)) {
                cut--;
            }
            if (cut == 0) break;
            memcpy(shown + cut, "...", 4);
            cairo_text_extents(cr, shown, &te);
        }

        cairo_set_source_rgba(cr, theme->fg_color.r, theme->fg_color.g,
                              theme->fg_color.b, 1.0);
        double tx = ((double)at->width - te.width) / 2.0 - te.x_bearing;
        double ty = bar_y + 4.0 + (ALTTAB_LABEL_HEIGHT - 4.0 + te.height) / 2.0 - 2.0;
        cairo_move_to(cr, tx, ty);
        cairo_show_text(cr, shown);
    }

    cairo_destroy(cr);
}

void alttab_show(Display *dpy, AltTab *at, int screen_w, int screen_h) {
    if (!at || !dpy || at->app_count <= 0) return;

    alttab_calculate_geometry(at, screen_w, screen_h);

    GtkTheme fallback;
    const GtkTheme *theme = alttab_effective_theme(at, &fallback);
    unsigned long bg_pixel = theme_color_to_xpixel(dpy, theme->bg_surface, 0xf5f5f5UL);

    if (!at->win) {
        XSetWindowAttributes wa;
        memset(&wa, 0, sizeof(wa));
        wa.override_redirect = True;
        wa.background_pixel = bg_pixel;
        wa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask;

        at->win = XCreateWindow(dpy, DefaultRootWindow(dpy),
                                at->x, at->y, (unsigned int)at->width, (unsigned int)at->height, 0,
                                CopyFromParent, InputOutput, CopyFromParent,
                                CWOverrideRedirect | CWBackPixel | CWEventMask, &wa);
        if (at->win == None) return;
    } else {
        XSetWindowBackground(dpy, at->win, bg_pixel);
        XMoveResizeWindow(dpy, at->win, at->x, at->y, (unsigned int)at->width, (unsigned int)at->height);
    }

    if (!at->surface) {
        at->surface = cairo_xlib_surface_create(dpy, at->win,
                                                DefaultVisual(dpy, DefaultScreen(dpy)),
                                                at->width, at->height);
        if (at->surface && cairo_surface_status(at->surface) != CAIRO_STATUS_SUCCESS) {
            cairo_surface_destroy(at->surface);
            at->surface = NULL;
        }
        if (!at->surface) {
            at->is_visible = 0;
            return;
        }
    } else {
        cairo_xlib_surface_set_size(at->surface, at->width, at->height);
    }

    XMapRaised(dpy, at->win);
    at->is_visible = 1;
    alttab_render(dpy, at);
}

void alttab_hide(Display *dpy, AltTab *at) {
    if (!at) return;
    if (at->win && dpy) {
        XUnmapWindow(dpy, at->win);
    }
    if (at->surface) {
        cairo_surface_finish(at->surface);
        cairo_surface_destroy(at->surface);
        at->surface = NULL;
    }
    alttab_release_apps(at, 1);
    at->is_visible = 0;
}

void alttab_cleanup(AltTab *at) {
    if (!at) return;
    alttab_release_apps(at, 1);
    if (at->surface) {
        cairo_surface_finish(at->surface);
        cairo_surface_destroy(at->surface);
        at->surface = NULL;
    }
    at->win = None;
    at->is_visible = 0;
}
// Mom it fucking 591 line of alttab what da fuck?