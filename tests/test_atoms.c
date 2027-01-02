// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "atoms.h"

static int contains_atom(const Atom *list, int count, Atom target) {
    for (int i = 0; i < count; i++) {
        if (list[i] == target) return 1;
    }
    return 0;
}

int main(void) {
    // 1. Validate atom name table
    size_t count = 0;
    const char *const *names = wm_atoms_names(&count);
    assert(names != NULL);
    assert(count == WM_ATOM_COUNT);
    assert(count == 84);

    for (size_t i = 0; i < count; i++) {
        assert(names[i] != NULL);
        size_t len = strlen(names[i]);
        assert(len > 0 && len < 48);
        for (size_t j = i + 1; j < count; j++) {
            assert(strcmp(names[i], names[j]) != 0);
        }
    }
    assert(strcmp(names[0], "_NET_SUPPORTED") == 0);
    assert(strcmp(names[count - 1], "_NET_WM_VISIBLE_NAME") == 0);
    assert(strcmp(names[count - 2], "_NET_WM_ICON_GEOMETRY") == 0);
    assert(strcmp(names[count - 3], "_NET_DESKTOP_LAYOUT") == 0);
    assert(strcmp(names[count - 4], "_NET_WM_ACTION_STICK") == 0);
    assert(strcmp(names[count - 9], "_NET_WM_PID") == 0);
    assert(strcmp(names[count - 15], "SM_CLIENT_ID") == 0);

    // 2. NULL display zeroes all fields cleanly and NULL struct is safe
    WmAtoms atoms;
    memset(&atoms, 0x5A, sizeof(atoms));
    wm_atoms_init(NULL, &atoms);
    assert(atoms.net_supported == None);
    assert(atoms.net_client_list == None);
    assert(atoms.wm_change_state == None);
    assert(atoms.motif_wm_hints == None);
    assert(atoms.gtk_frame_extents == None);
    assert(atoms.utf8_string == None);
    assert(atoms.muzu_reload_settings == None);
    assert(atoms.net_startup_id == None);
    assert(atoms.net_startup_info_begin == None);
    assert(atoms.net_startup_info == None);
    assert(atoms.net_wm_ping == None);
    assert(atoms.net_showing_desktop == None);
    assert(atoms.net_wm_state_shaded == None);
    assert(atoms.net_wm_action_shade == None);
    assert(atoms.net_restack_window == None);
    assert(atoms.net_wm_bypass_compositor == None);
    assert(atoms.net_wm_fullscreen_monitors == None);
    assert(atoms.wm_protocols == None);
    assert(atoms.wm_colormap_windows == None);
    assert(atoms.sm_client_id == None);
    assert(atoms.net_desktop_layout == None);
    assert(atoms.net_wm_icon_geometry == None);
    assert(atoms.net_wm_visible_name == None);
    wm_atoms_init(NULL, NULL);

    // 3. Populate distinct synthetic IDs and check _NET_SUPPORTED list
    Atom id = 100;
    atoms.net_supported = id++;
    atoms.net_supporting_wm_check = id++;
    atoms.net_client_list = id++;
    atoms.net_client_list_stacking = id++;
    atoms.net_wm_strut = id++;
    atoms.net_wm_strut_partial = id++;
    atoms.net_workarea = id++;
    atoms.net_active = id++;
    atoms.net_wm_name = id++;
    atoms.net_wm_window_type = id++;
    atoms.net_wm_type_desktop = id++;
    atoms.net_wm_type_dock = id++;
    atoms.net_wm_type_notify = id++;
    atoms.net_wm_type_dialog = id++;
    atoms.net_wm_type_splash = id++;
    atoms.net_wm_type_utility = id++;
    atoms.net_wm_state = id++;
    atoms.net_wm_state_fullscreen = id++;
    atoms.net_wm_state_max_horz = id++;
    atoms.net_wm_state_max_vert = id++;
    atoms.net_wm_state_hidden = id++;
    atoms.net_wm_state_focused = id++;
    atoms.net_wm_state_above = id++;
    atoms.net_wm_state_below = id++;
    atoms.net_wm_state_sticky = id++;
    atoms.net_wm_state_demands_attention = id++;
    atoms.net_wm_state_skip_taskbar = id++;
    atoms.net_wm_state_skip_pager = id++;
    atoms.net_wm_state_modal = id++;
    atoms.net_wm_moveresize = id++;
    atoms.net_moveresize_window = id++;
    atoms.net_frame_extents = id++;
    atoms.net_request_frame_extents = id++;
    atoms.net_wm_allowed_actions = id++;
    atoms.net_wm_action_move = id++;
    atoms.net_wm_action_resize = id++;
    atoms.net_wm_action_min = id++;
    atoms.net_wm_action_max_h = id++;
    atoms.net_wm_action_max_v = id++;
    atoms.net_wm_action_fs = id++;
    atoms.net_wm_action_close = id++;
    atoms.net_wm_action_desk = id++;
    atoms.net_close_window = id++;
    atoms.net_num_desktops = id++;
    atoms.net_cur_desktop = id++;
    atoms.net_wm_desktop = id++;
    atoms.net_desktop_viewport = id++;
    atoms.net_desktop_names = id++;
    atoms.net_wm_user_time = id++;
    atoms.net_wm_user_time_window = id++;
    atoms.net_wm_sync_request = id++;
    atoms.net_wm_sync_request_counter = id++;
    atoms.wm_change_state = id++;
    atoms.motif_wm_hints = id++;
    atoms.gtk_frame_extents = id++;
    atoms.utf8_string = id++;
    atoms.muzu_reload_settings = id++;
    atoms.net_startup_id = id++;
    atoms.net_startup_info_begin = id++;
    atoms.net_startup_info = id++;
    atoms.net_wm_ping = id++;
    atoms.net_showing_desktop = id++;
    atoms.net_wm_state_shaded = id++;
    atoms.net_wm_action_shade = id++;
    atoms.net_restack_window = id++;
    atoms.net_wm_bypass_compositor = id++;
    atoms.net_wm_fullscreen_monitors = id++;
    atoms.wm_protocols = id++;
    atoms.wm_colormap_windows = id++;
    atoms.sm_client_id = id++;
    atoms.net_wm_window_opacity = id++;
    atoms.net_wm_icon = id++;
    atoms.net_wm_type_popup_menu = id++;
    atoms.wm_client_leader = id++;
    atoms.manager = id++;
    atoms.net_wm_pid = id++;
    atoms.wm_client_machine = id++;
    atoms.wm_window_role = id++;
    atoms.net_wm_action_above = id++;
    atoms.net_wm_action_below = id++;
    atoms.net_wm_action_stick = id++;
    atoms.net_desktop_layout = id++;
    atoms.net_wm_icon_geometry = id++;
    atoms.net_wm_visible_name = id++;
    assert(id == 100 + WM_ATOM_COUNT);

    Atom supported[80];
    int nsup = wm_atoms_get_supported_list(&atoms, supported, 80);
    assert(nsup == WM_SUPPORTED_ATOM_COUNT);
    assert(nsup == 69);
    for (int i = 0; i < nsup; i++) {
        assert(supported[i] != None);
        for (int j = i + 1; j < nsup; j++) {
            assert(supported[i] != supported[j]);
        }
    }
    assert(contains_atom(supported, nsup, atoms.net_supported) == 1);
    assert(contains_atom(supported, nsup, atoms.net_client_list) == 1);
    assert(contains_atom(supported, nsup, atoms.net_client_list_stacking) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_above) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_below) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_sticky) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_demands_attention) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_skip_taskbar) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_skip_pager) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_modal) == 1);
    assert(contains_atom(supported, nsup, atoms.net_moveresize_window) == 1);
    assert(contains_atom(supported, nsup, atoms.net_request_frame_extents) == 1);
    assert(contains_atom(supported, nsup, atoms.net_desktop_viewport) == 1);
    assert(contains_atom(supported, nsup, atoms.net_desktop_names) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_user_time) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_user_time_window) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_sync_request) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_sync_request_counter) == 1);
    assert(contains_atom(supported, nsup, atoms.net_startup_id) == 1);
    assert(contains_atom(supported, nsup, atoms.net_startup_info_begin) == 1);
    assert(contains_atom(supported, nsup, atoms.net_startup_info) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_ping) == 1);
    assert(contains_atom(supported, nsup, atoms.net_showing_desktop) == 1);
    assert(contains_atom(supported, nsup, atoms.net_restack_window) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_bypass_compositor) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_fullscreen_monitors) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_pid) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_action_above) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_action_below) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_action_stick) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_state_shaded) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_action_shade) == 1);
    assert(contains_atom(supported, nsup, atoms.net_desktop_layout) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_icon_geometry) == 1);
    assert(contains_atom(supported, nsup, atoms.net_wm_visible_name) == 1);

    // Non-advertised internal/protocol atoms must stay excluded
    assert(contains_atom(supported, nsup, atoms.wm_change_state) == 0);
    assert(contains_atom(supported, nsup, atoms.motif_wm_hints) == 0);
    assert(contains_atom(supported, nsup, atoms.gtk_frame_extents) == 0);
    assert(contains_atom(supported, nsup, atoms.utf8_string) == 0);
    assert(contains_atom(supported, nsup, atoms.muzu_reload_settings) == 0);
    assert(contains_atom(supported, nsup, atoms.wm_protocols) == 0);
    assert(contains_atom(supported, nsup, atoms.wm_colormap_windows) == 0);
    assert(contains_atom(supported, nsup, atoms.sm_client_id) == 0);
    assert(contains_atom(supported, nsup, atoms.wm_client_machine) == 0);
    assert(contains_atom(supported, nsup, atoms.wm_window_role) == 0);
    assert(contains_atom(supported, nsup, atoms.net_wm_window_opacity) == 0);
    assert(contains_atom(supported, nsup, atoms.net_wm_icon) == 0);
    assert(contains_atom(supported, nsup, atoms.manager) == 0);

    // 4. Truncation and NULL guards
    assert(wm_atoms_get_supported_list(&atoms, supported, 5) == 5);
    assert(wm_atoms_get_supported_list(NULL, supported, 69) == 0);
    assert(wm_atoms_get_supported_list(&atoms, NULL, 69) == 0);
    assert(wm_atoms_get_supported_list(&atoms, supported, 0) == 0);
    assert(wm_atoms_get_supported_list(&atoms, supported, -1) == 0);

    printf("test_atoms passed!\n");
    return 0;
}
