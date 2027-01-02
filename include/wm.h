// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_WM_H
#define MUZU_WM_H

#include <X11/Xlib.h>
#include <stdint.h>
#include <time.h>

typedef struct {
    double r, g, b, a;
} ColorRGBA;

typedef struct {
    char theme_name[128];
    char icon_theme_name[128];
    char cursor_theme_name[128];
    int cursor_theme_size;
    char font_family[64];
    double font_size;
    int is_dark;
    double corner_radius;
    ColorRGBA bg_surface;
    ColorRGBA fg_color;
    ColorRGBA border_color;
    ColorRGBA hover_bg;
    ColorRGBA hover_fg;
    ColorRGBA accent_color;
    ColorRGBA separator_color;
} GtkTheme;

typedef enum {
    CLIENT_TILED,
    CLIENT_FLOATING
} ClientMode;

typedef enum {
    SNAP_NONE = 0,
    SNAP_LEFT,
    SNAP_RIGHT,
    SNAP_TOP,
    SNAP_BOTTOM,
    SNAP_TOP_LEFT,
    SNAP_TOP_RIGHT,
    SNAP_BOTTOM_LEFT,
    SNAP_BOTTOM_RIGHT
} SnapState;

typedef struct Client {
    Window win;
    Window frame;
    Window plate;
    Window title_win;
    Window label;
    Window icon;
    Window btn_desk;
    Window btn_shade;
    Window btn_iconify;
    Window btn_max;
    Window btn_close;
    Window title_sep;
    Window cb_top;
    Window cb_bottom;
    Window cb_left;
    Window cb_right;
    Window handle;
    Window left_grip;
    Window right_grip;
    Window transient_for;
    Window client_leader;
    uint32_t *icon_data;
    int icon_w, icon_h;
    int icon_geom_x, icon_geom_y, icon_geom_w, icon_geom_h;
    unsigned int has_icon_geom : 1;
    struct Client *next;
    int x, y, width, height;
    int frame_l, frame_r, frame_t, frame_b;
    int saved_x, saved_y, saved_width, saved_height;
    int saved_fs_x, saved_fs_y, saved_fs_w, saved_fs_h;
    int saved_shade_h;
    int slot;
    int workspace;
    ClientMode mode;
    SnapState snap_state;
    ClientMode saved_mode;
    ClientMode saved_fs_mode;
    SnapState saved_fs_snap;
    unsigned int is_csd : 1;
    unsigned int is_splash : 1;
    unsigned int is_minimized : 1;
    unsigned int is_maximized : 1;
    unsigned int is_fullscreen : 1;
    unsigned int is_shaded : 1;
    unsigned int saved_fs_maximized : 1;
    unsigned int is_focused : 1;
    unsigned int is_stack_top : 1;
    unsigned int can_fullscreen : 1;
    unsigned int ws_hidden : 1;
    unsigned int is_above : 1;
    unsigned int is_below : 1;
    unsigned int is_sticky : 1;
    unsigned int demands_attention : 1;
    unsigned int is_urgent : 1;
    unsigned int is_borderless : 1;
    unsigned int is_undecorated : 1;
    unsigned int hover_btn : 3;
    unsigned int pressed_btn : 3;
    Time last_tb_click_time;
    unsigned int skip_taskbar : 1;
    unsigned int skip_pager : 1;
    unsigned int is_modal : 1;
    unsigned int is_group_transient : 1;
    unsigned int has_user_time : 1;
    unsigned int can_resize : 1;
    unsigned int hidden_by_show_desktop : 1;
    unsigned int has_fullscreen_monitors : 1;
    unsigned int is_hung : 1;
    unsigned int supports_ping : 1;
    unsigned int close_prompt_pending : 1;
    unsigned int ignore_unmap;
    Time user_time;
    Window user_time_win;
    int bypass_compositor;
    int fs_monitors[4];
    Colormap colormap;
    Window *cmap_windows;
    int cmap_window_count;
    unsigned long ping_serial;
    unsigned long long ping_sent_ms;
    unsigned long long focus_seq;
    unsigned long sync_counter;
    unsigned long sync_alarm;
    unsigned int sync_val_hi, sync_val_lo;
    int sync_pending;
    unsigned long long sync_deadline_ms;
    unsigned long pid;
    unsigned int mwm_funcs;
    char role[128];
    char machine[128];
    char title[128];
} Client;

