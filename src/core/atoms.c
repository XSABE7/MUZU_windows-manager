// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdio.h>
#include <string.h>
#include "atoms.h"

static const char *const ATOM_NAMES[WM_ATOM_COUNT] = {
    "_NET_SUPPORTED",
    "_NET_SUPPORTING_WM_CHECK",
    "_NET_CLIENT_LIST",
    "_NET_CLIENT_LIST_STACKING",
    "_NET_WM_STRUT",
    "_NET_WM_STRUT_PARTIAL",
    "_NET_WORKAREA",
    "_NET_ACTIVE_WINDOW",
    "_NET_WM_NAME",
    "_NET_WM_WINDOW_TYPE",
    "_NET_WM_WINDOW_TYPE_DESKTOP",
    "_NET_WM_WINDOW_TYPE_DOCK",
    "_NET_WM_WINDOW_TYPE_NOTIFICATION",
    "_NET_WM_WINDOW_TYPE_DIALOG",
    "_NET_WM_WINDOW_TYPE_SPLASH",
    "_NET_WM_WINDOW_TYPE_UTILITY",
    "_NET_WM_STATE",
    "_NET_WM_STATE_FULLSCREEN",
    "_NET_WM_STATE_MAXIMIZED_HORZ",
    "_NET_WM_STATE_MAXIMIZED_VERT",
    "_NET_WM_STATE_HIDDEN",
    "_NET_WM_STATE_FOCUSED",
    "_NET_WM_STATE_ABOVE",
    "_NET_WM_STATE_BELOW",
    "_NET_WM_STATE_STICKY",
    "_NET_WM_STATE_DEMANDS_ATTENTION",
    "_NET_WM_STATE_SKIP_TASKBAR",
    "_NET_WM_STATE_SKIP_PAGER",
    "_NET_WM_STATE_MODAL",
    "_NET_WM_MOVERESIZE",
    "_NET_MOVERESIZE_WINDOW",
    "_NET_FRAME_EXTENTS",
    "_NET_REQUEST_FRAME_EXTENTS",
    "_NET_WM_ALLOWED_ACTIONS",
    "_NET_WM_ACTION_MOVE",
    "_NET_WM_ACTION_RESIZE",
    "_NET_WM_ACTION_MINIMIZE",
    "_NET_WM_ACTION_MAXIMIZE_HORZ",
    "_NET_WM_ACTION_MAXIMIZE_VERT",
    "_NET_WM_ACTION_FULLSCREEN",
    "_NET_WM_ACTION_CLOSE",
    "_NET_WM_ACTION_CHANGE_DESKTOP",
    "_NET_CLOSE_WINDOW",
    "_NET_NUMBER_OF_DESKTOPS",
    "_NET_CURRENT_DESKTOP",
    "_NET_WM_DESKTOP",
    "_NET_DESKTOP_VIEWPORT",
    "_NET_DESKTOP_NAMES",
    "_NET_WM_USER_TIME",
    "_NET_WM_USER_TIME_WINDOW",
    "_NET_WM_SYNC_REQUEST",
    "_NET_WM_SYNC_REQUEST_COUNTER",
    "WM_CHANGE_STATE",
    "_MOTIF_WM_HINTS",
    "_GTK_FRAME_EXTENTS",
    "UTF8_STRING",
    "_MUZU_RELOAD_SETTINGS",
    "_NET_STARTUP_ID",
    "_NET_STARTUP_INFO_BEGIN",
    "_NET_STARTUP_INFO",
    "_NET_WM_PING",
    "_NET_SHOWING_DESKTOP",
    "_NET_WM_STATE_SHADED",
    "_NET_WM_ACTION_SHADE",
    "_NET_RESTACK_WINDOW",
    "_NET_WM_BYPASS_COMPOSITOR",
    "_NET_WM_FULLSCREEN_MONITORS",
    "WM_PROTOCOLS",
    "WM_COLORMAP_WINDOWS",
    "SM_CLIENT_ID",
    "_NET_WM_WINDOW_OPACITY",
    "_NET_WM_ICON",
    "_NET_WM_WINDOW_TYPE_POPUP_MENU",
    "WM_CLIENT_LEADER",
    "MANAGER",
    "_NET_WM_PID",
    "WM_CLIENT_MACHINE",
    "WM_WINDOW_ROLE",
    "_NET_WM_ACTION_ABOVE",
    "_NET_WM_ACTION_BELOW",
    "_NET_WM_ACTION_STICK",
    "_NET_DESKTOP_LAYOUT",
    "_NET_WM_ICON_GEOMETRY",
    "_NET_WM_VISIBLE_NAME"
};

