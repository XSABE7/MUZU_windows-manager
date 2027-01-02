// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_EWMH_H
#define MUZU_EWMH_H

#include <X11/Xlib.h>
#include "wm.h"
#include "monitors.h"

typedef struct {
    int has_fullscreen;
    int has_max_horz;
    int has_max_vert;
    int has_hidden;
} EwmhStateFlags;

typedef struct {
    int has_above;
    int has_below;
    int has_sticky;
    int has_demands_attention;
    int has_skip_taskbar;
    int has_skip_pager;
    int has_modal;
    int has_shaded;
} EwmhExtStateFlags;

#define EWMH_ORIENTATION_HORZ 0
#define EWMH_ORIENTATION_VERT 1

#define EWMH_CORNER_TOPLEFT     0
#define EWMH_CORNER_TOPRIGHT    1
#define EWMH_CORNER_BOTTOMRIGHT 2
#define EWMH_CORNER_BOTTOMLEFT  3

typedef struct {
    int orientation;
    int cols;
    int rows;
    int starting_corner;
    int valid;
} DesktopLayout;

// Resolve EWMH _NET_WM_STATE action: 0=REMOVE, 1=ADD, 2=TOGGLE
int ewmh_resolve_state_action(long action, int current_val);

// Parse up to two _NET_WM_STATE atoms from a ClientMessage
EwmhStateFlags ewmh_parse_state_atoms(Atom prop1, Atom prop2,
                                      Atom a_fs, Atom a_max_h, Atom a_max_v, Atom a_hidden);

// Parse up to two extended _NET_WM_STATE atoms from a ClientMessage
EwmhExtStateFlags ewmh_parse_ext_state_atoms(Atom prop1, Atom prop2,
                                             Atom a_above, Atom a_below, Atom a_sticky,
                                             Atom a_attention, Atom a_skip_tb, Atom a_skip_pager);

// Same as ewmh_parse_ext_state_atoms including _NET_WM_STATE_MODAL
EwmhExtStateFlags ewmh_parse_ext_state_atoms_ex(Atom prop1, Atom prop2,
                                                Atom a_above, Atom a_below, Atom a_sticky,
                                                Atom a_attention, Atom a_skip_tb, Atom a_skip_pager,
                                                Atom a_modal);

// Same as ewmh_parse_ext_state_atoms_ex including _NET_WM_STATE_SHADED
EwmhExtStateFlags ewmh_parse_ext_state_atoms_ex2(Atom prop1, Atom prop2,
                                                 Atom a_above, Atom a_below, Atom a_sticky,
                                                 Atom a_attention, Atom a_skip_tb, Atom a_skip_pager,
                                                 Atom a_modal, Atom a_shaded);

// Mutually exclusive layer state setter (above wins if both requested)
void ewmh_apply_layer_state(Client *c, int want_above, int want_below);

// Returns 1 only when a non-NULL unfocused client has urgent == 1
int ewmh_should_mark_attention(const Client *c, int urgent);

// Layer rank for stacking: 0=below, 1=normal, 2=above, 3=fullscreen
int ewmh_client_layer(const Client *c);

// Stable ascending sort by ewmh_client_layer (bottom -> top)
void ewmh_sort_clients_by_layer(Client **list, int count);

// Returns 1 if transient_for marks a window as transient for its whole window group
// (WM_TRANSIENT_FOR == root or == client_leader, excluding self-transients)
int ewmh_client_is_group_transient(Window win, Window transient_for, Window root, Window client_leader);

// Returns 1 strictly when candidate has is_group_transient == 1 and target belongs
// to candidate's WM_CLIENT_LEADER group (never links two ordinary or two group-transient windows)
int ewmh_is_same_group_transient(const Client *candidate, const Client *target);

// Effective layer including transient_for and group-transient ancestors (cycle-guarded)
int ewmh_effective_client_layer(const Client *c, Client *all);

