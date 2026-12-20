// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_TITLEBAR_H
#define MUZU_TITLEBAR_H

#include <stddef.h>
#include <X11/Xlib.h>
#include <cairo/cairo.h>
#include "wm.h"

#define TITLEBAR_MAX_BUTTONS 3
#define TITLEBAR_MIN_HEIGHT 18
#define TITLEBAR_MAX_HEIGHT 48
#define TITLEBAR_DEFAULT_HEIGHT 28
#define TITLEBAR_BUTTON_EDGE_PAD 8

typedef enum {
    TITLEBAR_CLICK_NONE = 0,
    TITLEBAR_CLICK_CLOSE,
    TITLEBAR_CLICK_MINIMIZE,
    TITLEBAR_CLICK_MAXIMIZE,
    TITLEBAR_CLICK_DRAG
} TitlebarAction;

typedef enum {
    TB_BTN_CLOSE = 0,
    TB_BTN_MAXIMIZE,
    TB_BTN_MINIMIZE
} TitlebarButtonType;

typedef enum {
    TB_STYLE_NONE = 0,
    TB_STYLE_CIRCLE,
    TB_STYLE_SYMBOL,
    TB_STYLE_TEXT
} TitlebarButtonStyle;

typedef enum {
    TB_ALIGN_LEFT = 0,
    TB_ALIGN_CENTER
} TitlebarAlign;

typedef enum {
    TB_SIDE_LEFT = 0,
    TB_SIDE_RIGHT
} TitlebarSide;

typedef struct {
    int enabled;
    int height;
    ColorRGBA bg_focus;
    ColorRGBA bg_unfocus;
    ColorRGBA fg_focus;
    ColorRGBA fg_unfocus;
    ColorRGBA border_color;
    TitlebarAlign title_align;
    int show_title;
    char font_family[64];
    double font_size;
    TitlebarSide button_side;
    TitlebarButtonStyle button_style;
    int button_style_explicit;
    TitlebarButtonType buttons[TITLEBAR_MAX_BUTTONS];
    int button_count;
    int button_size;
    int button_spacing;
    ColorRGBA btn_close_color;
    ColorRGBA btn_max_color;
    ColorRGBA btn_min_color;
    ColorRGBA btn_unfocus_color;
    ColorRGBA btn_disabled_color;
    char btn_close_label[16];
    char btn_max_label[16];
    char btn_min_label[16];
} TitlebarConfig;

void titlebar_config_init_defaults(TitlebarConfig *cfg);
void titlebar_config_parse(const char *text, TitlebarConfig *out);
int titlebar_should_frame_client(const TitlebarConfig *cfg, const Client *c);
int titlebar_button_index_at(const TitlebarConfig *cfg, int click_x, int click_y, int width);
TitlebarAction titlebar_hit_test(const TitlebarConfig *cfg, int click_x, int click_y, int width, const Client *c);
int titlebar_format_state(const TitlebarConfig *cfg, int framed_clients, char *out, size_t out_len);

void titlebar_draw_surface(cairo_surface_t *surface, int width, const Client *c, const TitlebarConfig *cfg);
void titlebar_draw(Display *dpy, Client *c, const TitlebarConfig *cfg);
void client_toggle_maximize(Display *dpy, Client *c, LayoutConfig *cfg);
void titlebar_cleanup(Client *c);

#endif /* MUZU_TITLEBAR_H */
