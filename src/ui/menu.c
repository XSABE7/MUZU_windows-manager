#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gdk/gdk.h>
#include <gtk/gtk.h>

#include "menu.h"
#include "theme.h"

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

static int menu_show_gtk(Menu *menu, int cursor_x, int cursor_y, Time event_time) {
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
        event->button.time = (event_time != CurrentTime) ? (guint32)event_time : GDK_CURRENT_TIME;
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

void menu_init(Display *dpy, Menu *menu, const GtkTheme *theme, MenuCallback cb, void *userdata) {
    (void)dpy;
    if (!menu) return;
    memset(menu, 0, sizeof(Menu));
    menu->theme = theme;
    menu->callback = cb;
    menu->userdata = userdata;
}

void menu_set_theme(Menu *menu, const GtkTheme *theme) {
    if (!menu) return;
    menu->theme = theme;
}

void menu_cleanup(Menu *menu) {
    if (!menu) return;
    menu->is_visible = 0;
    menu_destroy_gtk(menu);
}

void menu_clear(Menu *menu) {
    if (!menu) return;
    menu->item_count = 0;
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

void menu_show(Display *dpy, Menu *menu, int cursor_x, int cursor_y, int screen_w, int screen_h, Time event_time) {
    (void)screen_w;
    (void)screen_h;
    if (!menu) return;
    menu->is_visible = 0;
    if (!dpy) return;
    /* Release the WM connection's implicit ButtonPress grab before GDK grabs on its own Display*. */
    XUngrabPointer(dpy, CurrentTime);
    XSync(dpy, False);
    menu_show_gtk(menu, cursor_x, cursor_y, event_time);
}

void menu_hide(Display *dpy, Menu *menu) {
    (void)dpy;
    if (!menu) return;
    menu->is_visible = 0;
    menu_destroy_gtk(menu);
}
