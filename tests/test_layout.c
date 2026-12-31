// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "wm.h"

static void free_clients(Client **head) {
    if (!head) return;
    while (*head) {
        client_remove(head, (*head)->win);
    }
}

int main(void) {
    // Test 1: Slot assignment 1..10 and reuse on window close
    Client *slot_head = NULL;
    client_add(&slot_head, 201, CLIENT_FLOATING);
    assert(client_find(slot_head, 201)->slot == 1);
    client_add(&slot_head, 202, CLIENT_FLOATING);
    assert(client_find(slot_head, 202)->slot == 2);
    assert(client_find_by_slot(slot_head, 1)->win == 201);
    assert(client_find_by_slot(slot_head, 2)->win == 202);
    assert(client_count_tiled(slot_head) == 0);

    client_remove(&slot_head, 201);
    client_add(&slot_head, 203, CLIENT_TILED);
    assert(client_find(slot_head, 203)->slot == 1);
    assert(client_count_tiled(slot_head) == 1);
    free_clients(&slot_head);

    // Test 2: Per-monitor BSP bounds & index clamping helpers
    assert(wm_clamp_monitor_index(-3, 8) == 0);
    assert(wm_clamp_monitor_index(0, 8) == 0);
    assert(wm_clamp_monitor_index(5, 8) == 5);
    assert(wm_clamp_monitor_index(8, 8) == 7);
    assert(wm_clamp_monitor_index(99, 8) == 7);
    assert(wm_clamp_monitor_index(3, 0) == 0);

    LayoutConfig mon_cfg = {
        .mon_x = 1920,
        .mon_y = 0,
        .screen_width = 1920,
        .screen_height = 1080,
        .left_inset = 10,
        .right_inset = 20,
        .top_inset = 32,
        .bottom_inset = 48,
        .current_workspace = 0
    };
    int bx = 0, by = 0, bw = 0, bh = 0;
    wm_layout_workarea_bounds(&mon_cfg, &bx, &by, &bw, &bh);
    assert(bx == 1930 && by == 32);
    assert(bw == 1890 && bh == 1000);

    LayoutConfig tiny_cfg = {
        .mon_x = 100,
        .mon_y = 200,
        .screen_width = 40,
        .screen_height = 30,
        .left_inset = 20,
        .right_inset = 20,
        .top_inset = 20,
        .bottom_inset = 20
    };
    wm_layout_workarea_bounds(&tiny_cfg, &bx, &by, &bw, &bh);
    assert(bx == 120 && by == 220);
    assert(bw == 34 && bh == 34);

    wm_layout_workarea_bounds(NULL, &bx, &by, &bw, &bh);
    assert(bx == 0 && by == 0 && bw == 0 && bh == 0);

    // Test 3: wm_compute_resize_rect_in_bounds clamping & workarea boundaries
    int rx = 0, ry = 0, rw = 0, rh = 0;
    SizeLimits lim = {
        .min_w = 200,
        .min_h = 150,
        .max_w = 1200,
        .max_h = 800,
        .base_w = 0,
        .base_h = 0,
        .inc_w = 10,
        .inc_h = 10
    };
    // Expand right past monitor workarea right edge (1920 + 1900 = 3820)
    wm_compute_resize_rect_in_bounds(3200, 100, 400, 300,
                                     500, 50, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     &lim, 1920, 32, 1900, 1000,
                                     &rx, &ry, &rw, &rh);
    assert(rx == 3200 && ry == 100);
    assert(rw == 620 && rh == 350);

    // Shrink left below min_w clamps cleanly keeping right edge fixed
    wm_compute_resize_rect_in_bounds(2200, 200, 400, 300,
                                     350, 250, WM_MOVERESIZE_SIZE_TOPLEFT,
                                     &lim, 1920, 32, 1900, 1000,
                                     &rx, &ry, &rw, &rh);
    assert(rx == 2400 && rw == 200);
    assert(ry == 350 && rh == 150);

    // Expand left past workarea left edge clamps to work_x; top clamps to 360 (inc_h=10)
    wm_compute_resize_rect_in_bounds(2100, 100, 300, 300,
                                     -500, -200, WM_MOVERESIZE_SIZE_TOPLEFT,
                                     &lim, 1920, 32, 1900, 1000,
                                     &rx, &ry, &rw, &rh);
    assert(rx == 1920 && rw == 480);
    assert(ry == 40 && rh == 360);

    // Respect size increment snap when within bounds
    wm_compute_resize_rect_in_bounds(100, 100, 300, 200,
                                     57, 43, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     &lim, 0, 0, 1920, 1080,
                                     &rx, &ry, &rw, &rh);
    assert(rw == 350 && rh == 240);

    // Respect max_w / max_h
    wm_compute_resize_rect_in_bounds(100, 100, 500, 400,
                                     1500, 1000, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                     &lim, 0, 0, 1920, 1080,
                                     &rx, &ry, &rw, &rh);
    assert(rw == 1200 && rh == 800);

    // Test 4: wm_find_readable_path skips leading NULL entries
    char tmp_path[] = "/tmp/muzu_cand_XXXXXX";
    int tmp_fd = mkstemp(tmp_path);
    assert(tmp_fd >= 0);
    close(tmp_fd);
    const char *cands[] = { NULL, NULL, tmp_path, NULL };
    char found_path[256] = {0};
    assert(wm_find_readable_path(cands, 4, found_path, sizeof(found_path)) == 1);
    assert(strcmp(found_path, tmp_path) == 0);
    const char *none_cands[] = { NULL, "/nonexistent/muzu_no_such_file" };
    assert(wm_find_readable_path(none_cands, 2, found_path, sizeof(found_path)) == 0);
    unlink(tmp_path);

    // Test 5: wm_wait_x11_or_signal wakes immediately on self-pipe byte
    int xp[2], sp[2];
    assert(pipe(xp) == 0 && pipe(sp) == 0);
    assert(write(sp[1], "x", 1) == 1);
    assert(wm_wait_x11_or_signal(xp[0], sp[0]) == 1);
    close(xp[0]); close(xp[1]);
    close(sp[0]); close(sp[1]);

    // Test 6: DragState grab check, resize prepare, and cancel/reset helpers
    Client *drag_head = NULL;
    client_add(&drag_head, 401, CLIENT_TILED);
    Client *dc = client_find(drag_head, 401);
    dc->snap_state = SNAP_LEFT;
    dc->is_maximized = 1;
    DragState ds = {0};
    assert(wm_drag_commit_if_grabbed(&ds, dc, 1, 10, 20, AlreadyGrabbed) == 0);
    assert(ds.client == NULL && ds.is_resize == 0);
    assert(wm_drag_commit_if_grabbed(&ds, dc, 1, 10, 20, GrabSuccess) == 1);
    assert(ds.client == dc && ds.is_resize == 1);
    assert(ds.last_x == 10 && ds.last_y == 20);
    assert(ds.orig_mon_idx == -1 && ds.drop_target_win == None && ds.drop_presel == 0);
    assert(wm_drag_prepare_resize(dc) == 1);
    assert(dc->mode == CLIENT_FLOATING && dc->snap_state == SNAP_NONE && dc->is_maximized == 0);
    assert(wm_drag_should_cancel(&ds, dc) == 1);
    ds.drop_target_win = 999;
    ds.drop_presel = 2;
    wm_drag_reset(&ds);
    assert(ds.client == NULL && ds.is_resize == 0);
    assert(ds.drop_target_win == None && ds.drop_presel == 0 && ds.orig_mon_idx == -1);
    free_clients(&drag_head);

    // Test 7: EnterNotify focus predicate
    Client enter_c = {0};
    enter_c.workspace = 1;
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 1);
    assert(wm_should_focus_on_enter(0, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyGrab, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyUngrab, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyInferior, 0, 0, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 1, 0, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 1, 0, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 1, &enter_c, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, NULL, 1) == 0);
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 0) == 0);
    enter_c.is_minimized = 1;
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    enter_c.is_minimized = 0;
    enter_c.ws_hidden = 1;
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    enter_c.ws_hidden = 0;
    enter_c.is_focused = 1;
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 1) == 0);
    enter_c.is_focused = 0;
    enter_c.is_sticky = 1;
    assert(wm_should_focus_on_enter(1, NotifyNormal, NotifyAncestor, 0, 0, 0, &enter_c, 0) == 1);

    // Test 8: Client frame fields initialization & client_outer_win helper
    Client *frame_head = NULL;
    client_add(&frame_head, 601, CLIENT_FLOATING);
    Client *fc = client_find(frame_head, 601);
    assert(fc != NULL);
    assert(client_outer_win(fc) == 601);
    fc->frame = 9999;
    assert(client_outer_win(fc) == 9999);
    assert(client_outer_win(NULL) == None);
    free_clients(&frame_head);

    // Test 9: wm_resolve_resize_dir (8-direction xfwm4 edgeGetPart port)
    /* Window at (100, 100), size 600x400 -> corners 200x133 */
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 110, 110) == WM_MOVERESIZE_SIZE_TOPLEFT);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 690, 110) == WM_MOVERESIZE_SIZE_TOPRIGHT);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 110, 490) == WM_MOVERESIZE_SIZE_BOTTOMLEFT);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 690, 490) == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    /* Pure sides: left/right/top/bottom */
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 110, 300) == WM_MOVERESIZE_SIZE_LEFT);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 690, 300) == WM_MOVERESIZE_SIZE_RIGHT);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 400, 110) == WM_MOVERESIZE_SIZE_TOP);
    assert(wm_resolve_resize_dir(100, 100, 600, 400, 400, 490) == WM_MOVERESIZE_SIZE_BOTTOM);
    /* Degenerate/tiny window still resolves valid corner */
    assert(wm_resolve_resize_dir(0, 0, 80, 60, 10, 30) == WM_MOVERESIZE_SIZE_TOPLEFT ||
           wm_resolve_resize_dir(0, 0, 80, 60, 10, 30) == WM_MOVERESIZE_SIZE_BOTTOMLEFT);
    assert(wm_resolve_resize_dir(0, 0, 0, 0, 0, 0) == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);

    // Test 10: PAspect ratio enforcement with PBaseSize, PMinSize/PMaxSize, and overflow guard
    SizeLimits asp = {
        .min_w = 160, .min_h = 90, .max_w = 1600, .max_h = 900,
        .base_w = 0, .base_h = 0, .inc_w = 1, .inc_h = 1,
        .has_aspect = 1,
        .min_aspect_num = 16, .min_aspect_den = 9,
        .max_aspect_num = 16, .max_aspect_den = 9
    };
    int aw = 800, ah = 600;
    wm_apply_aspect_ratio(&aw, &ah, &asp, WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    assert(aw == 800 && ah == 450);

    // Dragging pure bottom edge adjusts width to maintain 16:9
    aw = 800; ah = 900;
    wm_apply_aspect_ratio(&aw, &ah, &asp, WM_MOVERESIZE_SIZE_BOTTOM);
    assert(aw == 1600 && ah == 900);

    // Zero/INT_MAX safe guard (no div-by-zero or overflow)
    SizeLimits bad_asp = asp;
    bad_asp.min_aspect_num = 2147483647;
    bad_asp.min_aspect_den = 0;
    bad_asp.max_aspect_num = 0;
    bad_asp.max_aspect_den = -1;
    aw = 500; ah = 400;
    wm_apply_aspect_ratio(&aw, &ah, &bad_asp, WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    assert(aw == 500 && ah == 400);

    // Clamped resize with PAspect + PBaseSize respects frame/base offset and [min, max]
    SizeLimits asp_base = {
        .min_w = 200, .min_h = 150, .max_w = 1000, .max_h = 700,
        .base_w = 20, .base_h = 30, .inc_w = 1, .inc_h = 1,
        .has_aspect = 1,
        .min_aspect_num = 16, .min_aspect_den = 9,
        .max_aspect_num = 16, .max_aspect_den = 9
    };
    rx = 0; ry = 0; rw = 0; rh = 0;
    wm_compute_resize_rect_clamped(100, 100, 660, 390, 0, 100, WM_MOVERESIZE_SIZE_BOTTOMRIGHT,
                                   &asp_base, &rx, &ry, &rw, &rh);
    // width 660 - base 20 = 640 content; 16:9 -> 360 content + base 30 = 390 outer
    assert(rw >= asp_base.min_w && rw <= asp_base.max_w);
    assert(rh >= asp_base.min_h && rh <= asp_base.max_h);
    assert(rh == 390 && rw == 660);

    // Test 11: MRU focus fallback picks highest focus_seq visible client on current workspace
    Client m1 = {0}, m2 = {0}, m3 = {0};
    m1.win = 1; m1.workspace = 0; m1.focus_seq = 10; m1.next = &m2;
    m2.win = 2; m2.workspace = 0; m2.focus_seq = 30; m2.next = &m3;
    m3.win = 3; m3.workspace = 1; m3.focus_seq = 99; m3.next = NULL;
    assert(client_pick_mru_focus(&m1, 0, NULL) == &m2);
    assert(client_pick_mru_focus(&m1, 0, &m2) == &m1);
    m1.is_minimized = 1;
    assert(client_pick_mru_focus(&m1, 0, &m2) == NULL);
    m3.is_sticky = 1;
    assert(client_pick_mru_focus(&m1, 0, &m2) == &m3);
    assert(client_pick_mru_focus(NULL, 0, NULL) == NULL);

    printf("test_layout passed!\n");
    return 0;
}
