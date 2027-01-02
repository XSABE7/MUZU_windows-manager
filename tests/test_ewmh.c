// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <X11/Xatom.h>
#include "wm.h"
#include "ewmh.h"

static void test_group_leader_normal_windows_independent(void) {
    Client *head = NULL;
    client_add(&head, 801, CLIENT_FLOATING);
    client_add(&head, 802, CLIENT_FLOATING);
    Client *a = client_find(head, 801);
    Client *b = client_find(head, 802);

    assert(a->client_leader == None && a->is_group_transient == 0);
    assert(b->client_leader == None && b->is_group_transient == 0);

    a->client_leader = 0x100;
    b->client_leader = 0x100;
    a->is_group_transient = 0;
    b->is_group_transient = 0;
    a->is_modal = 1;
    a->workspace = 0;
    b->workspace = 0;

    assert(ewmh_client_is_group_transient(a->win, None, 0x1, a->client_leader) == 0);
    assert(ewmh_client_is_group_transient(a->win, a->win, 0x1, a->win) == 0);
    assert(ewmh_client_is_group_transient(a->win, 0x1, 0x1, a->client_leader) == 1);
    assert(ewmh_client_is_group_transient(a->win, 0x100, 0x1, a->client_leader) == 1);
    assert(ewmh_client_is_group_transient(a->win, 0x999, 0x1, a->client_leader) == 0);

    assert(ewmh_is_same_group_transient(a, b) == 0);
    assert(ewmh_is_same_group_transient(b, a) == 0);
    assert(ewmh_is_transient_descendant(a, b, head) == 0);
    assert(ewmh_is_transient_descendant(b, a, head) == 0);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == NULL);

    /* Ordinary windows sharing WM_CLIENT_LEADER do not leak layers or force stacking order. */
    a->is_above = 1;
    assert(ewmh_effective_client_layer(b, head) == 1);
    Client *order[2] = { a, b };
    a->is_above = 0;
    ewmh_sort_clients_with_transients(order, 2, head);
    assert(order[0] == a && order[1] == b);

    client_remove(&head, 801);
    client_remove(&head, 802);
}

static void test_group_transient_modal_redirects_focus(void) {
    Client *head = NULL;
    client_add(&head, 811, CLIENT_FLOATING); /* B: sibling sharing leader */
    client_add(&head, 812, CLIENT_FLOATING); /* M: group-transient modal */
    client_add(&head, 813, CLIENT_FLOATING); /* X: unrelated leader */
    client_add(&head, 814, CLIENT_FLOATING); /* M2: peer group-transient modal */
    client_add(&head, 0x100, CLIENT_FLOATING); /* L: leader window itself */
    Client *b = client_find(head, 811);
    Client *m = client_find(head, 812);
    Client *x = client_find(head, 813);
    Client *m2 = client_find(head, 814);
    Client *l = client_find(head, 0x100);

    b->client_leader = 0x100;
    b->workspace = 0;
    m->client_leader = 0x100;
    m->is_group_transient = 1;
    m->is_modal = 1;
    m->workspace = 0;
    x->client_leader = 0x200;
    x->workspace = 0;
    m2->client_leader = 0x100;
    m2->is_group_transient = 1;
    m2->is_modal = 0; /* keep m as the sole active modal when asserting == m */
    m2->workspace = 0;
    l->workspace = 0;

    assert(ewmh_is_same_group_transient(m, b) == 1);
    assert(ewmh_is_same_group_transient(m, l) == 1);
    assert(ewmh_is_same_group_transient(m, x) == 0);
    assert(ewmh_is_same_group_transient(m, m2) == 0);
    assert(ewmh_is_same_group_transient(m2, m) == 0);
    assert(ewmh_is_transient_descendant(m, b, head) == 1);
    assert(ewmh_is_transient_descendant(b, m, head) == 0);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == m);
    assert(ewmh_find_active_modal_descendant(head, l, 0) == m);
    assert(ewmh_find_active_modal_descendant(head, x, 0) == NULL);
    assert(ewmh_find_active_modal_descendant(head, m, 0) == NULL);

    /* Peer group-transient modal must not mutually block m either. */
    m2->is_modal = 1;
    assert(ewmh_find_active_modal_descendant(head, m, 0) == NULL);
    assert(ewmh_find_active_modal_descendant(head, m2, 0) == NULL);
    m2->is_modal = 0;

    /* Different workspace must not redirect focus. */
    assert(ewmh_find_active_modal_descendant(head, b, 1) == NULL);

    /* Group-transient dialog sorts above its group sibling. */
    Client *arr[2] = { m, b };
    ewmh_sort_clients_with_transients(arr, 2, head);
    assert(arr[0] == b && arr[1] == m);

    /* Group-transient dialog inherits group layer. */
    b->is_above = 1;
    assert(ewmh_effective_client_layer(m, head) == 2);

    /* Hidden/minimized group-transient modal is skipped. */
    m->is_minimized = 1;
    m2->is_minimized = 1;
    assert(ewmh_find_active_modal_descendant(head, b, 0) == NULL);

    /* Explicit NULL client_leader on group-transient must not capture unrelated windows. */
    m->is_minimized = 0;
    m->client_leader = None;
    assert(ewmh_is_same_group_transient(m, b) == 0);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == NULL);

    client_remove(&head, 811);
    client_remove(&head, 812);
    client_remove(&head, 813);
    client_remove(&head, 814);
    client_remove(&head, 0x100);
}

