// this for MUZU made in 2026-10-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>

#include "menu.h"
#include "text_render.h"
#include "theme.h"

#ifdef HAVE_GTK3
/*
 * GTK3 GtkMenu popup path adapted from xfwm4/src/menu.c
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * xfwm4 - (c) 2002-2011 Olivier Fourdan
 */
#include <gdk/gdk.h>
#include <gtk/gtk.h>

typedef struct {
    Menu *menu;
    int action_id;
} GtkMenuItemData;

static void gtk_menu_data_free(gpointer data, GClosure *closure) {
    (void)closure;
    free(data);
}

static void gtk_menu_item_activate_cb(GtkWidget *menuitem, gpointer data) {
    (void)menuitem;
    GtkMenuItemData *item_data = (GtkMenuItemData *)data;
    if (!item_data || !item_data->menu) return;
    Menu *menu = item_data->menu;
    menu->is_visible = 0;
    if (menu->callback) {
        menu->callback(item_data->action_id, menu->userdata);
    }
}

static void gtk_menu_deactivate_cb(GtkMenu *gmenu, gpointer data) {
    (void)gmenu;
    Menu *menu = (Menu *)data;
    if (!menu) return;
    menu->is_visible = 0;
}

static void menu_destroy_gtk(Menu *menu) {
    if (!menu || !menu->gtk_menu) return;
    gtk_widget_destroy(GTK_WIDGET(menu->gtk_menu));
    menu->gtk_menu = NULL;
}