// Stable ascending sort by ewmh_effective_client_layer (bottom -> top)
void ewmh_sort_clients_by_effective_layer(Client **list, int count, Client *all);

// Returns 1 if child is a transient (or group-transient) descendant of ancestor (cycle-guarded)
int ewmh_is_transient_descendant(const Client *child, const Client *ancestor, Client *all);

// Sort clients bottom -> top by effective layer while keeping transient children above parents
void ewmh_sort_clients_with_transients(Client **list, int count, Client *all);

// Find deepest visible non-minimized modal transient or group-transient descendant of parent (or NULL)
Client *ewmh_find_active_modal_descendant(Client *all, const Client *parent, int current_ws);

// Wrap-safe X11 Time comparison: returns 1 if a is strictly older than b
int ewmh_timestamp_is_older(Time a, Time b);

// Focus-stealing policy using _NET_WM_USER_TIME on map
int ewmh_should_focus_on_map(int rule_allows, int has_user_time, Time user_time,
                             Time last_user_time, int has_focused_client);

// Read _NET_WM_USER_TIME (CARDINAL 32) from win; returns 1 if property exists
int ewmh_window_read_user_time(Display *dpy, Window win, Time *out_time);

// Read _NET_WM_USER_TIME_WINDOW (WINDOW 32) from win; returns None if absent
Window ewmh_window_read_user_time_window(Display *dpy, Window win);

// Resolve _NET_MOVERESIZE_WINDOW target outer frame rectangle respecting gravity, extents & bounds
void ewmh_resolve_moveresize_window_rect(long flags, int win_gravity,
                                         int req_x, int req_y, int req_w, int req_h,
                                         int cur_x, int cur_y, int cur_w, int cur_h,
                                         int fl, int fr, int ft, int fb,
                                         const SizeLimits *limits,
                                         int work_x, int work_y, int work_w, int work_h,
                                         int *out_x, int *out_y, int *out_w, int *out_h);

// Publish _NET_WM_STATE reflecting all Client flags
void ewmh_sync_client_state_all(Display *dpy, const Client *c);

// Read initial extended _NET_WM_STATE flags and ICCCM UrgencyHint prior to mapping
void ewmh_read_initial_ext_states(Display *dpy, Client *c);

// Check ICCCM WM_HINTS XUrgencyHint on win
int ewmh_window_has_urgency_hint(Display *dpy, Window win);

// Returns 1 if raw _NET_WM_DESKTOP value represents sticky/all-desktops (0xFFFFFFFF or LP64 -1)
int ewmh_is_sticky_desktop_value(long raw);

// Check whether win has _NET_WM_DESKTOP == 0xFFFFFFFF prior to mapping
int ewmh_window_has_sticky_desktop(Display *dpy, Window win);

// Publish _NET_WM_STATE including _NET_WM_STATE_FOCUSED
void ewmh_sync_client_state_ex(Display *dpy, Window win, int is_fullscreen, int is_maximized,
                               int is_minimized, int is_focused);

// Publish _NET_FRAME_EXTENTS (left, right, top, bottom) on a client window
void ewmh_set_frame_extents(Display *dpy, Window win, int left, int right, int top, int bottom);

// Publish _NET_WM_ALLOWED_ACTIONS on a client window
void ewmh_set_allowed_actions_ex(Display *dpy, Window win, int can_fullscreen);

// Publish _NET_WM_ALLOWED_ACTIONS respecting MWM_ALLOW_* flags
void ewmh_set_allowed_actions_mwm(Display *dpy, Window win, int can_fullscreen,
                                  unsigned int mwm_funcs);

// Parse _NET_WM_BYPASS_COMPOSITOR value: 0=none, 1=bypass, 2=force composite (invalid -> 0)
int ewmh_parse_bypass_compositor(long val);

