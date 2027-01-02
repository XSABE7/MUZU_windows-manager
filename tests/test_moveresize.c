// this for MUZU made in 2026-12-22 by peachyx86SABE7
// Unit tests for xfwm4-ported move helpers in moveresize.h

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "moveresize.h"

static void test_edge_resistance_workarea(void) {
    ResistRect wa = { 100, 50, 1280, 720 };
    int ox = 0, oy = 0;

    /* Left edge: within 10px clamps to wa.x; at 11px stays unadjusted */
    muzu_apply_edge_resistance(110, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 100 && oy == 200);
    muzu_apply_edge_resistance(90, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 100 && oy == 200);
    muzu_apply_edge_resistance(111, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 111 && oy == 200);
    muzu_apply_edge_resistance(89, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 89 && oy == 200);

    /* Top edge */
    muzu_apply_edge_resistance(400, 60, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 50);
    muzu_apply_edge_resistance(400, 45, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 50);
    muzu_apply_edge_resistance(400, 61, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 61);
    muzu_apply_edge_resistance(400, 39, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 39);

    /* Right edge: right = 100 + 1280 = 1380; aligned nx = 1380 - 300 = 1080 */
    muzu_apply_edge_resistance(1070, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 1080 && oy == 200);
    muzu_apply_edge_resistance(1087, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 1080 && oy == 200);
    muzu_apply_edge_resistance(1069, 200, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 1069 && oy == 200);

    /* Bottom edge: bottom = 50 + 720 = 770; aligned ny = 770 - 200 = 570 */
    muzu_apply_edge_resistance(400, 560, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 570);
    muzu_apply_edge_resistance(400, 578, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 570);
    muzu_apply_edge_resistance(400, 559, 300, 200, wa, NULL, 0, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 400 && oy == 559);
}

static void test_edge_resistance_sibling_edge(void) {
    ResistRect wa = { 0, 0, 1920, 1080 };
    ResistRect sibs[2] = {
        { 300, 200, 400, 300 }, /* right=700, bottom=500 */
        { 0, 0, 0, 0 }          /* degenerate sibling must be ignored */
    };
    int ox = 0, oy = 0;

    /* Align left edge flush with sibling's right edge (700) */
    muzu_apply_edge_resistance(708, 250, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 700 && oy == 250);
    muzu_apply_edge_resistance(711, 250, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 711 && oy == 250);

    /* Align right edge flush with sibling's left edge (300 -> nx = 100) */
    muzu_apply_edge_resistance(92, 250, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 100 && oy == 250);

    /* Align top edge flush with sibling's bottom edge (500) */
    muzu_apply_edge_resistance(350, 509, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 350 && oy == 500);
    muzu_apply_edge_resistance(350, 511, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 350 && oy == 511);

    /* Align bottom edge flush with sibling's top edge (200 -> ny = 50) */
    muzu_apply_edge_resistance(350, 44, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 350 && oy == 50);

    /* Distant sibling on Y axis must not pull X */
    muzu_apply_edge_resistance(705, 800, 200, 150, wa, sibs, 2, EDGE_RESISTANCE_PX, &ox, &oy);
    assert(ox == 705 && oy == 800);
}

static void test_edge_resistance_zero_threshold_bypass(void) {
    ResistRect wa = { 0, 0, 1920, 1080 };
    ResistRect sib = { 300, 200, 400, 300 };
    int ox = -1, oy = -1;

    muzu_apply_edge_resistance(4, 3, 200, 150, wa, &sib, 1, 0, &ox, &oy);
    assert(ox == 4 && oy == 3);

    muzu_apply_edge_resistance(703, 504, 200, 150, wa, &sib, 1, 0, &ox, &oy);
    assert(ox == 703 && oy == 504);
}

