// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "beb4u.h"

static void write_temp_conf(char *tmpl, const char *content) {
    int fd = mkstemp(tmpl);
    assert(fd >= 0);
    FILE *f = fdopen(fd, "wb");
    assert(f != NULL);
    if (content && content[0] != '\0') {
        size_t len = strlen(content);
        assert(fwrite(content, 1, len, f) == len);
    }
    fclose(f);
}

static void test_beb4u_defaults_borderless(void) {
    Beb4uConfig cfg;
    memset(&cfg, 0xAA, sizeof(cfg));
    beb4u_init_defaults(&cfg);

    assert(cfg.enabled_border == 0);
    assert(cfg.width == 1);
    assert(cfg.resize_border == 0);
    assert(strcmp(cfg.focus_color, "#4a4a4a") == 0);
    assert(strcmp(cfg.unfocus_color, "#b8b8b8") == 0);
    assert(cfg.windowdeco == BEB4U_DECO_NONE);
}

static void test_beb4u_inline_comment(void) {
    Beb4uConfig cfg;
    char p1[] = "/tmp/muzuwm_test_b4u_XXXXXX";
    write_temp_conf(p1,
        "# MUZUwm Border & Decoration Theme Configuration\n"
        "enabled_border = 0 # disabled by default\n"
        "width = 1 # hairline\n"
        "focus_color = #4a4a4a # charcoal\n"
        "unfocus_color = #b8b8b8\n"
        "windowdeco = 0 # 0 is no 1 windows like on right side 2 is mac left\n"
        "resize_border = 6 # grab border px\n");
    beb4u_init_defaults(&cfg);
    assert(beb4u_load_file(&cfg, p1) == 1);
    assert(cfg.enabled_border == 0);
    assert(cfg.width == 1);
    assert(cfg.resize_border == 6);
    assert(strcmp(cfg.focus_color, "#4a4a4a") == 0);
    assert(strcmp(cfg.unfocus_color, "#b8b8b8") == 0);
    assert(cfg.windowdeco == BEB4U_DECO_NONE);
    unlink(p1);

    char p2[] = "/tmp/muzuwm_test_b4u_XXXXXX";
    write_temp_conf(p2,
        "enabled_border = 1 # on\n"
        "width = 3 # 3px\n"
        "focus_color = #222222 # dark\n"
        "unfocus_color = #999999 # mid\n"
        "windowdeco = 1 # right\n"
        "resize_border = -5\n");
    beb4u_init_defaults(&cfg);
    assert(beb4u_load_file(&cfg, p2) == 1);
    assert(cfg.enabled_border == 1);
    assert(cfg.width == 3);
    assert(cfg.resize_border == 0);
    assert(strcmp(cfg.focus_color, "#222222") == 0);
    assert(strcmp(cfg.unfocus_color, "#999999") == 0);
    assert(cfg.windowdeco == BEB4U_DECO_WINDOWS);
    unlink(p2);

    char p3[] = "/tmp/muzuwm_test_b4u_XXXXXX";
    write_temp_conf(p3,
        "enabled_border = 1 # on\n"
        "width = 42\n"
        "windowdeco = 2 # left\n"
        "resize_border = 99\n");
    beb4u_init_defaults(&cfg);
    assert(beb4u_load_file(&cfg, p3) == 1);
    assert(cfg.enabled_border == 1);
    assert(cfg.width == 16);
    assert(cfg.resize_border == 16);
    assert(cfg.windowdeco == BEB4U_DECO_MAC);
    unlink(p3);

    assert(beb4u_load_file(&cfg, "/tmp/muzuwm_nonexistent_b4u_99999.conf") == 0);
}

static void test_beb4u_border_width_overrides(void) {
    Beb4uConfig cfg;
    beb4u_init_defaults(&cfg);

    Client normal;
    memset(&normal, 0, sizeof(normal));

    Client fs;
    memset(&fs, 0, sizeof(fs));
    fs.is_fullscreen = 1;

    Client bl;
    memset(&bl, 0, sizeof(bl));
    bl.is_borderless = 1;

    cfg.enabled_border = 0;
    cfg.width = 2;
    assert(beb4u_effective_border_width(&cfg, &normal) == 0);
    assert(beb4u_effective_border_width(&cfg, &fs) == 0);
    assert(beb4u_effective_border_width(&cfg, &bl) == 0);

    cfg.enabled_border = 1;
    cfg.width = 2;
    assert(beb4u_effective_border_width(&cfg, &normal) == 2);
    assert(beb4u_effective_border_width(&cfg, &fs) == 0);
    assert(beb4u_effective_border_width(&cfg, &bl) == 0);

    cfg.windowdeco = BEB4U_DECO_NONE;
    assert(beb4u_effective_titlebar_height(&cfg, &normal) == 0);
    cfg.windowdeco = BEB4U_DECO_WINDOWS;
    assert(beb4u_effective_titlebar_height(&cfg, &normal) == BEB4U_TITLEBAR_HEIGHT);
    assert(beb4u_effective_titlebar_height(&cfg, &fs) == 0);
    assert(beb4u_effective_titlebar_height(&cfg, &bl) == 0);

    beb4u_alloc_pixels(NULL, &cfg);
}