const char *const *wm_atoms_names(size_t *out_count) {
    if (out_count) *out_count = WM_ATOM_COUNT;
    return ATOM_NAMES;
}

void wm_atoms_init(Display *dpy, WmAtoms *atoms) {
    if (!atoms) return;
    memset(atoms, 0, sizeof(*atoms));
    if (!dpy) return;

    char bufs[WM_ATOM_COUNT][48];
    char *ptrs[WM_ATOM_COUNT];
    Atom tmp[WM_ATOM_COUNT];
    memset(tmp, 0, sizeof(tmp));

    for (int i = 0; i < WM_ATOM_COUNT; i++) {
        snprintf(bufs[i], sizeof(bufs[i]), "%s", ATOM_NAMES[i]);
        ptrs[i] = bufs[i];
    }

    if (!XInternAtoms(dpy, ptrs, WM_ATOM_COUNT, False, tmp)) {
        return;
    }

    int idx = 0;
    atoms->net_supported = tmp[idx++];
    atoms->net_supporting_wm_check = tmp[idx++];
    atoms->net_client_list = tmp[idx++];
    atoms->net_client_list_stacking = tmp[idx++];
    atoms->net_wm_strut = tmp[idx++];
    atoms->net_wm_strut_partial = tmp[idx++];
    atoms->net_workarea = tmp[idx++];
    atoms->net_active = tmp[idx++];
    atoms->net_wm_name = tmp[idx++];
    atoms->net_wm_window_type = tmp[idx++];
    atoms->net_wm_type_desktop = tmp[idx++];
    atoms->net_wm_type_dock = tmp[idx++];
    atoms->net_wm_type_notify = tmp[idx++];
    atoms->net_wm_type_dialog = tmp[idx++];
    atoms->net_wm_type_splash = tmp[idx++];
    atoms->net_wm_type_utility = tmp[idx++];
    atoms->net_wm_state = tmp[idx++];
    atoms->net_wm_state_fullscreen = tmp[idx++];
    atoms->net_wm_state_max_horz = tmp[idx++];
    atoms->net_wm_state_max_vert = tmp[idx++];
    atoms->net_wm_state_hidden = tmp[idx++];
    atoms->net_wm_state_focused = tmp[idx++];
    atoms->net_wm_state_above = tmp[idx++];
    atoms->net_wm_state_below = tmp[idx++];
    atoms->net_wm_state_sticky = tmp[idx++];
    atoms->net_wm_state_demands_attention = tmp[idx++];
    atoms->net_wm_state_skip_taskbar = tmp[idx++];
    atoms->net_wm_state_skip_pager = tmp[idx++];
    atoms->net_wm_state_modal = tmp[idx++];
    atoms->net_wm_moveresize = tmp[idx++];
    atoms->net_moveresize_window = tmp[idx++];
    atoms->net_frame_extents = tmp[idx++];
    atoms->net_request_frame_extents = tmp[idx++];
    atoms->net_wm_allowed_actions = tmp[idx++];
    atoms->net_wm_action_move = tmp[idx++];
    atoms->net_wm_action_resize = tmp[idx++];
    atoms->net_wm_action_min = tmp[idx++];
    atoms->net_wm_action_max_h = tmp[idx++];
    atoms->net_wm_action_max_v = tmp[idx++];
    atoms->net_wm_action_fs = tmp[idx++];
    atoms->net_wm_action_close = tmp[idx++];
    atoms->net_wm_action_desk = tmp[idx++];
    atoms->net_close_window = tmp[idx++];
    atoms->net_num_desktops = tmp[idx++];
    atoms->net_cur_desktop = tmp[idx++];
    atoms->net_wm_desktop = tmp[idx++];
    atoms->net_desktop_viewport = tmp[idx++];
    atoms->net_desktop_names = tmp[idx++];
    atoms->net_wm_user_time = tmp[idx++];
    atoms->net_wm_user_time_window = tmp[idx++];
    atoms->net_wm_sync_request = tmp[idx++];
    atoms->net_wm_sync_request_counter = tmp[idx++];
    atoms->wm_change_state = tmp[idx++];
    atoms->motif_wm_hints = tmp[idx++];
    atoms->gtk_frame_extents = tmp[idx++];
    atoms->utf8_string = tmp[idx++];
    atoms->muzu_reload_settings = tmp[idx++];
    atoms->net_startup_id = tmp[idx++];
    atoms->net_startup_info_begin = tmp[idx++];
    atoms->net_startup_info = tmp[idx++];
    atoms->net_wm_ping = tmp[idx++];
    atoms->net_showing_desktop = tmp[idx++];
    atoms->net_wm_state_shaded = tmp[idx++];
    atoms->net_wm_action_shade = tmp[idx++];
    atoms->net_restack_window = tmp[idx++];
    atoms->net_wm_bypass_compositor = tmp[idx++];
    atoms->net_wm_fullscreen_monitors = tmp[idx++];
    atoms->wm_protocols = tmp[idx++];
    atoms->wm_colormap_windows = tmp[idx++];
    atoms->sm_client_id = tmp[idx++];
    atoms->net_wm_window_opacity = tmp[idx++];
    atoms->net_wm_icon = tmp[idx++];
    atoms->net_wm_type_popup_menu = tmp[idx++];
    atoms->wm_client_leader = tmp[idx++];
    atoms->manager = tmp[idx++];
    atoms->net_wm_pid = tmp[idx++];
    atoms->wm_client_machine = tmp[idx++];
    atoms->wm_window_role = tmp[idx++];
    atoms->net_wm_action_above = tmp[idx++];
    atoms->net_wm_action_below = tmp[idx++];
    atoms->net_wm_action_stick = tmp[idx++];
    atoms->net_desktop_layout = tmp[idx++];
    atoms->net_wm_icon_geometry = tmp[idx++];
    atoms->net_wm_visible_name = tmp[idx++];
}

