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

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void draw_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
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
            if (!app->icon_surface && c->icon_surface) {
                app->icon_surface = cairo_surface_reference(c->icon_surface);
                app->owns_icon_surface = 1;
            }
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
            if (c->icon_surface) {
                app->icon_surface = cairo_surface_reference(c->icon_surface);
                app->owns_icon_surface = 1;
            }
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
    at->width = count * ALTTAB_ITEM_WIDTH + ALTTAB_PADDING_X * 2;
    at->height = ALTTAB_ITEM_HEIGHT + ALTTAB_PADDING_Y * 2;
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

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // Background HUD frame with frosted glass aesthetics
    cairo_set_source_rgba(cr, 0.08, 0.11, 0.17, 0.90);
    draw_rounded_rect(cr, 0.5, 0.5, at->width - 1.0, at->height - 1.0, 16.0);
    cairo_fill_preserve(cr);

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // Render items
    for (int i = 0; i < at->app_count; i++) {
        const AltTabApp *app = &at->apps[i];
        double ix = ALTTAB_PADDING_X + i * ALTTAB_ITEM_WIDTH;
        double iy = ALTTAB_PADDING_Y;
        double iw = ALTTAB_ITEM_WIDTH;
        double ih = ALTTAB_ITEM_HEIGHT;

        int is_selected = (i == at->selected_idx);
        if (is_selected) {
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
            draw_rounded_rect(cr, ix + 4.0, iy + 4.0, iw - 8.0, ih - 8.0, 12.0);
            cairo_fill_preserve(cr);

            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.35);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);
        }

        // Draw icon
        double icon_size = 36.0;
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
                cairo_paint(cr);
            }
            cairo_restore(cr);
        } else {
            // Fallback app square with initial
            cairo_set_source_rgba(cr, 0.22, 0.35, 0.55, 0.85);
            draw_rounded_rect(cr, icon_x, icon_y, icon_size, icon_size, 8.0);
            cairo_fill(cr);

            char initial[2] = {app->app_name[0] ? app->app_name[0] : 'A', '\0'};
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 18.0);
            cairo_text_extents_t te;
            cairo_text_extents(cr, initial, &te);
            cairo_move_to(cr, icon_x + (icon_size - te.width) / 2.0 - te.x_bearing,
                          icon_y + (icon_size - te.height) / 2.0 - te.y_bearing);
            cairo_show_text(cr, initial);
        }

        // Window indicator dots row
        int dots = app->win_count;
        if (dots > ALTTAB_MAX_DOTS) dots = ALTTAB_MAX_DOTS;
        int active_dot = (app->selected_win >= 0 && app->selected_win < dots)
                         ? app->selected_win : (dots > 0 ? dots - 1 : 0);
        if (dots > 0) {
            double dot_r = 2.5;
            double dot_gap = 3.5;
            double total_dots_w = dots * (dot_r * 2.0) + (dots - 1) * dot_gap;
            double dot_x = ix + (iw - total_dots_w) / 2.0 + dot_r;
            double dot_y = icon_y + icon_size + 9.0;

            for (int d = 0; d < dots; d++) {
                double r = dot_r;
                if (is_selected && d == active_dot) {
                    cairo_set_source_rgba(cr, 0.35, 0.85, 1.0, 1.0);
                    r = dot_r + 0.8;
                } else if (is_selected) {
                    cairo_set_source_rgba(cr, 0.72, 0.78, 0.88, 0.45);
                } else {
                    cairo_set_source_rgba(cr, 0.72, 0.78, 0.88, 0.65);
                }
                cairo_arc(cr, dot_x + d * (dot_r * 2.0 + dot_gap), dot_y, r, 0, 2.0 * M_PI);
                cairo_fill(cr);
            }
        }

        // App or active-window title
        cairo_set_source_rgba(cr, 0.90, 0.93, 0.98, is_selected ? 1.0 : 0.75);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, is_selected ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 11.0);

        int sel_w = (app->selected_win >= 0 && app->selected_win < ALTTAB_MAX_WINS_PER_APP) ? app->selected_win : 0;
        const char *raw_label = (is_selected && app->win_count > 1 && app->win_titles[sel_w][0] != '\0')
                                ? app->win_titles[sel_w] : app->app_name;

        char label[24];
        snprintf(label, sizeof(label), "%.*s", (int)(sizeof(label) - 1), raw_label);
        if (strlen(raw_label) >= sizeof(label)) {
            size_t cut = sizeof(label) - 4;
            while (cut > 0 && (((unsigned char)label[cut] & 0xC0u) == 0x80u)) {
                cut--;
            }
            memcpy(label + cut, "...", 4);
        }

        cairo_text_extents_t te;
        cairo_text_extents(cr, label, &te);
        double tx = ix + (iw - te.width) / 2.0 - te.x_bearing;
        double ty = iy + ih - 10.0;
        cairo_move_to(cr, tx, ty);
        cairo_show_text(cr, label);
    }

    cairo_destroy(cr);
}

void alttab_show(Display *dpy, AltTab *at, int screen_w, int screen_h) {
    if (!at || !dpy || at->app_count <= 0) return;

    alttab_calculate_geometry(at, screen_w, screen_h);

    if (!at->win) {
        XSetWindowAttributes wa;
        memset(&wa, 0, sizeof(wa));
        wa.override_redirect = True;
        wa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask;

        at->win = XCreateWindow(dpy, DefaultRootWindow(dpy),
                                at->x, at->y, (unsigned int)at->width, (unsigned int)at->height, 0,
                                CopyFromParent, InputOutput, CopyFromParent,
                                CWOverrideRedirect | CWEventMask, &wa);
        if (at->win == None) return;
    } else {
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
