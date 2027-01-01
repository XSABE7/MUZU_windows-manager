// this for MUZU made in 2026-11-06 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include "wm.h"
#include "theme.h"
#include "snap_preview.h"

int main(void) {
    int screen_w = 1920, screen_h = 1080;
    int top_inset = 30, bottom_inset = 60, left_inset = 0, right_inset = 0;

    // Test 1: Edge detection zones
    assert(snap_preview_detect_zone(10, 500, screen_w, top_inset, SNAP_THRESHOLD) == SNAP_LEFT);
    assert(snap_preview_detect_zone(1915, 500, screen_w, top_inset, SNAP_THRESHOLD) == SNAP_RIGHT);
    assert(snap_preview_detect_zone(960, 35, screen_w, top_inset, SNAP_THRESHOLD) == SNAP_TOP);
    assert(snap_preview_detect_zone(500, 500, screen_w, top_inset, SNAP_THRESHOLD) == SNAP_NONE);

    // Test 2: Geometry calculation for SNAP_LEFT (50/50 split respecting insets)
    int x = 0, y = 0, w = 0, h = 0;
    snap_preview_calculate_rect(SNAP_LEFT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 0 && y == 30);
    assert(w == 960 && h == (1080 - 30 - 60));

    // Test 3: Geometry calculation for SNAP_RIGHT
    snap_preview_calculate_rect(SNAP_RIGHT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 960 && y == 30);
    assert(w == 960 && h == 990);

    // Test 4: Geometry calculation for SNAP_TOP (Maximize respecting insets)
    snap_preview_calculate_rect(SNAP_TOP, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 0 && y == 30);
    assert(w == 1920 && h == 990);

    // Test 5: Review Focus #3 (Interrupted drag hides preview cleanly)
    SnapPreview sp = { .is_visible = 1, .current_snap = SNAP_LEFT };
    snap_preview_hide(NULL, &sp);
    assert(sp.is_visible == 0 && sp.current_snap == SNAP_NONE);

    // Test 6: Secondary monitor snap detection and rect calculation (1920, 0, 1920, 1080)
    assert(snap_preview_detect_zone_in_monitor(1930, 500, 1920, 0, 1920, 1080, 30, SNAP_THRESHOLD) == SNAP_LEFT);
    assert(snap_preview_detect_zone_in_monitor(3830, 500, 1920, 0, 1920, 1080, 30, SNAP_THRESHOLD) == SNAP_RIGHT);
    assert(snap_preview_detect_zone_in_monitor(2500, 35, 1920, 0, 1920, 1080, 30, SNAP_THRESHOLD) == SNAP_TOP);
    assert(snap_preview_detect_zone_in_monitor(2500, 500, 1920, 0, 1920, 1080, 30, SNAP_THRESHOLD) == SNAP_NONE);

    snap_preview_calculate_rect_in_monitor(SNAP_LEFT, 1920, 0, 1920, 1080, 0, 0, 30, 0, &x, &y, &w, &h);
    assert(x == 1920 && y == 30 && w == 960 && h == 1050);

    snap_preview_calculate_rect_in_monitor(SNAP_RIGHT, 1920, 0, 1920, 1080, 0, 0, 30, 0, &x, &y, &w, &h);
    assert(x == 2880 && y == 30 && w == 960 && h == 1050);

    snap_preview_calculate_rect_in_monitor(SNAP_TOP, 1920, 0, 1920, 1080, 0, 0, 30, 0, &x, &y, &w, &h);
    assert(x == 1920 && y == 30 && w == 1920 && h == 1050);

    // Test 7: Fine-grained detection zones (Super+Shift+Drag)
    assert(snap_preview_detect_zone_fine_in_monitor(10, 50, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_TOP_LEFT);
    assert(snap_preview_detect_zone_fine_in_monitor(1910, 50, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_TOP_RIGHT);
    assert(snap_preview_detect_zone_fine_in_monitor(10, 1005, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_BOTTOM_LEFT);
    assert(snap_preview_detect_zone_fine_in_monitor(1910, 1005, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_BOTTOM_RIGHT);
    assert(snap_preview_detect_zone_fine_in_monitor(960, 40, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_TOP);
    assert(snap_preview_detect_zone_fine_in_monitor(960, 1010, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_BOTTOM);
    assert(snap_preview_detect_zone_fine_in_monitor(10, 540, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_LEFT);
    assert(snap_preview_detect_zone_fine_in_monitor(1910, 540, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_RIGHT);
    assert(snap_preview_detect_zone_fine_in_monitor(960, 540, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_NONE);
    assert(snap_preview_detect_zone_fine_in_monitor(300, 40, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_TOP_LEFT);
    assert(snap_preview_detect_zone_fine_in_monitor(1650, 1010, 0, 0, 1920, 1080, 30, 60, SNAP_THRESHOLD) == SNAP_BOTTOM_RIGHT);

    // Test 8: Geometry calculation for bottom half and quarters
    snap_preview_calculate_rect(SNAP_BOTTOM, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 0 && y == 30 + 495 && w == 1920 && h == 495);

    snap_preview_calculate_rect(SNAP_TOP_LEFT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 0 && y == 30 && w == 960 && h == 495);

    snap_preview_calculate_rect(SNAP_TOP_RIGHT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 960 && y == 30 && w == 960 && h == 495);

    snap_preview_calculate_rect(SNAP_BOTTOM_LEFT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 0 && y == 30 + 495 && w == 960 && h == 495);

    snap_preview_calculate_rect(SNAP_BOTTOM_RIGHT, screen_w, screen_h,
                                left_inset, right_inset, top_inset, bottom_inset,
                                &x, &y, &w, &h);
    assert(x == 960 && y == 30 + 495 && w == 960 && h == 495);

    // Test 9: Theme storage via snap_preview_apply_theme with NULL dpy
    GtkTheme light_theme = {0};
    GtkTheme dark_theme = {0};
    assert(theme_load_with_ini(&light_theme, "light", NULL) == 1);
    assert(theme_load_with_ini(&dark_theme, "dark", NULL) == 1);

    SnapPreview themed_sp;
    snap_preview_init(NULL, None, &themed_sp);
    assert(themed_sp.theme == NULL);
    snap_preview_apply_theme(NULL, &themed_sp, &light_theme);
    assert(themed_sp.theme == &light_theme);
    snap_preview_apply_theme(NULL, &themed_sp, &dark_theme);
    assert(themed_sp.theme == &dark_theme);
    snap_preview_apply_theme(NULL, &themed_sp, NULL);
    assert(themed_sp.theme == NULL);

    printf("test_snap_preview passed!\n");
    return 0;
}
