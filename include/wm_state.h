// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_WM_STATE_H
#define MUZU_WM_STATE_H

#include <signal.h>
#include <X11/Xlib.h>
#include "wm.h"
#include "atoms.h"
#include "ewmh.h"
#include "monitors.h"
#include "config_rules.h"
#include "struts.h"
#include "snap_preview.h"
#include "menu.h"
#include "alttab.h"
#include "prompt.h"
#include "bsp.h"
#include "workspace.h"
#include "startup_notify.h"
#include "session.h"
#include "xi2.h"
#include "ipc.h"
#include "obrender/render.h"
#include "obrender/theme.h"

#define ROOT_EVENT_MASK (SubstructureRedirectMask | SubstructureNotifyMask | \
                         StructureNotifyMask | ButtonPressMask | KeyPressMask | PropertyChangeMask)
#define CLIENT_EVENT_MASK (PropertyChangeMask | StructureNotifyMask | FocusChangeMask | EnterWindowMask)

typedef struct WmState {
    Display *dpy;
    Window root;
    Window wm_check_win;
    int screen;
    int total_screen_w;
    int total_screen_h;
    int has_xrandr;
    int rr_event_base;
    int has_xsync;
    int xsync_event_base;
    int xsync_error_base;
    WmAtoms atoms;
    Atom wm_sn_atom;
    Colormap active_colormap;
    Time last_x_time;
    Time last_user_time;

    Monitor monitors[MAX_MONITORS];
    int monitor_count;
    LayoutConfig cfg;
    DesktopLayout desktop_layout;
    int num_workspaces;
    StrutList *strut_list;

    ClientMode new_window_behavior;
    BspTree bsp_trees[MAX_MONITORS][MAX_WORKSPACE_COUNT];

    Client *clients;
    DragState drag;
    SnapPreview snap_preview;
    Menu desktop_menu;
    AltTab alttab;
    PromptDialog close_prompt;
    GtkTheme theme;
    RrInstance *rr_inst;
    RrTheme *ob_theme;
    RrFont *ob_font_active;
    RrFont *ob_font_inactive;
    char title_layout[16];
    ShortcutConfig sc;
    WindowRuleList rules;
    int alttab_enabled;

    int focus_follows_mouse_enabled;
    int desktop_menu_enabled;
    int ssd_enabled;
    int min_window_w;
    int min_window_h;
    int window_gap;

    char applied_xkb_layouts[128];
    char applied_xkb_option[128];
    int has_applied_xkb;

    unsigned long long last_settings_reload_ms;
    SnState sn;
    SessionState session;
    Xi2State xi2;
    IpcServer ipc;
    volatile sig_atomic_t *running_flag;
    int sig_fd;
    unsigned int pending_settings_reload : 1;
    unsigned int should_quit : 1;
    unsigned int should_restart : 1;
    unsigned int showing_desktop : 1;
    unsigned int replace_wm : 1;
    unsigned int debug_enabled : 1;
    unsigned int ping_next_serial;
    unsigned long long focus_seq_counter;
    Window last_broadcast_focus;
    char restart_state_path[256];
} WmState;

#endif