// Compute bounding box union of 4 monitor indices [top, bottom, left, right]. Returns 0 if invalid.
int ewmh_compute_fullscreen_monitors_rect(const Monitor *mons, int mon_count,
                                          const int indices[4],
                                          int *out_x, int *out_y, int *out_w, int *out_h);

// Returns 1 if client should be hidden when entering _NET_SHOWING_DESKTOP
int ewmh_should_show_desktop_hide(const Client *c, int current_ws);

// Validate _NET_RESTACK_WINDOW detail (Above/Below/TopIf/BottomIf/Opposite)
int ewmh_restack_mode_valid(int detail);

// Publish ICCCM WM_STATE property (NormalState / IconicState / WithdrawnState)
void ewmh_set_wm_state(Display *dpy, Window win, long state);

// Check whether a client window already has _NET_WM_STATE_FULLSCREEN set prior to mapping
int ewmh_window_has_fullscreen_state(Display *dpy, Window win);

// Check whether a client window already has _NET_WM_STATE_MAXIMIZED_HORZ/VERT set prior to mapping
int ewmh_window_has_maximized_state(Display *dpy, Window win);

// Validate an XA_ATOM/32 property buffer and check whether it contains target
int ewmh_atoms_contain(const unsigned char *prop, unsigned long nitems,
                       Atom actual_type, int actual_format, Atom target);

// Validate a 64-bit ClientMessage desktop index against [0, num_workspaces - 1]
int ewmh_parse_desktop_index(long raw, int num_workspaces);

// Returns 1 only when a floating client is allowed to move/resize via ConfigureRequest
int ewmh_allows_client_configure(const Client *c);

// Returns 1 when a client can be interactively dragged/resized (blocked in fullscreen)
int ewmh_can_drag_client(const Client *c);

// Clears is_maximized when moving a maximized window to float; returns 1 if state changed
int ewmh_begin_move_clears_maximized(Client *c);

// Resolve the _NET_ACTIVE_WINDOW target for a focused client (or None if hidden/NULL)
Window ewmh_resolve_active_window(const Client *c);

// Publish _NET_ACTIVE_WINDOW on root (passing None clears active window cleanly)
void ewmh_set_active_window(Display *dpy, Window root, Window win);

// Enter or exit true fullscreen on the active monitor while preserving prior geometry/mode
void ewmh_apply_fullscreen(Display *dpy, Client *c, LayoutConfig *cfg, int enable);

// Parse _NET_DESKTOP_LAYOUT CARDINAL[3..4] (orientation, cols, rows, starting_corner)
int ewmh_parse_desktop_layout(const long *vals, unsigned long nitems, DesktopLayout *out);

// Map workspace index to (col, row) grid coordinate under a validated DesktopLayout
int ewmh_desktop_layout_coords(const DesktopLayout *layout, int num_desktops, int ws,
                               int *out_col, int *out_row);

// Parse _NET_WM_ICON_GEOMETRY CARDINAL[4] (x, y, w, h) rejecting non-positive size
int ewmh_parse_icon_geometry(const long *vals, unsigned long nitems,
                             int *ox, int *oy, int *ow, int *oh);

// Return 1 if displayed title differs from raw _NET_WM_NAME and should be published
int ewmh_should_publish_visible_name(const char *raw_net_wm_name, const char *displayed_title);

// Publish _NET_WM_VISIBLE_NAME when displayed differs from raw _NET_WM_NAME, else delete it
void ewmh_sync_visible_name(Display *dpy, Window win, Atom visible_atom, Atom utf8_atom,
                            const char *raw_net_wm_name, const char *displayed_title);

// Read _NET_DESKTOP_LAYOUT from root into out
void ewmh_read_desktop_layout(Display *dpy, Window root, Atom atom, DesktopLayout *out);

// Read _NET_WM_ICON_GEOMETRY from c->win into c->icon_geom_* / c->has_icon_geom
void ewmh_read_icon_geometry(Display *dpy, Client *c, Atom atom);

#endif /* MUZU_EWMH_H */
