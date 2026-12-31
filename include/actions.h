// this for MUZU made in 11-29-2026 11:16:08 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium, peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_ACTIONS_H
#define MUZU_ACTIONS_H

#include "wm_state.h"

void wm_load_appearance_settings(WmState *st);
void wm_apply_global_keyboard_layout(WmState *st, int force);
void wm_cycle_global_xkb_group(WmState *st);
void wm_launch_settings_app(void);
#define WM_LAUNCHER_CMD \
    "if command -v rofi >/dev/null 2>&1; then " \
    "  exec rofi -show drun; " \
    "elif command -v xfce4-appfinder >/dev/null 2>&1; then " \
    "  exec xfce4-appfinder --collapsed; " \
    "elif command -v dmenu_run >/dev/null 2>&1; then " \
    "  exec dmenu_run; " \
    "fi"

void wm_spawn_launcher(void);
void wm_spawn_terminal(void);
void wm_desktop_menu_callback(int action_id, void *userdata);
void wm_dismiss_desktop_menu(WmState *st);
void wm_window_menu_callback(int action_id, void *userdata);
void wm_dismiss_window_menu(WmState *st);

void wm_grab_client_mod_buttons(WmState *st, Window w);
void wm_update_client_focus_button_grabs(Display *d, const Client *c);
void wm_cancel_active_drag(WmState *st);
void wm_start_client_drag(WmState *st, Client *c, int is_resize, int resize_dir,
                          int start_x, int start_y);
void wm_grab_alttab_keys(WmState *st, int enable);
void wm_start_alttab_switcher(WmState *st, int same_app_only, int reverse);

int wm_get_pointer_monitor(WmState *st, int *out_px, int *out_py);
int wm_client_monitor_idx(const WmState *st, const Client *c);
void wm_monitor_layout_for_client(WmState *st, const Client *c, LayoutConfig *out_cfg);
void wm_refresh_struts_and_workarea(WmState *st);
void wm_reflow_all(WmState *st);
void wm_sync_client_deco_frame(WmState *st, Client *c, int map_now);
void wm_apply_new_window_behavior_change(WmState *st, ClientMode next_mode);
void wm_migrate_disconnected_monitors(WmState *st);

void wm_set_focused_client(WmState *st, Client *c);
void wm_set_focused_client_at(WmState *st, Client *c, Time focus_time);
void wm_update_x_time(WmState *st, Time t);
void wm_sync_focus_state(WmState *st, Client *c);
void wm_raise_client_with_transients(WmState *st, Client *target_c);
void wm_restack_layers(WmState *st);
void wm_restack_client_relative(WmState *st, Client *c, Window sibling, int detail);
void wm_update_ewmh_client_list(WmState *st);

void wm_sync_bypass_compositor(WmState *st, Client *c);
void wm_set_client_shaded(WmState *st, Client *c, int want);
void wm_set_client_sticky(WmState *st, Client *c, int want, int *out_reflow, int *out_restack);
void wm_apply_fullscreen_monitors(WmState *st, Client *c, const int indices[4]);
void wm_set_showing_desktop(WmState *st, int want);

void wm_activate_client(WmState *st, Client *target_c);
void wm_switch_to_workspace(WmState *st, int target_ws);
void wm_move_client_to_workspace(WmState *st, Client *c, int target_ws);
void wm_focus_monitor_step(WmState *st, int delta);
void wm_move_client_to_monitor_step(WmState *st, Client *c, int delta);
void wm_minimize_client(WmState *st, Client *c);
void wm_close_client(WmState *st, Client *c);
void wm_client_call_back_slot(WmState *st, int slot);
void wm_toggle_maximize_client(WmState *st, Client *c);
void wm_apply_fullscreen_client(WmState *st, Client *c, int want);
void wm_bsp_remove_client(WmState *st, Client *c);
void wm_bsp_place_client_snap(WmState *st, Client *c, SnapState snap);
void wm_place_client_half_snap(WmState *st, Client *c, SnapState snap);
void wm_bsp_focus_dir(WmState *st, Client *focused, BspDir dir);
void wm_bsp_swap_dir(WmState *st, Client *focused, BspDir dir);
void wm_bsp_rotate(WmState *st, Client *focused, int degrees);
void wm_bsp_flip(WmState *st, Client *focused, BspFlipAxis axis);
void wm_bsp_balance(WmState *st, Client *focused);
void wm_bsp_equalize(WmState *st, Client *focused);

void wm_client_manage(WmState *st, Window w);
void wm_client_teardown(WmState *st, Window w);
void wm_client_teardown_ex(WmState *st, Window w, int remap_client);
void wm_client_teardown_foreign(WmState *st, Window w);

#endif
