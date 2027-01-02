// this for MUZU made in 11-29-2026 11:16:08 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium, peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_ATOMS_H
#define MUZU_ATOMS_H

#include <stddef.h>
#include <X11/Xlib.h>

#define WM_ATOM_COUNT 84
#define WM_SUPPORTED_ATOM_COUNT 69

typedef struct {
    Atom net_supported;
    Atom net_supporting_wm_check;
    Atom net_client_list;
    Atom net_client_list_stacking;
    Atom net_wm_strut;
    Atom net_wm_strut_partial;
    Atom net_workarea;
    Atom net_active;
    Atom net_wm_name;
    Atom net_wm_window_type;
    Atom net_wm_type_desktop;
    Atom net_wm_type_dock;
    Atom net_wm_type_notify;
    Atom net_wm_type_dialog;
    Atom net_wm_type_splash;
    Atom net_wm_type_utility;
    Atom net_wm_state;
    Atom net_wm_state_fullscreen;
    Atom net_wm_state_max_horz;
    Atom net_wm_state_max_vert;
    Atom net_wm_state_hidden;
    Atom net_wm_state_focused;
    Atom net_wm_state_above;
    Atom net_wm_state_below;
    Atom net_wm_state_sticky;
    Atom net_wm_state_demands_attention;
    Atom net_wm_state_skip_taskbar;
    Atom net_wm_state_skip_pager;
    Atom net_wm_state_modal;
    Atom net_wm_moveresize;
    Atom net_moveresize_window;
    Atom net_frame_extents;
    Atom net_request_frame_extents;
    Atom net_wm_allowed_actions;
    Atom net_wm_action_move;
    Atom net_wm_action_resize;
    Atom net_wm_action_min;
    Atom net_wm_action_max_h;
    Atom net_wm_action_max_v;
    Atom net_wm_action_fs;
    Atom net_wm_action_close;
    Atom net_wm_action_desk;
    Atom net_close_window;
    Atom net_num_desktops;
    Atom net_cur_desktop;
    Atom net_wm_desktop;
    Atom net_desktop_viewport;
    Atom net_desktop_names;
    Atom net_wm_user_time;
    Atom net_wm_user_time_window;
    Atom net_wm_sync_request;
    Atom net_wm_sync_request_counter;
    Atom wm_change_state;
    Atom motif_wm_hints;
    Atom gtk_frame_extents;
    Atom utf8_string;
    Atom muzu_reload_settings;
    Atom net_startup_id;
    Atom net_startup_info_begin;
    Atom net_startup_info;
    Atom net_wm_ping;
    Atom net_showing_desktop;
    Atom net_wm_state_shaded;
    Atom net_wm_action_shade;
    Atom net_restack_window;
    Atom net_wm_bypass_compositor;
    Atom net_wm_fullscreen_monitors;
    Atom wm_protocols;
    Atom wm_colormap_windows;
    Atom sm_client_id;
    Atom net_wm_window_opacity;
    Atom net_wm_icon;
    Atom net_wm_type_popup_menu;
    Atom wm_client_leader;
    Atom manager;
    Atom net_wm_pid;
    Atom wm_client_machine;
    Atom wm_window_role;
    Atom net_wm_action_above;
    Atom net_wm_action_below;
    Atom net_wm_action_stick;
    Atom net_desktop_layout;
    Atom net_wm_icon_geometry;
    Atom net_wm_visible_name;
} WmAtoms;

const char *const *wm_atoms_names(size_t *out_count);
void wm_atoms_init(Display *dpy, WmAtoms *atoms);
int wm_atoms_get_supported_list(const WmAtoms *atoms, Atom *out, int max_count);

#endif
