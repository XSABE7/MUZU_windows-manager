// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_WM_STATE_H
#define MUZU_WM_STATE_H

#include <X11/Xlib.h>
#include "wm.h"
#include "atoms.h"
#include "titlebar.h"
#include "monitors.h"
#include "config_rules.h"
#include "struts.h"
#include "snap_preview.h"
#include "menu.h"
#include "alttab.h"

#define ROOT_EVENT_MASK (SubstructureRedirectMask | SubstructureNotifyMask | \
                         StructureNotifyMask | ButtonPressMask | KeyPressMask | PropertyChangeMask)
#define CLIENT_EVENT_MASK (PropertyChangeMask | StructureNotifyMask | FocusChangeMask | EnterWindowMask)
#define FRAME_EVENT_MASK (SubstructureRedirectMask | SubstructureNotifyMask | ExposureMask | \
                          ButtonPressMask | ButtonReleaseMask | PointerMotionMask | \
                          LeaveWindowMask | EnterWindowMask)
#define TITLEBAR_DBLCLICK_MS 350UL
#define TITLEBAR_CONFIG_MAX_BYTES 8192

typedef struct WmState {
    Display *dpy;
    Window root;
    Window wm_check_win;
    int screen;
    int total_screen_w;
    int total_screen_h;
    int has_xrandr;
    int rr_event_base;
    WmAtoms atoms;
    Time last_x_time;

    Monitor monitors[MAX_MONITORS];
    int monitor_count;
    LayoutConfig cfg;
    int num_workspaces;
    StrutList *strut_list;

    Client *clients;
    DragState drag;
    SnapPreview snap_preview;
    Menu desktop_menu;
    AltTab alttab;
    ShortcutConfig sc;
    int alttab_enabled;

    int focus_follows_mouse_enabled;
    int desktop_menu_enabled;
    int current_border_width;
    int min_window_w;
    int min_window_h;
    unsigned long focus_border_pixel;
    unsigned long unfocus_border_pixel;

    char applied_xkb_layouts[128];
    char applied_xkb_option[128];
    int has_applied_xkb;

    TitlebarConfig tb_cfg;
    Window tb_last_click_win;
    Time tb_last_click_time;
    unsigned long long last_tb_reload_ms;
    unsigned long long last_settings_reload_ms;
    unsigned int pending_tb_reload : 1;
    unsigned int pending_settings_reload : 1;
    unsigned int should_quit : 1;
} WmState;

#endif
