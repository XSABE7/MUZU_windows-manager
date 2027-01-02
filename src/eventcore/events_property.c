// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include "events_internal.h"
#include "actions.h"
#include "frame.h"
#include "framerender.h"
#include "client_props.h"
#include "ewmh.h"
#include "workspace.h"
#include "wm_sync.h"
#include "ping.h"
#include "colormap.h"
#include "anim_config.h"

static void apply_settings_reload(WmState *st) {
    int new_ws_count = config_get_workspace_count();
    if (new_ws_count != st->num_workspaces) {
        st->num_workspaces = new_ws_count;
        for (Client *curr = st->clients; curr; curr = curr->next) {
            if (curr->workspace >= st->num_workspaces) {
                int old_ws = curr->workspace;
                curr->workspace = st->num_workspaces - 1;
                if (old_ws >= 0 && old_ws < MAX_WORKSPACE_COUNT) {
                    for (int m = 0; m < MAX_MONITORS; m++) {
                        if (st->bsp_trees[m][old_ws].root != NULL) {
                            bsp_tree_remove(&st->bsp_trees[m][old_ws], curr->win);
                        }
                    }
                }
                if (curr->mode == CLIENT_TILED &&
                    !curr->is_minimized && !curr->is_fullscreen && !curr->is_maximized &&
                    curr->workspace >= 0 && curr->workspace < MAX_WORKSPACE_COUNT) {
                    int mon_idx = wm_client_monitor_idx(st, curr);
                    if (curr->is_sticky) {
                        int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                        for (int ws = 0; ws < ws_limit; ws++) {
                            bsp_tree_remove(&st->bsp_trees[mon_idx][ws], curr->win);
                            bsp_tree_insert(&st->bsp_trees[mon_idx][ws], curr->win, None, BSP_PRESEL_NONE, 0.5);
                        }
                    } else {
                        bsp_tree_insert(&st->bsp_trees[mon_idx][curr->workspace], curr->win, None, BSP_PRESEL_NONE, 0.5);
                    }
                }
                workspace_set_client_sticky(st->dpy, curr->win, curr->is_sticky, curr->workspace);
                if (curr->workspace == st->cfg.current_workspace && curr->ws_hidden) {
                    curr->ws_hidden = 0;
                    if (!curr->is_minimized && !curr->hidden_by_show_desktop && curr->win != None) {
                        Window outer = client_outer_win(curr);
                        workspace_set_slide_hint(st->dpy, outer, NULL);
                        workspace_set_anim_hint(st->dpy, outer, NULL);
                        XMapWindow(st->dpy, outer);
                    }
                }
            } else if (curr->is_sticky &&
                       curr->mode == CLIENT_TILED && !curr->is_minimized &&
                       !curr->is_fullscreen && !curr->is_maximized) {
                int mon_idx = wm_client_monitor_idx(st, curr);
                int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                for (int ws = 0; ws < ws_limit; ws++) {
                    bsp_tree_insert(&st->bsp_trees[mon_idx][ws], curr->win, None, BSP_PRESEL_NONE, 0.5);
                }
            }
        }
        for (int m = 0; m < MAX_MONITORS; m++) {
            for (int ws = st->num_workspaces; ws < MAX_WORKSPACE_COUNT; ws++) {
                bsp_tree_free(&st->bsp_trees[m][ws]);
                bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
            }
        }
        if (st->cfg.current_workspace >= st->num_workspaces) {
            wm_switch_to_workspace(st, st->num_workspaces - 1);
        } else {
            workspace_publish_ewmh(st->dpy, st->root, st->num_workspaces, st->cfg.current_workspace);
        }
        wm_refresh_struts_and_workarea(st);
    }
    int new_alttab = config_is_alttab_enabled();
    if (new_alttab != st->alttab_enabled) {
        st->alttab_enabled = new_alttab;
        wm_grab_alttab_keys(st, st->alttab_enabled);
        if (!st->alttab_enabled && st->alttab.is_visible) {
            XUngrabKeyboard(st->dpy, CurrentTime);
            alttab_hide(st->dpy, &st->alttab);
        }
    }
    wm_load_appearance_settings(st);
    if (anim_config_sync_picom() < 0) {
        fprintf(stderr, "muzuwm: warning: failed to sync picom animation config\n");
    }
    ClientMode next_behavior = config_get_new_window_behavior();
    int behavior_changed = (next_behavior != st->new_window_behavior);
    st->new_window_behavior = next_behavior;
    config_rules_load_window_rules(&st->rules);
    XUngrabKey(st->dpy, AnyKey, AnyModifier, st->root);
    shortcuts_load(&st->sc);
    shortcuts_grab_keys(st->dpy, st->root, &st->sc);
    if (st->alttab_enabled) {
        wm_grab_alttab_keys(st, 1);
    }
    if (behavior_changed) {
        wm_apply_new_window_behavior_change(st, next_behavior);
    }
    wm_apply_global_keyboard_layout(st, 0);
    for (Client *curr = st->clients; curr; curr = curr->next) {
        XUngrabButton(st->dpy, AnyButton, AnyModifier, curr->win);
        wm_grab_client_mod_buttons(st, curr->win);
        wm_update_client_focus_button_grabs(st->dpy, curr);
    }
    wm_reflow_all(st);
}