static int menu_show_gtk(Menu *menu, int cursor_x, int cursor_y) {
    if (!menu) return 0;
    XErrorHandler prev_xerr = XSetErrorHandler(NULL);
    XSetErrorHandler(prev_xerr);
    int gtk_ok = gtk_init_check(NULL, NULL);
    if (prev_xerr != NULL) {
        XSetErrorHandler(prev_xerr);
    }
    if (!gtk_ok) return 0;

    menu_destroy_gtk(menu);

    const GtkTheme *theme = menu->theme;
    if (theme) {
        GtkSettings *settings = gtk_settings_get_default();
        if (settings) {
            g_object_set(settings,
                         "gtk-application-prefer-dark-theme",
                         (gboolean)(theme->is_dark ? TRUE : FALSE),
                         NULL);
            if (theme->theme_name[0] != '\0' &&
                strcmp(theme->theme_name, "muzuwm-dark") != 0 &&
                strcmp(theme->theme_name, "muzuwm-light") != 0) {
                g_object_set(settings, "gtk-theme-name", theme->theme_name, NULL);
            }
        }
    }

    GtkWidget *gmenu = gtk_menu_new();
    if (!gmenu) return 0;

    GtkCssProvider *prov = gtk_css_provider_new();
    if (prov) {
        if (theme) {
            char bg[16], fg[16], hbg[16], hfg[16], bd[16], sep[16];
            theme_color_to_hex(theme->bg_surface, bg, sizeof(bg));
            theme_color_to_hex(theme->fg_color, fg, sizeof(fg));
            theme_color_to_hex(theme->hover_bg, hbg, sizeof(hbg));
            theme_color_to_hex(theme->hover_fg, hfg, sizeof(hfg));
            theme_color_to_hex(theme->border_color, bd, sizeof(bd));
            theme_color_to_hex(theme->separator_color, sep, sizeof(sep));
            char css[512];
            snprintf(css, sizeof(css),
                     "menu { border-radius: 0px; background-color: %s; color: %s; border: 1px solid %s; }\n"
                     "menuitem { border-radius: 0px; color: %s; }\n"
                     "menuitem:hover { background-color: %s; color: %s; }\n"
                     "separator { background-color: %s; }\n",
                     bg, fg, bd, fg, hbg, hfg, sep);
            gtk_css_provider_load_from_data(prov, css, -1, NULL);
        } else {
            gtk_css_provider_load_from_data(prov,
                "menu, menuitem { border-radius: 0px; }", -1, NULL);
        }
        gtk_style_context_add_provider(gtk_widget_get_style_context(gmenu),
                                       GTK_STYLE_PROVIDER(prov),
                                       GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

    for (int i = 0; i < menu->item_count; i++) {
        if (menu->items[i].is_separator) {
            GtkWidget *sep = gtk_separator_menu_item_new();
            if (prov) {
                gtk_style_context_add_provider(gtk_widget_get_style_context(sep),
                                               GTK_STYLE_PROVIDER(prov),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            }
            gtk_menu_shell_append(GTK_MENU_SHELL(gmenu), sep);
        } else {
            GtkWidget *mi = gtk_menu_item_new_with_label(menu->items[i].label);
            if (prov) {
                gtk_style_context_add_provider(gtk_widget_get_style_context(mi),
                                               GTK_STYLE_PROVIDER(prov),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            }
            GtkMenuItemData *item_data = malloc(sizeof(GtkMenuItemData));
            if (item_data) {
                item_data->menu = menu;
                item_data->action_id = menu->items[i].action_id;
                g_signal_connect_data(G_OBJECT(mi), "activate",
                                      G_CALLBACK(gtk_menu_item_activate_cb),
                                      item_data, gtk_menu_data_free, 0);
            }
            gtk_menu_shell_append(GTK_MENU_SHELL(gmenu), mi);
        }
    }

    if (prov) {
        g_object_unref(prov);
    }

    g_signal_connect(G_OBJECT(gmenu), "deactivate",
                     G_CALLBACK(gtk_menu_deactivate_cb), menu);
    gtk_widget_show_all(gmenu);

    GdkScreen *gscreen = gdk_screen_get_default();
    GdkWindow *root_win = gscreen ? gdk_screen_get_root_window(gscreen) : NULL;
    if (!root_win) {
        gtk_widget_destroy(gmenu);
        return 0;
    }

    GdkEvent *event = gtk_get_current_event();
    if (event != NULL) {
        event = gdk_event_copy(event);
    } else {
        GdkSeat *seat = gdk_display_get_default_seat(gdk_window_get_display(root_win));
        GdkDevice *device = seat ? gdk_seat_get_pointer(seat) : NULL;
        event = gdk_event_new(GDK_BUTTON_PRESS);
        event->button.window = g_object_ref(root_win);
        event->button.time = GDK_CURRENT_TIME;
        event->button.x = event->button.x_root = (gdouble)cursor_x;
        event->button.y = event->button.y_root = (gdouble)cursor_y;
        event->button.button = 3;
        if (device) {
            gdk_event_set_device(event, device);
        }
    }

    GdkRectangle rect = { cursor_x, cursor_y, 1, 1 };
    gtk_menu_popup_at_rect(GTK_MENU(gmenu), root_win, &rect,
                           GDK_GRAVITY_NORTH_WEST, GDK_GRAVITY_NORTH_WEST, event);
    gdk_event_free(event);

    if (g_object_get_data(G_OBJECT(gmenu), "gtk-menu-transfer-window") == NULL) {
        gtk_menu_popdown(GTK_MENU(gmenu));
        gtk_widget_destroy(gmenu);
        return 0;
    }

    menu->gtk_menu = gmenu;
    menu->is_visible = 1;
    return 1;
}
#endif

static const GtkTheme *menu_effective_theme(const Menu *menu, GtkTheme *fallback_buf) {
    if (menu && menu->theme) {
        return menu->theme;
    }
    theme_load(fallback_buf, "light", "cairo");
    return fallback_buf;
}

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

static int menu_ensure_window(Display *dpy, Menu *menu) {
    if (!dpy || !menu) return 0;
    GtkTheme fallback;
    const GtkTheme *theme = menu_effective_theme(menu, &fallback);
    unsigned long bg_pixel = theme_color_to_xpixel(dpy, theme->bg_surface, 0xf5f5f5UL);

    if (menu->win != None) {
        XSetWindowBackground(dpy, menu->win, bg_pixel);
        return 1;
    }
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.override_redirect = True;
    attrs.background_pixel = bg_pixel;
    attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                       PointerMotionMask | StructureNotifyMask | KeyPressMask;

    menu->win = XCreateWindow(dpy, root, 0, 0, (unsigned int)menu->width, (unsigned int)menu->height, 0,
                              CopyFromParent, InputOutput, CopyFromParent,
                              CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs);
    if (menu->win == None) return 0;

    static Display *s_menu_dpy = NULL;
    static Atom s_net_wm_type = None;
    static Atom s_net_wm_popup = None;
    if (s_menu_dpy != dpy) {
        s_menu_dpy = dpy;
        s_net_wm_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
        s_net_wm_popup = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_POPUP_MENU", False);
    }
    XChangeProperty(dpy, menu->win, s_net_wm_type, XA_ATOM, 32,
                    PropModeReplace, (unsigned char *)&s_net_wm_popup, 1);
    return 1;
}

void menu_init(Display *dpy, Menu *menu, const GtkTheme *theme, MenuCallback cb, void *userdata) {
    (void)dpy;
    if (!menu) return;
    memset(menu, 0, sizeof(Menu));
    menu->theme = theme;
    menu->callback = cb;
    menu->userdata = userdata;
    menu->hover_idx = -1;
    menu->width = MENU_MIN_WIDTH;
    menu->height = MENU_PADDING_Y * 2;
}

void menu_set_theme(Menu *menu, const GtkTheme *theme) {
    if (!menu) return;
    menu->theme = theme;
}

void menu_cleanup(Menu *menu) {
    if (!menu) return;
#ifdef HAVE_GTK3
    menu_destroy_gtk(menu);
#endif
    if (menu->surface) {
        cairo_surface_finish(menu->surface);
        cairo_surface_destroy(menu->surface);
        menu->surface = NULL;
    }
}

void menu_clear(Menu *menu) {
    if (!menu) return;
    menu->item_count = 0;
    menu->hover_idx = -1;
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

void menu_calculate_geometry(Menu *menu, int cursor_x, int cursor_y, int screen_w, int screen_h) {
    if (!menu) return;

    int total_h = MENU_PADDING_Y * 2;
    int max_text_len = 0;

    for (int i = 0; i < menu->item_count; i++) {
        if (menu->items[i].is_separator) {
            total_h += MENU_SEP_HEIGHT;
        } else {
            total_h += MENU_ROW_HEIGHT;
            int len = (int)strlen(menu->items[i].label);
            if (len > max_text_len) max_text_len = len;
        }
    }

    int calc_w = MENU_MIN_WIDTH;
    if (max_text_len * 9 + 40 > calc_w) {
        calc_w = max_text_len * 9 + 40;
    }

    menu->width = calc_w;
    menu->height = total_h;

    int nx = cursor_x;
    int ny = cursor_y;

    if (nx + menu->width > screen_w) {
        nx = screen_w - menu->width - 4;
    }
    if (ny + menu->height > screen_h) {
        ny = screen_h - menu->height - 4;
    }
    if (nx < 4) nx = 4;
    if (ny < 4) ny = 4;

    menu->x = nx;
    menu->y = ny;
}

int menu_get_item_at(const Menu *menu, int win_x, int win_y) {
    if (!menu || win_x < 0 || win_x >= menu->width || win_y < 0 || win_y >= menu->height) {
        return -1;
    }

    int cur_y = MENU_PADDING_Y;
    for (int i = 0; i < menu->item_count; i++) {
        if (menu->items[i].is_separator) {
            if (win_y >= cur_y && win_y < cur_y + MENU_SEP_HEIGHT) return -1;
            cur_y += MENU_SEP_HEIGHT;
        } else {
            if (win_y >= cur_y && win_y < cur_y + MENU_ROW_HEIGHT) return i;
            cur_y += MENU_ROW_HEIGHT;
        }
    }
    return -1;
}

void menu_select_item(Menu *menu, int idx) {
    if (!menu || idx < 0 || idx >= menu->item_count) return;
    if (menu->items[idx].is_separator) return;

    int action = menu->items[idx].action_id;
    menu->is_visible = 0;
    if (menu->callback) {
        menu->callback(action, menu->userdata);
    }
}

void menu_show(Display *dpy, Menu *menu, int cursor_x, int cursor_y, int screen_w, int screen_h) {
    if (!menu) return;
    menu_calculate_geometry(menu, cursor_x, cursor_y, screen_w, screen_h);
    menu->is_visible = 1;
    menu->hover_idx = -1;

#ifdef HAVE_GTK3
    if (dpy && menu->theme && menu->theme->use_gtk3 && menu_show_gtk(menu, cursor_x, cursor_y)) {
        return;
    }
#endif

    if (dpy && menu_ensure_window(dpy, menu)) {
        int screen = DefaultScreen(dpy);
        XMoveResizeWindow(dpy, menu->win, menu->x, menu->y, (unsigned int)menu->width, (unsigned int)menu->height);
        if (!menu->surface) {
            menu->surface = cairo_xlib_surface_create(dpy, menu->win,
                                                      DefaultVisual(dpy, screen),
                                                      menu->width, menu->height);
            if (menu->surface && cairo_surface_status(menu->surface) != CAIRO_STATUS_SUCCESS) {
                cairo_surface_destroy(menu->surface);
                menu->surface = NULL;
            }
        } else {
            cairo_xlib_surface_set_size(menu->surface, menu->width, menu->height);
        }
        XMapRaised(dpy, menu->win);
        XSetInputFocus(dpy, menu->win, RevertToPointerRoot, CurrentTime);
        menu_render(dpy, menu);
        XFlush(dpy);
    }
}

void menu_hide(Display *dpy, Menu *menu) {
    if (!menu) return;
    menu->is_visible = 0;
    menu->hover_idx = -1;
#ifdef HAVE_GTK3
    menu_destroy_gtk(menu);
#endif
    if (menu->surface) {
        cairo_surface_finish(menu->surface);
        cairo_surface_destroy(menu->surface);
        menu->surface = NULL;
    }
    if (dpy && menu->win) {
        XUnmapWindow(dpy, menu->win);
        XFlush(dpy);
    }
}

void menu_render(Display *dpy, Menu *menu) {
    if (!menu || !menu->surface) return;

    cairo_t *cr = cairo_create(menu->surface);
    if (!cr) return;

    GtkTheme fallback;
    const GtkTheme *theme = menu_effective_theme(menu, &fallback);
    const char *font_family = (theme->font_family[0] != '\0') ? theme->font_family : "Sans";

    /* Flat solid background with 0px square corners */
    cairo_set_source_rgba(cr, theme->bg_surface.r, theme->bg_surface.g,
                          theme->bg_surface.b, 1.0);
    cairo_paint(cr);

    /* 1px hairline border */
    cairo_set_source_rgba(cr, theme->border_color.r, theme->border_color.g,
                          theme->border_color.b, theme->border_color.a);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, menu->width - 1.0, menu->height - 1.0);
    cairo_stroke(cr);

    double cur_y = MENU_PADDING_Y;
    for (int i = 0; i < menu->item_count; i++) {
        if (menu->items[i].is_separator) {
            cairo_set_source_rgba(cr, theme->separator_color.r, theme->separator_color.g,
                                  theme->separator_color.b, theme->separator_color.a);
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, 8.0, cur_y + MENU_SEP_HEIGHT / 2.0);
            cairo_line_to(cr, menu->width - 8.0, cur_y + MENU_SEP_HEIGHT / 2.0);
            cairo_stroke(cr);
            cur_y += MENU_SEP_HEIGHT;
        } else {
            int is_hovered = (i == menu->hover_idx);
            if (is_hovered) {
                cairo_set_source_rgba(cr, theme->hover_bg.r, theme->hover_bg.g,
                                      theme->hover_bg.b, theme->hover_bg.a);
                cairo_rectangle(cr, 1.0, cur_y, menu->width - 2.0, MENU_ROW_HEIGHT);
                cairo_fill(cr);
            }

            ColorRGBA fg = is_hovered ? theme->hover_fg : theme->fg_color;
            cairo_set_source_rgba(cr, fg.r, fg.g, fg.b, fg.a);
            text_render_draw(cr, font_family, 12.5, 0,
                             16.0, cur_y, (double)(menu->width - 28),
                             TEXT_ALIGN_LEFT, (double)MENU_ROW_HEIGHT,
                             menu->items[i].label);

            cur_y += MENU_ROW_HEIGHT;
        }
    }

    cairo_destroy(cr);
    cairo_surface_flush(menu->surface);
    if (dpy && menu->win && menu->is_visible) {
        XRaiseWindow(dpy, menu->win);
        XFlush(dpy);
    }
}

void menu_handle_click(Display *dpy, Menu *menu, unsigned int button, int x, int y) {
    if (!menu || !menu->is_visible) return;

    if (button == Button1) {
        int idx = menu_get_item_at(menu, x, y);
        if (idx >= 0) {
            menu_select_item(menu, idx);
            menu_hide(dpy, menu);
        } else {
            menu_hide(dpy, menu);
        }
    } else {
        menu_hide(dpy, menu);
    }
}

void menu_handle_motion(Display *dpy, Menu *menu, int x, int y) {
    if (!menu || !menu->is_visible) return;
    int idx = menu_get_item_at(menu, x, y);
    if (idx != menu->hover_idx) {
        menu->hover_idx = idx;
        if (dpy) menu_render(dpy, menu);
    }
}