int wm_atoms_get_supported_list(const WmAtoms *a, Atom *out, int max_count) {
    if (!a || !out || max_count <= 0) return 0;

    const Atom list[WM_SUPPORTED_ATOM_COUNT] = {
        a->net_supported,
        a->net_supporting_wm_check,
        a->net_client_list,
        a->net_client_list_stacking,
        a->net_wm_strut,
        a->net_wm_strut_partial,
        a->net_workarea,
        a->net_active,
        a->net_wm_name,
        a->net_wm_window_type,
        a->net_wm_type_desktop,
        a->net_wm_type_dock,
        a->net_wm_type_notify,
        a->net_wm_type_dialog,
        a->net_wm_type_splash,
        a->net_wm_type_utility,
        a->net_wm_state,
        a->net_wm_state_fullscreen,
        a->net_wm_state_max_horz,
        a->net_wm_state_max_vert,
        a->net_wm_state_hidden,
        a->net_wm_state_focused,
        a->net_wm_state_above,
        a->net_wm_state_below,
        a->net_wm_state_sticky,
        a->net_wm_state_demands_attention,
        a->net_wm_state_skip_taskbar,
        a->net_wm_state_skip_pager,
        a->net_wm_state_modal,
        a->net_wm_moveresize,
        a->net_moveresize_window,
        a->net_frame_extents,
        a->net_request_frame_extents,
        a->net_wm_allowed_actions,
        a->net_wm_action_move,
        a->net_wm_action_resize,
        a->net_wm_action_min,
        a->net_wm_action_max_h,
        a->net_wm_action_max_v,
        a->net_wm_action_fs,
        a->net_wm_action_close,
        a->net_wm_action_desk,
        a->net_close_window,
        a->net_num_desktops,
        a->net_cur_desktop,
        a->net_wm_desktop,
        a->net_desktop_viewport,
        a->net_desktop_names,
        a->net_wm_user_time,
        a->net_wm_user_time_window,
        a->net_wm_sync_request,
        a->net_wm_sync_request_counter,
        a->net_startup_id,
        a->net_startup_info_begin,
        a->net_startup_info,
        a->net_wm_ping,
        a->net_showing_desktop,
        a->net_restack_window,
        a->net_wm_bypass_compositor,
        a->net_wm_fullscreen_monitors,
        a->net_wm_pid,
        a->net_wm_action_above,
        a->net_wm_action_below,
        a->net_wm_action_stick,
        a->net_wm_state_shaded,
        a->net_wm_action_shade,
        a->net_desktop_layout,
        a->net_wm_icon_geometry,
        a->net_wm_visible_name
    };

    int n = (max_count < WM_SUPPORTED_ATOM_COUNT) ? max_count : WM_SUPPORTED_ATOM_COUNT;
    for (int i = 0; i < n; i++) {
        out[i] = list[i];
    }
    return n;
}