typedef struct {
    int mon_x;
    int mon_y;
    int screen_width;
    int screen_height;
    int left_inset;
    int right_inset;
    int top_inset;
    int bottom_inset;
    int current_workspace;
} LayoutConfig;

typedef struct {
    Client *client;
    int is_resize;
    int resize_dir;
    int start_x;
    int start_y;
    int last_x;
    int last_y;
    int orig_x;
    int orig_y;
    int orig_w;
    int orig_h;
    int orig_mon_idx;
    int fence_h_dir;
    int fence_v_dir;
    Window drop_target_win;
    int drop_presel;
} DragState;

/* EWMH _NET_WM_MOVERESIZE direction constants */
#define WM_MOVERESIZE_SIZE_TOPLEFT     0
#define WM_MOVERESIZE_SIZE_TOP         1
#define WM_MOVERESIZE_SIZE_TOPRIGHT    2
#define WM_MOVERESIZE_SIZE_RIGHT       3
#define WM_MOVERESIZE_SIZE_BOTTOMRIGHT 4
#define WM_MOVERESIZE_SIZE_BOTTOM      5
#define WM_MOVERESIZE_SIZE_BOTTOMLEFT  6
#define WM_MOVERESIZE_SIZE_LEFT        7
#define WM_MOVERESIZE_MOVE             8
#define WM_MOVERESIZE_SIZE_KEYBOARD    9
#define WM_MOVERESIZE_MOVE_KEYBOARD    10
#define WM_MOVERESIZE_CANCEL           11

int wm_clamp_monitor_index(int mon_idx, int max_monitors);
void wm_layout_workarea_bounds(const LayoutConfig *cfg,
                               int *out_x, int *out_y, int *out_w, int *out_h);
void client_add(Client **head, Window win, ClientMode mode);
void client_remove(Client **head, Window win);
Client *client_find(Client *head, Window win);
Client *client_find_by_any(Client *head, Window win);
Client *client_find_by_slot(Client *head, int slot);
Client *client_pick_mru_focus(Client *head, int current_ws, const Client *exclude);
int client_count_tiled(Client *head);

static inline Window client_outer_win(const Client *c) {
    if (!c) return None;
    return (c->frame != None) ? c->frame : c->win;
}

static inline int client_is_hidden(const Client *c) {
    if (!c) return 1;
    return (c->is_minimized || c->ws_hidden || c->hidden_by_show_desktop) ? 1 : 0;
}

int wm_find_readable_path(const char *const *candidates, size_t count, char *out, size_t out_len);
int wm_wait_x11_or_signal(int x11_fd, int sig_fd);
int wm_drag_commit_with_dir(DragState *drag, Client *c, int is_resize, int resize_dir,
                            int start_x, int start_y, int grab_status);
typedef struct {
    int min_w;
    int min_h;
    int max_w;
    int max_h;
    int base_w;
    int base_h;
    int inc_w;
    int inc_h;
    int has_aspect;
    int min_aspect_num;
    int min_aspect_den;
    int max_aspect_num;
    int max_aspect_den;
} SizeLimits;

void wm_apply_aspect_ratio(int *w, int *h, const SizeLimits *limits, int dir);
int wm_resolve_resize_dir(int x, int y, int w, int h, int px, int py);
void wm_compute_resize_rect(int orig_x, int orig_y, int orig_w, int orig_h,
                            int dx, int dy, int dir, int min_w, int min_h,
                            int *out_x, int *out_y, int *out_w, int *out_h);
void wm_compute_resize_rect_clamped(int orig_x, int orig_y, int orig_w, int orig_h,
                                    int dx, int dy, int dir, const SizeLimits *limits,
                                    int *out_x, int *out_y, int *out_w, int *out_h);
void wm_compute_resize_rect_in_bounds(int orig_x, int orig_y, int orig_w, int orig_h,
                                      int dx, int dy, int dir, const SizeLimits *limits,
                                      int work_x, int work_y, int work_w, int work_h,
                                      int *out_x, int *out_y, int *out_w, int *out_h);
int wm_drag_prepare_resize(Client *c);
int wm_drag_should_cancel(const DragState *drag, const Client *c);
void wm_drag_reset(DragState *drag);

int wm_should_focus_on_enter(int ffm_enabled, int enter_mode, int enter_detail,
                             int has_drag, int menu_visible, int alttab_visible,
                             const Client *c, int current_ws);

#endif /* MUZU_WM_H */
