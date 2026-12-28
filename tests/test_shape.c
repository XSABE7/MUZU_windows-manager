// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "shape.h"

int main(void) {
    // 1. wm_shape_init(NULL, &ev, &err) zeroes out params and returns 0
    int ev_base = 77;
    int err_base = 88;
    assert(wm_shape_init(NULL, &ev_base, &err_base) == 0);
    assert(ev_base == 0);
    assert(err_base == 0);
    assert(wm_shape_init(NULL, NULL, NULL) == 0);

    // 2. wm_shape_titlebar_rect rejects invalid dimensions or NULL out
    ShapeRect r = { 99, 99, 99, 99 };
    assert(wm_shape_titlebar_rect(0, 24, &r) == 0);
    assert(wm_shape_titlebar_rect(300, 0, &r) == 0);
    assert(wm_shape_titlebar_rect(-5, 24, &r) == 0);
    assert(wm_shape_titlebar_rect(300, -1, &r) == 0);
    assert(wm_shape_titlebar_rect(300, 24, NULL) == 0);

    // 3. Valid titlebar rectangle
    memset(&r, 0xAA, sizeof(r));
    assert(wm_shape_titlebar_rect(300, 24, &r) == 1);
    assert(r.x == 0 && r.y == 0 && r.width == 300 && r.height == 24);

    // 4. Width clamped to 16384 (matching beb4u max width cap)
    assert(wm_shape_titlebar_rect(20000, 24, &r) == 1);
    assert(r.x == 0 && r.y == 0 && r.width == 16384 && r.height == 24);

    // 5. Height clamped to 256 (matching beb4u max titlebar height cap)
    assert(wm_shape_titlebar_rect(300, 1000, &r) == 1);
    assert(r.x == 0 && r.y == 0 && r.width == 300 && r.height == 256);

    // 6. NULL / disabled guards are safe no-ops
    wm_shape_select_input(NULL, 0, None);
    wm_shape_select_input(NULL, 1, None);
    wm_shape_sync_frame(NULL, NULL);
    wm_shape_handle_event(NULL, NULL);

    WmState st;
    memset(&st, 0, sizeof(st));
    Client c;
    memset(&c, 0, sizeof(c));
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    wm_shape_sync_frame(&st, &c);
    wm_shape_handle_event(&st, &ev);

    printf("test_shape passed!\n");
    return 0;
}