static void test_multilevel_nested_modal_picks_deepest(void) {
    Client *head = NULL;
    client_add(&head, 821, CLIENT_FLOATING); /* P */
    client_add(&head, 822, CLIENT_FLOATING); /* M1 */
    client_add(&head, 823, CLIENT_FLOATING); /* M2 */
    Client *p = client_find(head, 821);
    Client *m1 = client_find(head, 822);
    Client *m2 = client_find(head, 823);

    p->workspace = 0;
    m1->workspace = 0;
    m1->transient_for = p->win;
    m1->is_modal = 1;
    m2->workspace = 0;
    m2->transient_for = m1->win;
    m2->is_modal = 1;

    assert(ewmh_find_active_modal_descendant(head, p, 0) == m2);
    m2->is_minimized = 1;
    assert(ewmh_find_active_modal_descendant(head, p, 0) == m1);
    m2->is_minimized = 0;
    m2->ws_hidden = 1;
    assert(ewmh_find_active_modal_descendant(head, p, 0) == m1);
    m2->ws_hidden = 0;
    m2->hidden_by_show_desktop = 1;
    assert(ewmh_find_active_modal_descendant(head, p, 0) == m1);

    /* Explicit modal child stacked on top of a group-transient modal picks deepest (M2). */
    p->client_leader = 0x300;
    m1->client_leader = 0x300;
    m1->transient_for = None;
    m1->is_group_transient = 1;
    m2->hidden_by_show_desktop = 0;
    assert(ewmh_find_active_modal_descendant(head, p, 0) == m2);
    m2->is_minimized = 1;
    assert(ewmh_find_active_modal_descendant(head, p, 0) == m1);

    client_remove(&head, 821);
    client_remove(&head, 822);
    client_remove(&head, 823);
}

static void test_group_transient_cross_workspace_no_bridge(void) {
    Client *head = NULL;
    client_add(&head, 841, CLIENT_FLOATING); /* B: sibling on ws 0 */
    client_add(&head, 842, CLIENT_FLOATING); /* M1: group-transient dialog on ws 1 */
    client_add(&head, 843, CLIENT_FLOATING); /* M2: modal child of M1 on ws 0 */
    Client *b = client_find(head, 841);
    Client *m1 = client_find(head, 842);
    Client *m2 = client_find(head, 843);

    b->client_leader = 0x400;
    b->workspace = 0;
    m1->client_leader = 0x400;
    m1->is_group_transient = 1;
    m1->workspace = 1;
    m2->client_leader = 0x400;
    m2->transient_for = m1->win;
    m2->is_modal = 1;
    m2->workspace = 0;

    /* Off-workspace group-transient M1 (ws 1) must NOT bridge M2 (ws 0) to B (ws 0) */
    assert(ewmh_is_transient_descendant(m1, b, head) == 0);
    assert(ewmh_is_transient_descendant(m2, b, head) == 0);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == NULL);

    /* Moving M1 onto ws 0 or making it sticky restores the bridge */
    m1->is_sticky = 1;
    assert(ewmh_is_transient_descendant(m1, b, head) == 1);
    assert(ewmh_is_transient_descendant(m2, b, head) == 1);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == m2);

    m1->is_sticky = 0;
    m1->workspace = 0;
    assert(ewmh_is_transient_descendant(m2, b, head) == 1);
    assert(ewmh_find_active_modal_descendant(head, b, 0) == m2);

    client_remove(&head, 841);
    client_remove(&head, 842);
    client_remove(&head, 843);
}

