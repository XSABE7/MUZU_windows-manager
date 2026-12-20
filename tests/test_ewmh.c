// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <X11/Xatom.h>
#include "wm.h"
#include "ewmh.h"

int main(void) {
    // Test 1: _NET_WM_STATE action resolution (0=REMOVE, 1=ADD, 2=TOGGLE)
    assert(ewmh_resolve_state_action(0, 1) == 0);
    assert(ewmh_resolve_state_action(0, 0) == 0);
    assert(ewmh_resolve_state_action(1, 0) == 1);
    assert(ewmh_resolve_state_action(1, 1) == 1);
    assert(ewmh_resolve_state_action(2, 0) == 1);
    assert(ewmh_resolve_state_action(2, 1) == 0);
    assert(ewmh_resolve_state_action(99, 1) == 1);
    assert(ewmh_resolve_state_action(-1, 0) == 0);

    // Test 2: _NET_WM_STATE atom flag parsing
    const Atom A_FS = 10, A_MH = 11, A_MV = 12, A_HID = 13, A_OTHER = 99;
    EwmhStateFlags f1 = ewmh_parse_state_atoms(A_FS, None, A_FS, A_MH, A_MV, A_HID);
    assert(f1.has_fullscreen == 1 && f1.has_max_horz == 0 && f1.has_max_vert == 0 && f1.has_hidden == 0);

    EwmhStateFlags f2 = ewmh_parse_state_atoms(A_MH, A_MV, A_FS, A_MH, A_MV, A_HID);
    assert(f2.has_fullscreen == 0 && f2.has_max_horz == 1 && f2.has_max_vert == 1 && f2.has_hidden == 0);

    EwmhStateFlags f3 = ewmh_parse_state_atoms(A_OTHER, A_HID, A_FS, A_MH, A_MV, A_HID);
    assert(f3.has_fullscreen == 0 && f3.has_hidden == 1);

    // Test 3 (Review Focus #4): Fullscreen preserves and restores pre-fullscreen tiled geometry
    LayoutConfig cfg = {
        .screen_width = 1920,
        .screen_height = 1080,
        .master_count = 1,
        .top_inset = 32,
        .bottom_inset = 48,
        .current_workspace = 0
    };
    Client *head = NULL;
    client_add(&head, 501, CLIENT_TILED);
    Client *c = client_find(head, 501);
    assert(c->is_above == 0 && c->is_below == 0 && c->is_sticky == 0 &&
           c->demands_attention == 0 && c->is_urgent == 0 &&
           c->skip_taskbar == 0 && c->skip_pager == 0 && c->ignore_unmap == 0);
    c->x = 0;
    c->y = 32;
    c->width = 960;
    c->height = 1000;
    c->snap_state = SNAP_LEFT;
    c->is_maximized = 0;

    ewmh_apply_fullscreen(NULL, c, &cfg, 1);
    assert(c->is_fullscreen == 1);
    assert(c->x == 0 && c->y == 0);
    assert(c->width == 1920 && c->height == 1080);

    ewmh_apply_fullscreen(NULL, c, &cfg, 0);
    assert(c->is_fullscreen == 0);
    assert(c->mode == CLIENT_TILED);
    assert(c->snap_state == SNAP_LEFT);
    assert(c->x == 0 && c->y == 32);
    assert(c->width == 960 && c->height == 1000);
    assert(c->is_maximized == 0);

    // Test 4: Fullscreen entered from maximized state restores is_maximized == 1
    c->is_maximized = 1;
    c->mode = CLIENT_FLOATING;
    c->snap_state = SNAP_TOP;
    c->x = 0;
    c->y = 32;
    c->width = 1920;
    c->height = 1000;

    ewmh_apply_fullscreen(NULL, c, &cfg, 1);
    assert(c->is_fullscreen == 1);
    assert(c->saved_fs_maximized == 1);

    ewmh_apply_fullscreen(NULL, c, &cfg, 0);
    assert(c->is_fullscreen == 0);
    assert(c->is_maximized == 1);
    assert(c->snap_state == SNAP_TOP);
    assert(c->y == 32 && c->height == 1000);

    // Test 5: Null-safe EWMH property sync & _NET_ACTIVE_WINDOW resolution
    ewmh_sync_client_state(NULL, None, 1, 0, 0);
    assert(ewmh_resolve_active_window(NULL) == None);
    c->is_minimized = 0;
    c->ws_hidden = 0;
    assert(ewmh_resolve_active_window(c) == 501);
    c->ws_hidden = 1;
    assert(ewmh_resolve_active_window(c) == None);
    c->ws_hidden = 0;
    c->is_minimized = 1;
    assert(ewmh_resolve_active_window(c) == None);
    ewmh_set_active_window(NULL, None, None);

    // Test 6: Property type/format validation & 64-bit long desktop index bounds
    Atom fs_atoms[2] = { 99, 10 };
    assert(ewmh_atoms_contain((const unsigned char *)fs_atoms, 2, XA_ATOM, 32, 10) == 1);
    assert(ewmh_atoms_contain((const unsigned char *)fs_atoms, 2, XA_CARDINAL, 32, 10) == 0);
    assert(ewmh_atoms_contain((const unsigned char *)fs_atoms, 2, XA_ATOM, 8, 10) == 0);
    assert(ewmh_atoms_contain((const unsigned char *)fs_atoms, 0, XA_ATOM, 32, 10) == 0);

    assert(ewmh_parse_desktop_index(2L, 4) == 2);
    assert(ewmh_parse_desktop_index(-1L, 4) == -1);
    assert(ewmh_parse_desktop_index(4L, 4) == -1);
    assert(ewmh_parse_desktop_index(0x100000000L, 4) == -1);

    // Test 7: Fullscreen ConfigureRequest guard & drag/maximize state helpers
    c->mode = CLIENT_FLOATING;
    c->is_maximized = 0;
    c->is_fullscreen = 0;
    assert(ewmh_allows_client_configure(c) == 1);
    assert(ewmh_can_drag_client(c) == 1);
    assert(ewmh_begin_move_clears_maximized(c) == 0);

    c->is_fullscreen = 1;
    assert(ewmh_allows_client_configure(c) == 0);
    assert(ewmh_can_drag_client(c) == 0);
    assert(ewmh_can_drag_client(NULL) == 0);

    c->is_fullscreen = 0;
    c->is_maximized = 1;
    assert(ewmh_allows_client_configure(c) == 0);
    assert(ewmh_begin_move_clears_maximized(c) == 1);
    assert(c->is_maximized == 0);
    assert(ewmh_allows_client_configure(c) == 1);

    c->mode = CLIENT_TILED;
    assert(ewmh_allows_client_configure(c) == 0);

    // Test 8: Fullscreen ignores border_width and fills exact monitor size
    LayoutConfig fs_bcfg = {
        .screen_width = 1920,
        .screen_height = 1080,
        .master_count = 1,
        .top_inset = 32,
        .bottom_inset = 48,
        .current_workspace = 0,
        .border_width = 4
    };
    c->mode = CLIENT_FLOATING;
    c->is_maximized = 0;
    c->is_fullscreen = 0;
    c->x = 100;
    c->y = 100;
    c->width = 500;
    c->height = 400;
    ewmh_apply_fullscreen(NULL, c, &fs_bcfg, 1);
    assert(c->is_fullscreen == 1);
    assert(c->x == 0 && c->y == 0 && c->width == 1920 && c->height == 1080);
    ewmh_apply_fullscreen(NULL, c, &fs_bcfg, 0);

    // Test 8b: Framed fullscreen preserves titlebar_height and outer frame geometry
    c->frame = 7777;
    c->titlebar_height = 28;
    c->mode = CLIENT_FLOATING;
    c->is_maximized = 0;
    c->is_fullscreen = 0;
    c->x = 50;
    c->y = 60;
    c->width = 500;
    c->height = 428;
    ewmh_apply_fullscreen(NULL, c, &fs_bcfg, 1);
    assert(c->is_fullscreen == 1);
    assert(c->x == 0 && c->y == 0 && c->width == 1920 && c->height == 1080);
    ewmh_apply_fullscreen(NULL, c, &fs_bcfg, 0);
    assert(c->is_fullscreen == 0);
    assert(c->x == 50 && c->y == 60 && c->width == 500 && c->height == 428);
    assert(c->titlebar_height == 28);
    c->frame = None;
    c->titlebar_height = 0;

    // Test 9: Null-safe EWMH extended helpers & directional _NET_WM_MOVERESIZE geometry
    ewmh_sync_client_state_ex(NULL, None, 1, 1, 0, 1);
    ewmh_set_frame_extents(NULL, None, 0, 0, 0, 0);
    ewmh_set_allowed_actions(NULL, None, 1);
    ewmh_set_wm_state(NULL, None, 1);
    assert(ewmh_window_has_maximized_state(NULL, None) == 0);

    int rx = 0, ry = 0, rw = 0, rh = 0;
    // Top-left resize moves x/y and shrinks w/h, clamped at min 100x60
    wm_compute_resize_rect(100, 100, 400, 300, 50, 30, WM_MOVERESIZE_SIZE_TOPLEFT, 100, 60, &rx, &ry, &rw, &rh);
    assert(rx == 150 && ry == 130 && rw == 350 && rh == 270);
    wm_compute_resize_rect(100, 100, 400, 300, 350, 280, WM_MOVERESIZE_SIZE_TOPLEFT, 100, 60, &rx, &ry, &rw, &rh);
    assert(rx == 400 && ry == 340 && rw == 100 && rh == 60);
    // Right/bottom resize keeps x/y fixed
    wm_compute_resize_rect(100, 100, 400, 300, -350, -280, WM_MOVERESIZE_SIZE_BOTTOMRIGHT, 100, 60, &rx, &ry, &rw, &rh);
    assert(rx == 100 && ry == 100 && rw == 100 && rh == 60);
    // Left-edge resize changes only x and width
    wm_compute_resize_rect(200, 150, 300, 200, -40, 25, WM_MOVERESIZE_SIZE_LEFT, 100, 60, &rx, &ry, &rw, &rh);
    assert(rx == 160 && ry == 150 && rw == 340 && rh == 200);

    // Test 9b: Clamped resize respects app max, screen max, and resize increments
    SizeLimits rlim = { .min_w = 320, .min_h = 200, .max_w = 800, .max_h = 500,
                        .base_w = 20, .base_h = 20, .inc_w = 10, .inc_h = 20 };
    // Cannot shrink below app min 320x200
    wm_compute_resize_rect_clamped(100, 100, 400, 300, -250, -250, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                   &rlim, &rx, &ry, &rw, &rh);
    assert(rx == 100 && ry == 100 && rw == 320 && rh == 200);
    // Cannot grow above max 800x500
    wm_compute_resize_rect_clamped(100, 100, 400, 300, 900, 900, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                   &rlim, &rx, &ry, &rw, &rh);
    assert(rx == 100 && ry == 100 && rw == 800 && rh == 500);
    // Increment snapping (400 + 27 = 427 -> base 20 + 400 = 420; 300 + 35 = 335 -> base 20 + 300 = 320)
    wm_compute_resize_rect_clamped(100, 100, 400, 300, 27, 35, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                   &rlim, &rx, &ry, &rw, &rh);
    assert(rw == 420 && rh == 320);
    // Left/top edge anchors opposite corner when clamped to max_w/max_h
    wm_compute_resize_rect_clamped(300, 200, 400, 300, -900, -900, WM_MOVERESIZE_SIZE_TOPLEFT,
                                   &rlim, &rx, &ry, &rw, &rh);
    assert(rx + rw == 700 && ry + rh == 500 && rw == 800 && rh == 500);

    // Test 9c: Edge-bounded resize never grows past ANY monitor workarea edge or below 100x100
    SizeLimits wlim = { .min_w = 100, .min_h = 100, .max_w = 1280, .max_h = 688,
                        .base_w = 0, .base_h = 0, .inc_w = 1, .inc_h = 1 };
    wm_compute_resize_rect_in_bounds(300, 200, 400, 300, 1000, 1000, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     &wlim, 0, 32, 1280, 688, &rx, &ry, &rw, &rh);
    assert(rx == 300 && ry == 200 && rx + rw == 1280 && ry + rh == 720);
    wm_compute_resize_rect_in_bounds(300, 200, 400, 300, -1000, -1000, WM_MOVERESIZE_SIZE_TOPLEFT,
                                     &wlim, 0, 32, 1280, 688, &rx, &ry, &rw, &rh);
    assert(rx == 0 && ry == 32 && rx + rw == 700 && ry + rh == 500);
    wm_compute_resize_rect_in_bounds(300, 200, 400, 300, -1000, -1000, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     &wlim, 0, 32, 1280, 688, &rx, &ry, &rw, &rh);
    assert(rw == 100 && rh == 100);

    // Test 10: Extended _NET_WM_STATE parsing, layer exclusivity, urgency guard, stable layer sort
    const Atom A_ABV = 20, A_BLW = 21, A_STK = 22, A_ATT = 23, A_STB = 24, A_SPG = 25;
    EwmhExtStateFlags e1 = ewmh_parse_ext_state_atoms(A_ABV, A_STK, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG);
    assert(e1.has_above == 1 && e1.has_sticky == 1 && e1.has_below == 0 &&
           e1.has_demands_attention == 0 && e1.has_skip_taskbar == 0 && e1.has_skip_pager == 0);

    EwmhExtStateFlags e2 = ewmh_parse_ext_state_atoms(A_BLW, A_ATT, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG);
    assert(e2.has_below == 1 && e2.has_demands_attention == 1 && e2.has_above == 0);

    EwmhExtStateFlags e3 = ewmh_parse_ext_state_atoms(A_STB, A_SPG, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG);
    assert(e3.has_skip_taskbar == 1 && e3.has_skip_pager == 1);

    EwmhExtStateFlags e4 = ewmh_parse_ext_state_atoms(A_OTHER, None, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG);
    assert(e4.has_above == 0 && e4.has_below == 0 && e4.has_sticky == 0 &&
           e4.has_demands_attention == 0 && e4.has_skip_taskbar == 0 && e4.has_skip_pager == 0);

    c->is_above = 0;
    c->is_below = 0;
    ewmh_apply_layer_state(c, 1, 0);
    assert(c->is_above == 1 && c->is_below == 0);
    ewmh_apply_layer_state(c, 0, 1);
    assert(c->is_above == 0 && c->is_below == 1);
    ewmh_apply_layer_state(c, 1, 1);
    assert(c->is_above == 1 && c->is_below == 0);
    ewmh_apply_layer_state(c, 0, 0);
    assert(c->is_above == 0 && c->is_below == 0);
    ewmh_apply_layer_state(NULL, 1, 0);

    c->is_focused = 0;
    assert(ewmh_should_mark_attention(c, 1) == 1);
    assert(ewmh_should_mark_attention(c, 0) == 0);
    c->is_focused = 1;
    assert(ewmh_should_mark_attention(c, 1) == 0);
    assert(ewmh_should_mark_attention(NULL, 1) == 0);
    c->is_focused = 0;

    assert(ewmh_client_layer(NULL) == 1);
    c->is_fullscreen = 0; c->is_above = 0; c->is_below = 0;
    assert(ewmh_client_layer(c) == 1);
    c->is_below = 1;
    assert(ewmh_client_layer(c) == 0);
    c->is_below = 0; c->is_above = 1;
    assert(ewmh_client_layer(c) == 2);
    c->is_fullscreen = 1;
    assert(ewmh_client_layer(c) == 3);
    c->is_fullscreen = 0; c->is_above = 0; c->is_below = 0;

    Client above1 = { .win = 1, .is_above = 1 };
    Client normal1 = { .win = 2 };
    Client below1 = { .win = 3, .is_below = 1 };
    Client fs1 = { .win = 4, .is_fullscreen = 1, .is_below = 1 };
    Client normal2 = { .win = 5 };
    Client above2 = { .win = 6, .is_above = 1 };
    Client *layer_list[6] = { &above1, &normal1, &below1, &fs1, &normal2, &above2 };
    ewmh_sort_clients_by_layer(layer_list, 6);
    assert(layer_list[0] == &below1);
    assert(layer_list[1] == &normal1);
    assert(layer_list[2] == &normal2);
    assert(layer_list[3] == &above1);
    assert(layer_list[4] == &above2);
    assert(layer_list[5] == &fs1);
    ewmh_sort_clients_by_layer(NULL, 0);

    ewmh_sync_client_state_all(NULL, NULL);
    ewmh_read_initial_ext_states(NULL, NULL);
    assert(ewmh_window_has_urgency_hint(NULL, None) == 0);

    // Test 11: Transient dialogs inherit parent's effective layer (with cycle guard)
    Client *t_head = NULL;
    client_add(&t_head, 701, CLIENT_FLOATING); // ABOVE parent
    client_add(&t_head, 702, CLIENT_FLOATING); // normal child transient for 701
    client_add(&t_head, 703, CLIENT_FLOATING); // normal grandchild transient for 702
    client_add(&t_head, 704, CLIENT_FLOATING); // cycle A
    client_add(&t_head, 705, CLIENT_FLOATING); // cycle B
    Client *tp = client_find(t_head, 701);
    Client *tc = client_find(t_head, 702);
    Client *tg = client_find(t_head, 703);
    Client *ca = client_find(t_head, 704);
    Client *cb = client_find(t_head, 705);
    tp->is_above = 1;
    tc->transient_for = 701;
    tg->transient_for = 702;
    ca->transient_for = 705;
    cb->transient_for = 704;
    assert(ewmh_effective_client_layer(tp, t_head) == 2);
    assert(ewmh_effective_client_layer(tc, t_head) == 2);
    assert(ewmh_effective_client_layer(tg, t_head) == 2);
    assert(ewmh_effective_client_layer(ca, t_head) == 1);
    tp->is_fullscreen = 1;
    assert(ewmh_effective_client_layer(tc, t_head) == 3);
    Client *t_list[3] = { tp, tc, &normal1 };
    ewmh_sort_clients_by_effective_layer(t_list, 3, t_head);
    assert(t_list[0] == &normal1);
    assert(t_list[1] == tp);
    assert(t_list[2] == tc);

    // Test 12: Sticky desktop value helper handles both 32-bit 0xFFFFFFFF and LP64 sign-extended -1
    assert(ewmh_is_sticky_desktop_value(0xFFFFFFFFL) == 1);
    assert(ewmh_is_sticky_desktop_value(-1L) == 1);
    assert(ewmh_is_sticky_desktop_value(0L) == 0);
    assert(ewmh_is_sticky_desktop_value(3L) == 0);
    assert(ewmh_is_sticky_desktop_value(0x100000000L) == 0);
    assert(ewmh_window_has_sticky_desktop(NULL, None) == 0);

    client_remove(&t_head, 701);
    client_remove(&t_head, 702);
    client_remove(&t_head, 703);
    client_remove(&t_head, 704);
    client_remove(&t_head, 705);

    client_remove(&head, 501);
    printf("test_ewmh passed!\n");
    return 0;
}
