#ifndef MUZU_MENU_H
#define MUZU_MENU_H

#include <X11/Xlib.h>
#include "wm.h"
#include "obrender/theme.h"

#define MENU_MAX_ITEMS 24

typedef enum {
    MENU_ACTION_NONE = 0,

    // Desktop context menu actions
    DESKTOP_ACTION_TERMINAL = 101,
    DESKTOP_ACTION_SETTINGS,
    DESKTOP_ACTION_INTERNET,
    DESKTOP_ACTION_LOGOUT
} MenuActionId;

typedef void (*MenuCallback)(int action_id, void *userdata);

typedef struct {
    char label[64];
    int action_id;
    int is_separator;
} MenuItem;

typedef struct Menu {
    int is_visible;
    MenuItem items[MENU_MAX_ITEMS];
    int item_count;
    int item_y[MENU_MAX_ITEMS];
    int item_h[MENU_MAX_ITEMS];
    int hovered_idx;
    int x, y, width, height;
    int grabbed_pointer;
    Window win;
    MenuCallback callback;
    void *userdata;
    const GtkTheme *theme;
    RrTheme *ob_theme;
} Menu;

void menu_init(Display *dpy, Menu *menu, const GtkTheme *theme, MenuCallback cb, void *userdata);
void menu_set_theme(Menu *menu, const GtkTheme *theme);
void menu_set_ob_theme(Menu *menu, RrTheme *ob_theme);
void menu_cleanup(Menu *menu);
void menu_clear(Menu *menu);
void menu_add_item(Menu *menu, const char *label, int action_id);
void menu_add_separator(Menu *menu);
int menu_hit_test(const Menu *menu, int px, int py);
void menu_render(Display *dpy, Menu *menu);
void menu_show(Display *dpy, Menu *menu, int cursor_x, int cursor_y, int screen_w, int screen_h, Time event_time);
void menu_hide(Display *dpy, Menu *menu);
void menu_select_step(Display *dpy, Menu *menu, int delta);
void menu_activate_hovered(Display *dpy, Menu *menu);

#endif /* MUZU_MENU_H */