static void test_circular_transient_no_hang(void) {
    Client *head = NULL;
    client_add(&head, 831, CLIENT_FLOATING); /* A */
    client_add(&head, 832, CLIENT_FLOATING); /* B */
    client_add(&head, 833, CLIENT_FLOATING); /* C */
    Client *a = client_find(head, 831);
    Client *b = client_find(head, 832);
    Client *c = client_find(head, 833);

    a->transient_for = b->win;
    b->transient_for = c->win;
    c->transient_for = a->win;
    a->is_modal = 1;
    b->is_modal = 1;
    c->is_modal = 1;
    a->workspace = 0;
    b->workspace = 0;
    c->workspace = 0;
    c->is_above = 1;

    assert(ewmh_effective_client_layer(a, head) == 2);
    assert(ewmh_effective_client_layer(b, head) == 2);
    assert(ewmh_effective_client_layer(c, head) == 2);

    Client *cyc[3] = { c, b, a };
    ewmh_sort_clients_with_transients(cyc, 3, head);
    assert(cyc[0] != NULL && cyc[1] != NULL && cyc[2] != NULL);

    Client *m = ewmh_find_active_modal_descendant(head, a, 0);
    assert(m == b || m == c);

    client_remove(&head, 831);
    client_remove(&head, 832);
    client_remove(&head, 833);
}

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
    ewmh_sync_client_state_ex(NULL, None, 1, 0, 0, 0);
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

    // Test 8: Fullscreen fills exact monitor size
    LayoutConfig fs_bcfg = {
        .screen_width = 1920,
        .screen_height = 1080,
        .top_inset = 32,
        .bottom_inset = 48,
        .current_workspace = 0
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

    // Test 8b: Unreparented fullscreen preserves original geometry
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

    // Test 9: Null-safe EWMH extended helpers & directional _NET_WM_MOVERESIZE geometry
    ewmh_sync_client_state_ex(NULL, None, 1, 1, 0, 1);
    ewmh_set_frame_extents(NULL, None, 0, 0, 0, 0);
    ewmh_set_allowed_actions_ex(NULL, None, 1);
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

    // Test 13: _NET_WM_STATE_MODAL, nested transient stacking, modal focus redirection
    const Atom A_MODAL = 26;
    EwmhExtStateFlags em = ewmh_parse_ext_state_atoms_ex(A_MODAL, None, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG, A_MODAL);
    assert(em.has_modal == 1 && em.has_above == 0);
    tp->is_fullscreen = 0; tp->is_above = 0; tp->workspace = 0;
    tc->is_modal = 1; tc->workspace = 0;
    tg->is_modal = 1; tg->workspace = 0;
    assert(ewmh_is_transient_descendant(tg, tp, t_head) == 1);
    assert(ewmh_is_transient_descendant(tp, tg, t_head) == 0);
    assert(ewmh_is_transient_descendant(ca, cb, t_head) == 1);
    assert(ewmh_find_active_modal_descendant(t_head, tp, 0) == tg); // Deepest modal child wins
    tg->is_minimized = 1;
    assert(ewmh_find_active_modal_descendant(t_head, tp, 0) == tc);
    tg->is_minimized = 0;
    // Out-of-order same-layer parent/child/grandchild list gets sorted parent -> child -> grandchild
    Client *nested[3] = { tg, tp, tc };
    ewmh_sort_clients_with_transients(nested, 3, t_head);
    assert(nested[0] == tp && nested[1] == tc && nested[2] == tg);

    // Test 14: _NET_WM_USER_TIME wrap-safe comparison & focus-stealing policy
    assert(ewmh_timestamp_is_older(100, 200) == 1);
    assert(ewmh_timestamp_is_older(200, 100) == 0);
    assert(ewmh_timestamp_is_older(0xFFFFFFF0UL, 0x00000010UL) == 1); // Wraparound
    assert(ewmh_should_focus_on_map(0, 0, 0, 100, 1) == 0);
    assert(ewmh_should_focus_on_map(1, 1, 0, 100, 1) == 0);   // user_time=0 forbids focus
    assert(ewmh_should_focus_on_map(1, 1, 50, 100, 1) == 0);  // older than last_user_time
    assert(ewmh_should_focus_on_map(1, 1, 150, 100, 1) == 1); // newer than last_user_time
    assert(ewmh_should_focus_on_map(1, 0, 0, 100, 1) == 1);   // unset -> default focus
    assert(ewmh_window_read_user_time(NULL, None, NULL) == 0);
    assert(ewmh_window_read_user_time_window(NULL, None) == None);

    // Test 15: _NET_MOVERESIZE_WINDOW gravity, extents & workarea clamping
    SizeLimits mlim = { .min_w = 100, .min_h = 80, .max_w = 1200, .max_h = 900,
                        .base_w = 0, .base_h = 0, .inc_w = 1, .inc_h = 1 };
    int mx = 0, my = 0, mw = 0, mh = 0;
    // SouthEastGravity with x=1000, y=700, w=400, h=300 and extents (2,2,28,2)
    long mr_flags = SouthEastGravity | (1L << 8) | (1L << 9) | (1L << 10) | (1L << 11);
    ewmh_resolve_moveresize_window_rect(mr_flags, NorthWestGravity,
                                        1000, 700, 400, 300,
                                        0, 0, 200, 200,
                                        2, 2, 28, 2,
                                        &mlim, 0, 0, 1920, 1080,
                                        &mx, &my, &mw, &mh);
    assert(mw == 404 && mh == 330);
    assert(mx == 1000 - 404 && my == 700 - 330);
    // Partial flags: only change X with StaticGravity
    ewmh_resolve_moveresize_window_rect(StaticGravity | (1L << 8), NorthWestGravity,
                                        50, 999, 999, 999,
                                        100, 200, 400, 300,
                                        4, 4, 24, 4,
                                        &mlim, 0, 0, 1920, 1080,
                                        &mx, &my, &mw, &mh);
    assert(mx == 46 && my == 200 && mw == 400 && mh == 300);
    // Clamp inside workarea when x/y exceeds right/bottom edge
    ewmh_resolve_moveresize_window_rect(NorthWestGravity | (1L << 8) | (1L << 9), NorthWestGravity,
                                        1800, 1000, 0, 0,
                                        100, 100, 400, 300,
                                        0, 0, 0, 0,
                                        &mlim, 0, 32, 1920, 1048,
                                        &mx, &my, &mw, &mh);
    assert(mx == 1520 && my == 780 && mw == 400 && mh == 300);

    // Test 16: _NET_WM_BYPASS_COMPOSITOR parser
    assert(ewmh_parse_bypass_compositor(0) == 0);
    assert(ewmh_parse_bypass_compositor(1) == 1);
    assert(ewmh_parse_bypass_compositor(2) == 2);
    assert(ewmh_parse_bypass_compositor(3) == 0);
    assert(ewmh_parse_bypass_compositor(-1) == 0);

    // Test 17: _NET_WM_FULLSCREEN_MONITORS bounding box & invalid indices
    Monitor fm_mons[3] = {
        { .x = 0,    .y = 0,   .width = 1920, .height = 1080, .primary = 1 },
        { .x = 1920, .y = 0,   .width = 1920, .height = 1080, .primary = 0 },
        { .x = 0,    .y = 1080,.width = 1280, .height = 720,  .primary = 0 }
    };
    int fx = 0, fy = 0, fw = 0, fh = 0;
    int idx_single[4] = { 1, 1, 1, 1 };
    assert(ewmh_compute_fullscreen_monitors_rect(fm_mons, 3, idx_single, &fx, &fy, &fw, &fh) == 1);
    assert(fx == 1920 && fy == 0 && fw == 1920 && fh == 1080);

    int idx_span[4] = { 0, 0, 0, 1 };
    assert(ewmh_compute_fullscreen_monitors_rect(fm_mons, 3, idx_span, &fx, &fy, &fw, &fh) == 1);
    assert(fx == 0 && fy == 0 && fw == 3840 && fh == 1080);

    int idx_lshape[4] = { 0, 2, 0, 1 };
    assert(ewmh_compute_fullscreen_monitors_rect(fm_mons, 3, idx_lshape, &fx, &fy, &fw, &fh) == 1);
    assert(fx == 0 && fy == 0 && fw == 3840 && fh == 1800);

    int idx_oob[4] = { 0, 3, 0, 1 };
    assert(ewmh_compute_fullscreen_monitors_rect(fm_mons, 3, idx_oob, &fx, &fy, &fw, &fh) == 0);
    int idx_neg[4] = { -1, 0, 0, 0 };
    assert(ewmh_compute_fullscreen_monitors_rect(fm_mons, 3, idx_neg, &fx, &fy, &fw, &fh) == 0);
    assert(ewmh_compute_fullscreen_monitors_rect(NULL, 3, idx_single, &fx, &fy, &fw, &fh) == 0);

    // Test 19: _NET_RESTACK_WINDOW detail validation
    assert(ewmh_restack_mode_valid(Above) == 1);
    assert(ewmh_restack_mode_valid(Below) == 1);
    assert(ewmh_restack_mode_valid(TopIf) == 1);
    assert(ewmh_restack_mode_valid(BottomIf) == 1);
    assert(ewmh_restack_mode_valid(Opposite) == 1);
    assert(ewmh_restack_mode_valid(99) == 0);
    assert(ewmh_restack_mode_valid(-1) == 0);

    // Test 20: _NET_SHOWING_DESKTOP hide eligibility
    Client sd = {0};
    sd.workspace = 1;
    assert(ewmh_should_show_desktop_hide(&sd, 1) == 1);
    assert(ewmh_should_show_desktop_hide(&sd, 0) == 0);
    sd.is_sticky = 1;
    assert(ewmh_should_show_desktop_hide(&sd, 0) == 1);
    sd.is_sticky = 0;
    sd.is_minimized = 1;
    assert(ewmh_should_show_desktop_hide(&sd, 1) == 0);
    sd.is_minimized = 0;
    sd.ws_hidden = 1;
    assert(ewmh_should_show_desktop_hide(&sd, 1) == 0);
    sd.ws_hidden = 0;
    sd.hidden_by_show_desktop = 1;
    assert(ewmh_should_show_desktop_hide(&sd, 1) == 0);
    assert(ewmh_should_show_desktop_hide(NULL, 1) == 0);
    // ewmh_resolve_active_window returns None when hidden_by_show_desktop is set
    assert(ewmh_resolve_active_window(&sd) == None);
    assert(client_is_hidden(&sd) == 1);
    sd.hidden_by_show_desktop = 0;
    assert(client_is_hidden(&sd) == 0);
    sd.is_minimized = 1;
    assert(client_is_hidden(&sd) == 1);
    sd.is_minimized = 0;
    sd.ws_hidden = 1;
    assert(client_is_hidden(&sd) == 1);
    assert(client_is_hidden(NULL) == 1);

    // Test 21: _NET_DESKTOP_LAYOUT parsing and coordinate mapping
    DesktopLayout dl;
    memset(&dl, 0, sizeof(dl));
    long dl_bad_neg[4] = { 0, -1, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_bad_neg, 4, &dl) == 0 && dl.valid == 0);
    long dl_bad_zero[4] = { 0, 0, 0, 0 };
    assert(ewmh_parse_desktop_layout(dl_bad_zero, 4, &dl) == 0 && dl.valid == 0);
    long dl_bad_ovf[4] = { 0, 100000, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_bad_ovf, 4, &dl) == 0 && dl.valid == 0);
    long dl_bad_ori[4] = { 2, 2, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_bad_ori, 4, &dl) == 0 && dl.valid == 0);
    long dl_bad_corner[4] = { 0, 2, 2, 4 };
    assert(ewmh_parse_desktop_layout(dl_bad_corner, 4, &dl) == 0 && dl.valid == 0);
    assert(ewmh_parse_desktop_layout(NULL, 4, &dl) == 0);
    long dl_short[2] = { 0, 2 };
    assert(ewmh_parse_desktop_layout(dl_short, 2, &dl) == 0);

    // Auto-compute cols when cols == 0
    long dl_auto_cols[4] = { 0, 0, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_auto_cols, 4, &dl) == 1 && dl.valid == 1);
    assert(dl.cols == 0 && dl.rows == 2 && dl.orientation == 0 && dl.starting_corner == 0);
    int dcol = -1, drow = -1;
    assert(ewmh_desktop_layout_coords(&dl, 5, 4, &dcol, &drow) == 1);
    assert(dcol == 1 && drow == 1); /* 3x2 grid: 0=(0,0) 1=(1,0) 2=(2,0) 3=(0,1) 4=(1,1) */

    // Auto-compute rows when rows == 0 (and 3-item property defaults starting_corner=0)
    long dl_auto_rows[3] = { 0, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_auto_rows, 3, &dl) == 1 && dl.valid == 1);
    assert(dl.cols == 2 && dl.rows == 0 && dl.starting_corner == 0);
    assert(ewmh_desktop_layout_coords(&dl, 5, 4, &dcol, &drow) == 1);
    assert(dcol == 0 && drow == 2); /* 2x3 grid: 4=(0,2) */

    // HORZ & VERT across all 4 starting corners on 2x2 grid
    long dl_h_tl[4] = { 0, 2, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_h_tl, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 1, &dcol, &drow) == 1 && dcol == 1 && drow == 0);
    long dl_h_tr[4] = { 0, 2, 2, 1 };
    assert(ewmh_parse_desktop_layout(dl_h_tr, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 0, &dcol, &drow) == 1 && dcol == 1 && drow == 0);
    long dl_h_br[4] = { 0, 2, 2, 2 };
    assert(ewmh_parse_desktop_layout(dl_h_br, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 0, &dcol, &drow) == 1 && dcol == 1 && drow == 1);
    long dl_h_bl[4] = { 0, 2, 2, 3 };
    assert(ewmh_parse_desktop_layout(dl_h_bl, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 0, &dcol, &drow) == 1 && dcol == 0 && drow == 1);

    long dl_v_tl[4] = { 1, 2, 2, 0 };
    assert(ewmh_parse_desktop_layout(dl_v_tl, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 1, &dcol, &drow) == 1 && dcol == 0 && drow == 1);
    long dl_v_tr[4] = { 1, 2, 2, 1 };
    assert(ewmh_parse_desktop_layout(dl_v_tr, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 1, &dcol, &drow) == 1 && dcol == 1 && drow == 1);
    long dl_v_br[4] = { 1, 2, 2, 2 };
    assert(ewmh_parse_desktop_layout(dl_v_br, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 1, &dcol, &drow) == 1 && dcol == 1 && drow == 0);
    long dl_v_bl[4] = { 1, 2, 2, 3 };
    assert(ewmh_parse_desktop_layout(dl_v_bl, 4, &dl) == 1);
    assert(ewmh_desktop_layout_coords(&dl, 4, 1, &dcol, &drow) == 1 && dcol == 0 && drow == 0);
    // Out-of-capacity workspace rejected
    assert(ewmh_desktop_layout_coords(&dl, 5, 4, &dcol, &drow) == 0);
    ewmh_read_desktop_layout(NULL, None, None, &dl);
    assert(dl.valid == 0);

    // Test 22: _NET_WM_ICON_GEOMETRY parsing
    int igx = 0, igy = 0, igw = 0, igh = 0;
    long ig_ok[4] = { 120, 1040, 48, 36 };
    assert(ewmh_parse_icon_geometry(ig_ok, 4, &igx, &igy, &igw, &igh) == 1);
    assert(igx == 120 && igy == 1040 && igw == 48 && igh == 36);
    long ig_neg_w[4] = { 10, 10, -5, 20 };
    assert(ewmh_parse_icon_geometry(ig_neg_w, 4, &igx, &igy, &igw, &igh) == 0);
    long ig_zero_w[4] = { 10, 10, 0, 20 };
    assert(ewmh_parse_icon_geometry(ig_zero_w, 4, &igx, &igy, &igw, &igh) == 0);
    long ig_zero_h[4] = { 10, 10, 20, 0 };
    assert(ewmh_parse_icon_geometry(ig_zero_h, 4, &igx, &igy, &igw, &igh) == 0);
    assert(ewmh_parse_icon_geometry(ig_ok, 3, &igx, &igy, &igw, &igh) == 0);
    assert(ewmh_parse_icon_geometry(NULL, 4, &igx, &igy, &igw, &igh) == 0);
    ewmh_read_icon_geometry(NULL, c, None);
    assert(c->has_icon_geom == 0);

    // Test 23: _NET_WM_VISIBLE_NAME publication predicate
    assert(ewmh_should_publish_visible_name("Terminal", "Terminal") == 0);
    assert(ewmh_should_publish_visible_name("Long Thai Title...", "Long Thai") == 1);
    assert(ewmh_should_publish_visible_name(NULL, "MUZUwm Window") == 1);
    assert(ewmh_should_publish_visible_name("", "Fallback WM_NAME") == 1);
    assert(ewmh_should_publish_visible_name("Terminal", NULL) == 0);
    assert(ewmh_should_publish_visible_name("Terminal", "") == 0);
    ewmh_sync_visible_name(NULL, None, None, None, "a", "b");

    // Test 24: _NET_WM_STATE_SHADED parsing (add/remove/toggle) and fullscreen preserves saved_shade_h
    {
        const Atom A_ABV = 20, A_BLW = 21, A_STK = 22, A_ATT = 23, A_STB = 24, A_SPG = 25, A_MOD = 26, A_SHD = 27;
        EwmhExtStateFlags es = ewmh_parse_ext_state_atoms_ex2(
            A_SHD, None, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG, A_MOD, A_SHD);
        assert(es.has_shaded == 1 && es.has_modal == 0 && es.has_above == 0);
        EwmhExtStateFlags es2 = ewmh_parse_ext_state_atoms_ex2(
            A_MOD, A_SHD, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG, A_MOD, A_SHD);
        assert(es2.has_shaded == 1 && es2.has_modal == 1);
        EwmhExtStateFlags es3 = ewmh_parse_ext_state_atoms_ex2(
            A_OTHER, None, A_ABV, A_BLW, A_STK, A_ATT, A_STB, A_SPG, A_MOD, A_SHD);
        assert(es3.has_shaded == 0);
        // Add / Remove / Toggle semantics for shaded state
        assert(ewmh_resolve_state_action(1, 0) == 1);
        assert(ewmh_resolve_state_action(0, 1) == 0);
        assert(ewmh_resolve_state_action(2, 0) == 1);
        assert(ewmh_resolve_state_action(2, 1) == 0);

        // Fullscreen while shaded must not overwrite saved_shade_h
        c->is_fullscreen = 0;
        c->is_shaded = 1;
        c->height = 420;
        c->saved_shade_h = 420;
        ewmh_apply_fullscreen(NULL, c, &cfg, 1);
        assert(c->is_fullscreen == 1 && c->height == cfg.screen_height);
        assert(c->saved_shade_h == 420 && c->is_shaded == 1);
        ewmh_apply_fullscreen(NULL, c, &cfg, 0);
        assert(c->is_fullscreen == 0 && c->height == 420);
        assert(c->saved_shade_h == 420 && c->is_shaded == 1);
    }

    client_remove(&t_head, 701);
    client_remove(&t_head, 702);
    client_remove(&t_head, 703);
    client_remove(&t_head, 704);
    client_remove(&t_head, 705);

    client_remove(&head, 501);

    test_group_leader_normal_windows_independent();
    test_group_transient_modal_redirects_focus();
    test_group_transient_cross_workspace_no_bridge();
    test_multilevel_nested_modal_picks_deepest();
    test_circular_transient_no_hang();

    printf("test_ewmh passed!\n");
    return 0;
}