int wm_next_reload_timeout_ms(const WmState *st) {
    if (!st || !st->pending_settings_reload) {
        return -1;
    }
    unsigned long long now_ms = ev_monotonic_ms();
    int rem = 0;
    if (st->last_settings_reload_ms != 0 && now_ms >= st->last_settings_reload_ms &&
        (now_ms - st->last_settings_reload_ms) < 100ULL) {
        rem = (int)(100ULL - (now_ms - st->last_settings_reload_ms));
    }
    return rem;
}

void wm_flush_pending_reloads(WmState *st) {
    if (!st || !st->pending_settings_reload) {
        return;
    }
    unsigned long long now_ms = ev_monotonic_ms();
    if (st->last_settings_reload_ms == 0 || now_ms < st->last_settings_reload_ms ||
        (now_ms - st->last_settings_reload_ms) >= 100ULL) {
        st->pending_settings_reload = 0;
        st->last_settings_reload_ms = now_ms;
        apply_settings_reload(st);
    }
}

static Window read_client_leader(Display *dpy, Window win, Atom leader_atom) {
    if (!dpy || win == None || leader_atom == None) return None;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    Window leader = None;
    if (XGetWindowProperty(dpy, win, leader_atom, 0, 1L, False, XA_WINDOW,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) == Success && prop) {
        if (actual_type == XA_WINDOW && actual_format == 32 && nitems >= 1) {
            leader = (Window)((const unsigned long *)prop)[0];
        }
        XFree(prop);
    }
    return leader;
}

static void sync_visible_name(const WmState *st, const Client *c) {
    char raw_buf[1025];
    raw_buf[0] = '\0';
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    if (st->atoms.net_wm_name != None && st->atoms.utf8_string != None &&
        XGetWindowProperty(st->dpy, c->win, st->atoms.net_wm_name, 0, 256L, False,
                           st->atoms.utf8_string, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == st->atoms.utf8_string && actual_format == 8 && nitems > 0) {
            size_t copy_n = (nitems < sizeof(raw_buf) - 1) ? (size_t)nitems : (sizeof(raw_buf) - 1);
            size_t out_n = 0;
            while (out_n < copy_n && prop[out_n] != '\0') {
                raw_buf[out_n] = (char)prop[out_n];
                out_n++;
            }
            raw_buf[out_n] = '\0';
        }
        XFree(prop);
    }
    ewmh_sync_visible_name(st->dpy, c->win, st->atoms.net_wm_visible_name,
                           st->atoms.utf8_string, raw_buf[0] ? raw_buf : NULL, c->title);
}