static void test_kbd_resize_edge_locking(void) {
    SizeLimits lim = {
        .min_w = 120, .min_h = 80,
        .max_w = 320, .max_h = 240,
        .base_w = 0, .base_h = 0,
        .inc_w = 1, .inc_h = 1,
        .has_aspect = 0
    };

    /* 1. First Right locks right edge (+1); subsequent Left shrinks w keeping x fixed */
    int ldx = 0, ldy = 0, x = 100, y = 100, w = 200, h = 150;
    muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &lim);
    assert(ldx == 1 && ldy == 0);
    assert(x == 100 && w == 216);
    muzu_kbd_resize_step(&ldx, &ldy, -1, 0, 16, &x, &y, &w, &h, &lim);
    assert(ldx == 1 && ldy == 0);
    assert(x == 100 && w == 200);

    /* 2. First Left locks left edge (-1); moving adjusts x and w in lockstep */
    ldx = 0; ldy = 0; x = 100; y = 100; w = 200; h = 150;
    int orig_right = x + w;
    muzu_kbd_resize_step(&ldx, &ldy, -1, 0, 16, &x, &y, &w, &h, &lim);
    assert(ldx == -1 && ldy == 0);
    assert(x == 84 && w == 216 && (x + w) == orig_right);
    muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &lim);
    assert(ldx == -1);
    assert(x == 100 && w == 200 && (x + w) == orig_right);

    /* Clamp against min_w while keeping right edge fixed */
    for (int i = 0; i < 10; i++) {
        muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &lim);
    }
    assert(w == 120 && (x + w) == orig_right);

    /* Clamp against max_w while keeping right edge fixed */
    for (int i = 0; i < 20; i++) {
        muzu_kbd_resize_step(&ldx, &ldy, -1, 0, 16, &x, &y, &w, &h, &lim);
    }
    assert(w == 320 && (x + w) == orig_right);

    /* 3. Vertical edge locking: Down locks bottom (+1), Up locks top (-1) */
    ldx = 0; ldy = 0; x = 100; y = 100; w = 200; h = 150;
    muzu_kbd_resize_step(&ldx, &ldy, 0, 1, 16, &x, &y, &w, &h, &lim);
    assert(ldy == 1 && y == 100 && h == 166);
    muzu_kbd_resize_step(&ldx, &ldy, 0, -1, 16, &x, &y, &w, &h, &lim);
    assert(ldy == 1 && y == 100 && h == 150);

    ldx = 0; ldy = 0; x = 100; y = 100; w = 200; h = 150;
    int orig_bottom = y + h;
    muzu_kbd_resize_step(&ldx, &ldy, 0, -1, 16, &x, &y, &w, &h, &lim);
    assert(ldy == -1 && y == 84 && h == 166 && (y + h) == orig_bottom);
    muzu_kbd_resize_step(&ldx, &ldy, 0, 1, 16, &x, &y, &w, &h, &lim);
    assert(ldy == -1 && y == 100 && h == 150 && (y + h) == orig_bottom);

    /* 4. PResizeInc honored symmetrically, including when step < inc */
    SizeLimits inc_lim = {
        .min_w = 110, .min_h = 90,
        .max_w = 410, .max_h = 390,
        .base_w = 10, .base_h = 10,
        .inc_w = 10, .inc_h = 20,
        .has_aspect = 0
    };
    ldx = 0; ldy = 0; x = 50; y = 50; w = 210; h = 150;
    muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &inc_lim);
    assert(w == 220 && ((w - inc_lim.base_w) % inc_lim.inc_w) == 0);
    muzu_kbd_resize_step(&ldx, &ldy, -1, 0, 16, &x, &y, &w, &h, &inc_lim);
    assert(w == 210 && ((w - inc_lim.base_w) % inc_lim.inc_w) == 0);

    muzu_kbd_resize_step(&ldx, &ldy, 0, 1, 16, &x, &y, &w, &h, &inc_lim);
    assert(h == 170 && ((h - inc_lim.base_h) % inc_lim.inc_h) == 0);
    muzu_kbd_resize_step(&ldx, &ldy, 0, -1, 16, &x, &y, &w, &h, &inc_lim);
    assert(h == 150 && ((h - inc_lim.base_h) % inc_lim.inc_h) == 0);

    /* 5. Framed outer SizeLimits conversion (mirrors ev_handle_motion_notify) */
    SizeLimits inner = {
        .min_w = 100, .min_h = 80,
        .max_w = 300, .max_h = 1000000,
        .base_w = 20, .base_h = 0,
        .inc_w = 10, .inc_h = 16,
        .has_aspect = 0
    };
    const int fl = 4, fr = 4, ft = 24, fb = 6; /* fw_extra=8, fh_extra=30 */
    muzu_size_limits_add_frame(&inner, fl, fr, ft, fb);
    assert(inner.min_w == 108 && inner.min_h == 110);
    assert(inner.max_w == 308 && inner.max_h == 1000000);
    assert(inner.base_w == 28 && inner.base_h == 0);

    /* base_h added when has_aspect is set; max_w == 0 left untouched */
    SizeLimits aspect_lim = {
        .min_w = 100, .min_h = 80,
        .max_w = 0, .max_h = 400,
        .base_w = 0, .base_h = 0,
        .inc_w = 1, .inc_h = 1,
        .has_aspect = 1
    };
    muzu_size_limits_add_frame(&aspect_lim, fl, fr, ft, fb);
    assert(aspect_lim.max_w == 0 && aspect_lim.max_h == 430);
    assert(aspect_lim.base_w == 8 && aspect_lim.base_h == 30);

    /* Outer keyboard resize clamps/snaps cleanly against converted framed limits */
    ldx = 0; ldy = 0; x = 50; y = 50; w = 298; h = 150;
    muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &inner);
    assert(w == 308 && ((w - inner.base_w) % inner.inc_w) == 0);
    muzu_kbd_resize_step(&ldx, &ldy, 1, 0, 16, &x, &y, &w, &h, &inner);
    assert(w == 308);
    for (int i = 0; i < 30; i++) {
        muzu_kbd_resize_step(&ldx, &ldy, -1, 0, 16, &x, &y, &w, &h, &inner);
    }
    assert(w == 108);
}

