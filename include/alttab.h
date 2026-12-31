// this for MUZU made in 11-20-2026 21:00:21 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_ALTTAB_H
#define MUZU_ALTTAB_H

#include <X11/Xlib.h>
#include <cairo/cairo.h>
#include "wm.h"

#define ALTTAB_MAX_APPS 32
#define ALTTAB_MAX_WINS_PER_APP 32
#define ALTTAB_MAX_DOTS 8
#define ALTTAB_ICON_SIZE 48
#define ALTTAB_ITEM_WIDTH 92
#define ALTTAB_ITEM_HEIGHT 82
#define ALTTAB_LABEL_HEIGHT 38
#define ALTTAB_PADDING_X 18
#define ALTTAB_PADDING_Y 14
#define ALTTAB_MAX_RATIO 0.80

typedef struct {
    char app_class[128];
    char app_name[128];
    cairo_surface_t *icon_surface;
    int owns_icon_surface;
    Window wins[ALTTAB_MAX_WINS_PER_APP];
    char win_titles[ALTTAB_MAX_WINS_PER_APP][128];
    int win_count;
    int selected_win;
} AltTabApp;

typedef struct {
    Window win;
    cairo_surface_t *surface;
    int is_visible;
    int x, y, width, height;
    int cols;
    int rows;
    AltTabApp *apps;
    int app_capacity;
    int app_count;
    int selected_idx;
    const GtkTheme *theme;
} AltTab;

void alttab_init(Display *dpy, AltTab *at, const GtkTheme *theme);
void alttab_set_theme(AltTab *at, const GtkTheme *theme);
cairo_surface_t *alttab_load_icon(Display *dpy, Window win, int target_size);
void alttab_populate(Display *dpy, AltTab *at, Client *clients);
void alttab_populate_workspace(Display *dpy, AltTab *at, Client *clients, int workspace);
void alttab_calculate_geometry(AltTab *at, int screen_w, int screen_h);
void alttab_select_next(AltTab *at);
void alttab_select_prev(AltTab *at);
void alttab_select_next_win(AltTab *at);
void alttab_select_prev_win(AltTab *at);
void alttab_select_window(AltTab *at, Window win);
void alttab_render(Display *dpy, AltTab *at);
Window alttab_get_selected_window(const AltTab *at);
void alttab_show(Display *dpy, AltTab *at, int screen_w, int screen_h);
void alttab_hide(Display *dpy, AltTab *at);
void alttab_cleanup(AltTab *at);

#endif /* MUZU_ALTTAB_H */