static void test_beb4u_button_layouts_and_hit_test(void) {
    Beb4uConfig cfg;
    beb4u_init_defaults(&cfg);
    Beb4uButtonRect rects[3];

    /* BEB4U_DECO_NONE -> 0 buttons */
    assert(beb4u_compute_buttons(&cfg, 400, rects) == 0);
    assert(beb4u_hit_test_button(&cfg, 400, 350, 12) == BEB4U_BTN_NONE);

    /* BEB4U_DECO_WINDOWS -> right side, min / max / close left-to-right */
    cfg.windowdeco = BEB4U_DECO_WINDOWS;
    assert(beb4u_compute_buttons(&cfg, 400, rects) == 3);
    assert(rects[0].button == BEB4U_BTN_MINIMIZE);
    assert(rects[1].button == BEB4U_BTN_MAXIMIZE);
    assert(rects[2].button == BEB4U_BTN_CLOSE);
    assert(rects[0].x >= 300 && rects[0].x < rects[1].x && rects[1].x < rects[2].x);
    assert(rects[2].x + rects[2].w <= 400);
    for (int i = 0; i < 3; i++) {
        int cx = rects[i].x + rects[i].w / 2;
        int cy = rects[i].y + rects[i].h / 2;
        assert(beb4u_hit_test_button(&cfg, 400, cx, cy) == rects[i].button);
    }
    assert(beb4u_hit_test_button(&cfg, 400, 50, 12) == BEB4U_BTN_NONE);
    assert(beb4u_hit_test_button(&cfg, 400, 350, BEB4U_TITLEBAR_HEIGHT + 5) == BEB4U_BTN_NONE);

    /* BEB4U_DECO_MAC -> left side, close / min / max left-to-right */
    cfg.windowdeco = BEB4U_DECO_MAC;
    assert(beb4u_compute_buttons(&cfg, 400, rects) == 3);
    assert(rects[0].button == BEB4U_BTN_CLOSE);
    assert(rects[1].button == BEB4U_BTN_MINIMIZE);
    assert(rects[2].button == BEB4U_BTN_MAXIMIZE);
    assert(rects[0].x >= 0 && rects[0].x < rects[1].x && rects[1].x < rects[2].x);
    assert(rects[2].x + rects[2].w <= 100);
    for (int i = 0; i < 3; i++) {
        int cx = rects[i].x + rects[i].w / 2;
        int cy = rects[i].y + rects[i].h / 2;
        assert(beb4u_hit_test_button(&cfg, 400, cx, cy) == rects[i].button);
    }
    assert(beb4u_hit_test_button(&cfg, 400, 350, 12) == BEB4U_BTN_NONE);
    assert(beb4u_hit_test_button(&cfg, 400, 20, -1) == BEB4U_BTN_NONE);
}

static void test_beb4u_resize_border_and_hit_test(void) {
    Beb4uConfig cfg;
    beb4u_init_defaults(&cfg);

    Client normal, fs, bl, csd, splash;
    memset(&normal, 0, sizeof(normal));
    memset(&fs, 0, sizeof(fs)); fs.is_fullscreen = 1;
    memset(&bl, 0, sizeof(bl)); bl.is_borderless = 1;
    memset(&csd, 0, sizeof(csd)); csd.is_csd = 1;
    memset(&splash, 0, sizeof(splash)); splash.is_splash = 1;

    /* Default resize_border=0 -> all extents 0 when windowdeco=0 */
    int fl = -1, fr = -1, ft = -1, fb = -1;
    beb4u_frame_extents(&cfg, &normal, &fl, &fr, &ft, &fb);
    assert(fl == 0 && fr == 0 && ft == 0 && fb == 0);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 0, 150) == -1);

    /* Enable resize_border=6 with windowdeco=0 -> uniform 6px grab frame */
    cfg.resize_border = 6;
    assert(beb4u_effective_resize_border(&cfg, &normal) == 6);
    assert(beb4u_effective_resize_border(&cfg, &fs) == 0);
    assert(beb4u_effective_resize_border(&cfg, &bl) == 0);
    assert(beb4u_effective_resize_border(&cfg, &csd) == 0);
    assert(beb4u_effective_resize_border(&cfg, &splash) == 0);
    beb4u_frame_extents(&cfg, &normal, &fl, &fr, &ft, &fb);
    assert(fl == 6 && fr == 6 && ft == 6 && fb == 6);

    /* 4 sides */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 2, 150) == WM_MOVERESIZE_SIZE_LEFT);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 397, 150) == WM_MOVERESIZE_SIZE_RIGHT);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 200, 2) == WM_MOVERESIZE_SIZE_TOP);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 200, 297) == WM_MOVERESIZE_SIZE_BOTTOM);
    /* 4 corners */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 2, 2) == WM_MOVERESIZE_SIZE_TOPLEFT);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 397, 2) == WM_MOVERESIZE_SIZE_TOPRIGHT);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 2, 297) == WM_MOVERESIZE_SIZE_BOTTOMLEFT);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 397, 297) == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    /* Interior client area returns -1 */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 100, 150) == -1);
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 6, 6) == -1);

    /* windowdeco=1 + resize_border=6 -> top is titlebar height (24), sides/bottom are 6 */
    cfg.windowdeco = BEB4U_DECO_WINDOWS;
    beb4u_frame_extents(&cfg, &normal, &fl, &fr, &ft, &fb);
    assert(fl == 6 && fr == 6 && ft == BEB4U_TITLEBAR_HEIGHT && fb == 6);
    /* Middle of titlebar below top grip edge must NOT trigger resize */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 200, 12) == -1);
    /* Very top edge (y=1) triggers top resize */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 200, 1) == WM_MOVERESIZE_SIZE_TOP);
    /* Left edge still triggers left resize */
    assert(beb4u_hit_test_resize(&cfg, &normal, 400, 300, 2, 150) == WM_MOVERESIZE_SIZE_LEFT);
}

int main(void) {
    test_beb4u_defaults_borderless();
    test_beb4u_inline_comment();
    test_beb4u_border_width_overrides();
    test_beb4u_button_layouts_and_hit_test();
    test_beb4u_resize_border_and_hit_test();
    printf("All beb4u tests passed!\n");
    return 0;
}