void ev_handle_property_notify(WmState *st, XEvent *ev) {
    wm_update_x_time(st, ev->xproperty.time);
    Atom atom = ev->xproperty.atom;
    Window w = ev->xproperty.window;

    if (w == st->root && atom == st->atoms.muzu_reload_settings) {
        if (st->drag.client != NULL) {
            st->pending_settings_reload = 1;
            return;
        }
        unsigned long long now_ms = ev_monotonic_ms();
        if (st->last_settings_reload_ms != 0 && now_ms >= st->last_settings_reload_ms &&
            (now_ms - st->last_settings_reload_ms) < 100ULL) {
            st->pending_settings_reload = 1;
            return;
        }
        st->pending_settings_reload = 0;
        st->last_settings_reload_ms = now_ms;
        apply_settings_reload(st);
    } else if (w == st->root && atom == st->atoms.net_desktop_layout) {
        ewmh_read_desktop_layout(st->dpy, st->root, st->atoms.net_desktop_layout,
                                 &st->desktop_layout);
    } else if (atom == st->atoms.net_wm_strut || atom == st->atoms.net_wm_strut_partial) {
        StrutPartial sp;
        if (strut_read_window_property(st->dpy, w, &sp)) {
            strut_list_add_or_update(&st->strut_list, w, &sp);
        } else {
            strut_list_remove(&st->strut_list, w);
        }
        wm_refresh_struts_and_workarea(st);
        wm_reflow_all(st);
    } else {
        Client *c = client_find_by_any(st->clients, w);
        if (c) {
            if (atom == XA_WM_NAME || atom == st->atoms.net_wm_name) {
                client_get_title(st->dpy, c->win, c->title, sizeof(c->title));
                sync_visible_name(st, c);
                if (c->frame != None) frame_render_title(st, c);
                char esc_title[sizeof(c->title) * 6 + 1];
                ipc_json_escape(c->title, esc_title, sizeof(esc_title));
                char payload[sizeof(esc_title) + 64];
                snprintf(payload, sizeof(payload), "{\"window\":\"0x%lx\",\"title\":\"%s\"}",
                         (unsigned long)c->win, esc_title);
                ipc_broadcast_event(st, IPC_EV_TITLE, "title", payload);
            } else if (w == c->win && atom == st->atoms.net_wm_icon_geometry) {
                ewmh_read_icon_geometry(st->dpy, c, st->atoms.net_wm_icon_geometry);
            } else if (w == c->win && atom == st->atoms.net_wm_icon) {
                free(c->icon_data);
                c->icon_data = NULL;
                c->icon_w = c->icon_h = 0;
                c->icon_data = alttab_load_icon(st->dpy, c->win, ALTTAB_ICON_SIZE,
                                                &c->icon_w, &c->icon_h);
                if (c->frame != None) frame_render(st, c);
            } else if (w == c->win && atom == st->atoms.net_wm_pid) {
                c->pid = client_get_pid(st->dpy, c->win, st->atoms.net_wm_pid);
            } else if (w == c->win && atom == st->atoms.wm_client_machine) {
                client_get_string_prop(st->dpy, c->win, st->atoms.wm_client_machine,
                                       c->machine, sizeof(c->machine));
            } else if (w == c->win && atom == st->atoms.wm_window_role) {
                client_get_string_prop(st->dpy, c->win, st->atoms.wm_window_role,
                                       c->role, sizeof(c->role));
            } else if (atom == XA_WM_NORMAL_HINTS) {
                c->can_fullscreen = client_supports_fullscreen(st->dpy, c->win);
                c->can_resize = client_supports_resize(st->dpy, c->win);
                if (c->frame != None) {
                    frame_layout_subwindows(st, c);
                    ewmh_set_frame_extents(st->dpy, c->win, c->frame_l, c->frame_r, c->frame_t, c->frame_b);
                    frame_render(st, c);
                }
            } else if (w == c->win && atom == st->atoms.net_wm_bypass_compositor) {
                wm_sync_bypass_compositor(st, c);
            } else if (w == c->win && atom == st->atoms.wm_protocols) {
                c->supports_ping = wm_ping_client_supports(st->dpy, c->win, st->atoms.net_wm_ping) ? 1U : 0U;
            } else if (w == c->win && atom == st->atoms.wm_colormap_windows) {
                wm_colormap_read_client(st, c);
                if (c->is_focused) {
                    wm_colormap_install_for_client(st, c);
                }
            } else if (w == c->win && atom == XA_WM_TRANSIENT_FOR) {
                Window raw_trans = client_get_transient_for(st->dpy, c->win);
                Window new_trans = (raw_trans != c->win && raw_trans != st->root) ? raw_trans : None;
                unsigned int new_gt = (unsigned int)ewmh_client_is_group_transient(
                    c->win, raw_trans, st->root, c->client_leader);
                if (new_trans != c->transient_for || new_gt != c->is_group_transient) {
                    c->transient_for = new_trans;
                    c->is_group_transient = new_gt;
                    wm_restack_layers(st);
                }
            } else if (w == c->win && atom == st->atoms.wm_client_leader) {
                Window new_leader = read_client_leader(st->dpy, c->win, st->atoms.wm_client_leader);
                Window raw_trans = client_get_transient_for(st->dpy, c->win);
                unsigned int new_gt = (unsigned int)ewmh_client_is_group_transient(
                    c->win, raw_trans, st->root, new_leader);
                if (new_leader != c->client_leader || new_gt != c->is_group_transient) {
                    c->client_leader = new_leader;
                    c->is_group_transient = new_gt;
                    wm_restack_layers(st);
                }
            } else if (w == c->win && atom == st->atoms.net_wm_user_time) {
                Time ut = CurrentTime;
                if (ewmh_window_read_user_time(st->dpy, c->win, &ut)) {
                    c->has_user_time = 1;
                    c->user_time = ut;
                }
            } else if (w == c->win && atom == st->atoms.net_wm_user_time_window) {
                Window utw = ewmh_window_read_user_time_window(st->dpy, c->win);
                if (utw != c->user_time_win) {
                    c->user_time_win = utw;
                    if (utw != None) {
                        XSelectInput(st->dpy, utw, PropertyChangeMask);
                        Time ut = CurrentTime;
                        if (ewmh_window_read_user_time(st->dpy, utw, &ut)) {
                            c->has_user_time = 1;
                            c->user_time = ut;
                        }
                    }
                }
            } else if (w == c->win && atom == XA_WM_HINTS) {
                int urgent = ewmh_window_has_urgency_hint(st->dpy, c->win);
                int want = ewmh_should_mark_attention(c, urgent);
                if (want != (int)c->is_urgent) {
                    int prev_eff = (c->demands_attention || c->is_urgent);
                    c->is_urgent = (unsigned int)want;
                    int next_eff = (c->demands_attention || c->is_urgent);
                    if (prev_eff != next_eff) {
                        ewmh_sync_client_state_all(st->dpy, c);
                    }
                }
            } else if (w == c->win &&
                       (atom == st->atoms.motif_wm_hints || atom == st->atoms.gtk_frame_extents)) {
                c->is_csd = client_is_csd(st->dpy, c->win);
                c->mwm_funcs = client_get_motif_functions(st->dpy, c->win);
                int mwm_decor = client_get_motif_decorations(st->dpy, c->win);
                int shaped = client_is_shaped(st->dpy, c->win);
                int want_dec = st->ssd_enabled && (st->ob_theme != NULL) &&
                               client_should_decorate((int)c->is_csd, (int)c->is_splash,
                                                      (int)c->is_borderless, mwm_decor, shaped);
                c->is_undecorated = want_dec ? 0U : 1U;
                if (!want_dec && c->frame != None) {
                    if (c->mode == CLIENT_FLOATING && !c->is_fullscreen && !c->is_maximized) {
                        int ix = c->x, iy = c->y, iw = c->width, ih = c->height;
                        frame_outer_to_inner(c->x, c->y, c->width, c->height,
                                             c->frame_l, c->frame_r, c->frame_t, c->frame_b,
                                             &ix, &iy, &iw, &ih);
                        c->x = ix; c->y = iy; c->width = iw; c->height = ih;
                    }
                    frame_destroy(st, c, !client_is_hidden(c));
                    ewmh_set_frame_extents(st->dpy, c->win, 0, 0, 0, 0);
                } else if (want_dec && c->frame == None && !c->is_fullscreen) {
                    if (c->mode == CLIENT_FLOATING && !c->is_maximized) {
                        int fl = 0, fr = 0, ft = 0, fb = 0;
                        frame_compute_extents(st->ob_theme, (int)c->can_resize, 0, 0, 1,
                                              &fl, &fr, &ft, &fb);
                        int ox = c->x, oy = c->y, ow = c->width, oh = c->height;
                        frame_inner_to_outer(c->x, c->y, c->width, c->height,
                                             fl, fr, ft, fb, &ox, &oy, &ow, &oh);
                        c->x = ox; c->y = oy; c->width = ow; c->height = oh;
                    }
                    frame_create(st, c);
                    if (c->frame != None) {
                        ewmh_set_frame_extents(st->dpy, c->win, c->frame_l, c->frame_r, c->frame_t, c->frame_b);
                        if (!client_is_hidden(c)) XMapWindow(st->dpy, c->frame);
                        frame_render(st, c);
                    }
                } else if (c->frame != None) {
                    frame_render(st, c);
                }
                wm_client_sync_geometry(st, c);
                ewmh_set_allowed_actions_mwm(st->dpy, c->win, (int)c->can_fullscreen, c->mwm_funcs);
            } else if (w == c->win && atom == st->atoms.net_wm_sync_request_counter &&
                       st->has_xsync) {
                wm_sync_client_attach(st->dpy, c, st->atoms.net_wm_sync_request_counter);
            }
        } else if (atom == st->atoms.net_wm_user_time) {
            for (Client *curr = st->clients; curr; curr = curr->next) {
                if (curr->user_time_win == w) {
                    Time ut = CurrentTime;
                    if (ewmh_window_read_user_time(st->dpy, w, &ut)) {
                        curr->has_user_time = 1;
                        curr->user_time = ut;
                    }
                    break;
                }
            }
        }
    }
}