int main(void) {
    /* 0. EWMH keyboard moveresize constants */
    assert(WM_MOVERESIZE_SIZE_KEYBOARD == 9);
    assert(WM_MOVERESIZE_MOVE_KEYBOARD == 10);
    assert(EDGE_RESISTANCE_PX == 10);

    /* 1. NULL client must never snap */
    assert(muzu_move_should_snap(NULL) == 0);

    /* 2. Floating client with can_fullscreen == 1 should snap on edge drag */
    Client c_float;
    memset(&c_float, 0, sizeof(c_float));
    c_float.mode = CLIENT_FLOATING;
    c_float.can_fullscreen = 1;
    assert(muzu_move_should_snap(&c_float) == 1);

    /* 3. Floating client with can_fullscreen == 0 must not snap */
    c_float.can_fullscreen = 0;
    assert(muzu_move_should_snap(&c_float) == 0);

    /* 4. Tiled client with can_fullscreen == 1 should snap */
    Client c_tiled;
    memset(&c_tiled, 0, sizeof(c_tiled));
    c_tiled.mode = CLIENT_TILED;
    c_tiled.can_fullscreen = 1;
    assert(muzu_move_should_snap(&c_tiled) == 1);

    /* 5. Tiled client with can_fullscreen == 0 must not snap */
    c_tiled.can_fullscreen = 0;
    assert(muzu_move_should_snap(&c_tiled) == 0);

    test_edge_resistance_workarea();
    test_edge_resistance_sibling_edge();
    test_edge_resistance_zero_threshold_bypass();
    test_kbd_resize_edge_locking();

    printf("test_moveresize: all assertions passed\n");
    return 0;
}
