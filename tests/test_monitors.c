// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "monitors.h"
#include "struts.h"

int main(void) {
    // Test 1 (Review Focus #3a): Deduplicate mirrored/identical outputs and drop empty CRTCs
    Monitor dup[4] = {
        { .x = 0, .y = 0, .width = 1920, .height = 1080, .primary = 0 },
        { .x = 0, .y = 0, .width = 0, .height = 0, .primary = 0 },
        { .x = 0, .y = 0, .width = 1920, .height = 1080, .primary = 1 },
        { .x = 1920, .y = 0, .width = 1920, .height = 1080, .primary = 0 }
    };
    int dedup_count = monitors_deduplicate(dup, 4);
    assert(dedup_count == 2);
    assert(dup[0].x == 0 && dup[0].width == 1920 && dup[0].primary == 1);
    assert(dup[1].x == 1920 && dup[1].width == 1920 && dup[1].primary == 0);

    // Test 2: Point and rectangle monitor lookup
    assert(monitor_find_for_point(dup, dedup_count, 500, 500) == 0);
    assert(monitor_find_for_point(dup, dedup_count, 2500, 500) == 1);
    assert(monitor_find_for_point(dup, dedup_count, -10, -10) == 0);

    // Window spanning Mon 0 (220px) and Mon 1 (380px) selects Mon 1
    assert(monitor_find_for_rect(dup, dedup_count, 1700, 100, 600, 400) == 1);
    // Window mostly on Mon 0
    assert(monitor_find_for_rect(dup, dedup_count, 1500, 100, 500, 400) == 0);

    // Test 3 (Review Focus #3b): Per-monitor _NET_WM_STRUT_PARTIAL isolation
    StrutList *struts = NULL;
    StrutPartial mon1_top_panel = {
        .top = 32, .top_start_x = 1920, .top_end_x = 3839
    };
    StrutPartial mon0_bottom_dock = {
        .bottom = 48, .bottom_start_x = 400, .bottom_end_x = 1520
    };
    strut_list_add_or_update(&struts, 1001, &mon1_top_panel);
    strut_list_add_or_update(&struts, 1002, &mon0_bottom_dock);

    monitor_apply_struts(dup, dedup_count, struts, 3840, 1080);
    assert(dup[0].top_inset == 0);
    assert(dup[0].bottom_inset == 48);
    assert(dup[1].top_inset == 32);
    assert(dup[1].bottom_inset == 0);

    strut_list_remove(&struts, 1001);
    strut_list_remove(&struts, 1002);

    // Test 4: Legacy 4-cardinal _NET_WM_STRUT applies only to outer screen edge monitors
    StrutPartial legacy_left = { .left = 64 };
    strut_list_add_or_update(&struts, 2001, &legacy_left);
    monitor_apply_struts(dup, dedup_count, struts, 3840, 1080);
    assert(dup[0].left_inset == 64);
    assert(dup[1].left_inset == 0);
    strut_list_remove(&struts, 2001);

    // Test 5: Safe NULL display handling
    Monitor fallback[MAX_MONITORS];
    assert(monitors_query_xrandr(NULL, None, fallback, MAX_MONITORS) == 0);

    // Test 6: Multi-monitor global _NET_WORKAREA spans all monitors minus global edge struts
    int gwx = 0, gwy = 0, gww = 0, gwh = 0;
    Monitor dual[2] = {
        { .x = 0, .y = 0, .width = 1920, .height = 1080, .primary = 1 },
        { .x = 1920, .y = 0, .width = 1280, .height = 720, .primary = 0 }
    };
    StrutList *gstruts = NULL;
    StrutPartial top_bar = { .top = 32, .top_start_x = 0, .top_end_x = 1919 };
    strut_list_add_or_update(&gstruts, 3001, &top_bar);
    monitor_apply_struts(dual, 2, gstruts, 3200, 1080);
    monitor_calculate_global_workarea(dual, 2, gstruts, 3200, 1080, &gwx, &gwy, &gww, &gwh);
    assert(gwx == 0 && gwy == 32 && gww == 3200 && gwh == 1048);
    strut_list_remove(&gstruts, 3001);

    // Single monitor honors that monitor's inset
    dual[0].left_inset = 10;
    dual[0].top_inset = 28;
    monitor_calculate_global_workarea(dual, 1, NULL, 1920, 1080, &gwx, &gwy, &gww, &gwh);
    assert(gwx == 10 && gwy == 28 && gww == 1910 && gwh == 1052);

    // Test 7: monitor_step_index wrap-around and single/zero monitor no-op
    assert(monitor_step_index(0, 1, 1) == -1);
    assert(monitor_step_index(0, -1, 0) == -1);
    assert(monitor_step_index(1, 1, 2) == 0);
    assert(monitor_step_index(0, -1, 2) == 1);
    assert(monitor_step_index(0, -1, 3) == 2);
    assert(monitor_step_index(2, 1, 3) == 0);

    // Test 8: monitor_map_rect_relative preserves relative offset and clamps to destination workarea
    Monitor src = { .x = 0, .y = 0, .width = 1920, .height = 1080, .primary = 1 };
    Monitor dst = { .x = 1920, .y = 0, .width = 1280, .height = 720, .top_inset = 24, .primary = 0 };
    int mx = 0, my = 0, mw = 0, mh = 0;

    // Fits comfortably: preserves exact relative offset from src workarea origin
    monitor_map_rect_relative(&src, &dst, 100, 50, 800, 500, &mx, &my, &mw, &mh);
    assert(mx == 2020 && my == 74 && mw == 800 && mh == 500);

    // Oversized window and off-right/bottom offset: clamps size and origin strictly inside dst workarea
    monitor_map_rect_relative(&src, &dst, 1600, 900, 1600, 900, &mx, &my, &mw, &mh);
    assert(mx == 1920 && my == 24 && mw == 1280 && mh == 696);

    // Fits in size, pushed past bottom-right edge: clamps origin inside [1920..3200] x [24..720]
    monitor_map_rect_relative(&src, &dst, 1200, 600, 600, 400, &mx, &my, &mw, &mh);
    assert(mx == 2600 && my == 320 && mw == 600 && mh == 400);

    // Negative offset: clamps origin to destination workarea top-left
    monitor_map_rect_relative(&src, &dst, -40, -20, 500, 300, &mx, &my, &mw, &mh);
    assert(mx == 1920 && my == 24 && mw == 500 && mh == 300);

    // Test 9 (Review Focus #5): monitors_from_raw_rects validation, deduplication, and capping
    Monitor raw_out[20];
    assert(monitors_from_raw_rects(NULL, 4, raw_out, MAX_MONITORS) == 0);
    MonitorRect single_rect = { .x = 0, .y = 0, .width = 800, .height = 600 };
    assert(monitors_from_raw_rects(&single_rect, 0, raw_out, MAX_MONITORS) == 0);
    assert(monitors_from_raw_rects(&single_rect, -1, raw_out, MAX_MONITORS) == 0);
    assert(monitors_from_raw_rects(&single_rect, 1, NULL, MAX_MONITORS) == 0);
    assert(monitors_from_raw_rects(&single_rect, 1, raw_out, 0) == 0);
    assert(monitors_from_raw_rects(&single_rect, 1, raw_out, -2) == 0);

    MonitorRect mixed_rects[5] = {
        { .x = 0, .y = 0, .width = 0, .height = 720 },
        { .x = 0, .y = 0, .width = 1280, .height = -10 },
        { .x = 0, .y = 0, .width = 1280, .height = 720 },
        { .x = 0, .y = 0, .width = 1280, .height = 720 },
        { .x = 1280, .y = 0, .width = 1920, .height = 1080 }
    };
    memset(raw_out, 0x5A, sizeof(raw_out));
    int raw_count = monitors_from_raw_rects(mixed_rects, 5, raw_out, MAX_MONITORS);
    assert(raw_count == 2);
    assert(raw_out[0].x == 0 && raw_out[0].y == 0 && raw_out[0].width == 1280 && raw_out[0].height == 720);
    assert(raw_out[0].primary == 1);
    assert(raw_out[0].left_inset == 0 && raw_out[0].right_inset == 0 &&
           raw_out[0].top_inset == 0 && raw_out[0].bottom_inset == 0);
    assert(raw_out[1].x == 1280 && raw_out[1].y == 0 && raw_out[1].width == 1920 && raw_out[1].height == 1080);
    assert(raw_out[1].primary == 0);

    MonitorRect many_rects[20];
    for (int i = 0; i < 20; i++) {
        many_rects[i].x = i * 1920;
        many_rects[i].y = 0;
        many_rects[i].width = 1920;
        many_rects[i].height = 1080;
    }
    memset(raw_out, 0, sizeof(raw_out));
    raw_out[16].width = 9999;
    int capped = monitors_from_raw_rects(many_rects, 20, raw_out, MAX_MONITORS);
    assert(capped == MAX_MONITORS);
    assert(raw_out[0].primary == 1);
    assert(raw_out[15].x == 15 * 1920);
    assert(raw_out[15].primary == 0);
    assert(raw_out[16].width == 9999);

    // Invalid/duplicate leading entries past max_monitors don't drop valid trailing entries
    MonitorRect filtered_rects[18];
    filtered_rects[0] = (MonitorRect){ .x = 0, .y = 0, .width = 0, .height = 1080 };
    filtered_rects[1] = (MonitorRect){ .x = 0, .y = 0, .width = 1920, .height = 1080 };
    for (int i = 0; i < 16; i++) {
        filtered_rects[i + 2] = (MonitorRect){ .x = i * 1920, .y = 0, .width = 1920, .height = 1080 };
    }
    memset(raw_out, 0, sizeof(raw_out));
    assert(monitors_from_raw_rects(filtered_rects, 18, raw_out, MAX_MONITORS) == MAX_MONITORS);
    assert(raw_out[15].x == 15 * 1920);

    printf("test_monitors passed!\n");
    return 0;
}
