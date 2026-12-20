// this for MUZU made in 2026-11-06 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <cairo/cairo.h>
#include "wm.h"
#include "titlebar.h"

static int near_double(double a, double b) {
    return fabs(a - b) < 0.01;
}

int main(void) {
    // Test 1: Defaults (borderless by default, zero buttons)
    TitlebarConfig cfg;
    titlebar_config_init_defaults(&cfg);
    assert(cfg.enabled == 0);
    assert(cfg.height == 28);
    assert(cfg.show_title == 1);
    assert(cfg.title_align == TB_ALIGN_LEFT);
    assert(cfg.button_side == TB_SIDE_RIGHT);
    assert(cfg.button_count == 0);
    assert(cfg.button_style == TB_STYLE_NONE);
    assert(cfg.button_size == 12);
    assert(cfg.button_spacing == 24);
    assert(strcmp(cfg.font_family, "sans-serif") == 0);
    assert(near_double(cfg.font_size, 11.0));
    assert(strcmp(cfg.btn_close_label, "x") == 0);
    assert(strcmp(cfg.btn_max_label, "+") == 0);
    assert(strcmp(cfg.btn_min_label, "-") == 0);
    assert(near_double(cfg.bg_focus.r, 0x1e / 255.0));
    assert(near_double(cfg.bg_focus.g, 0x1e / 255.0));
    assert(near_double(cfg.bg_focus.b, 0x2e / 255.0));

    // Test 2: Full declarative parse (implicit circle style when buttons non-empty)
    const char *full_payload =
        "# PXMZshell theme\n"
        "  enabled = 1 \n"
        "height = 32\n"
        "bg_focus = #112233\n"
        "bg_unfocus = #0a0b0c\n"
        "fg_focus = #ddeeff\n"
        "fg_unfocus = #445566\n"
        "border_color = #778899\n"
        "title_align = center\n"
        "show_title = true\n"
        "font_family = JetBrains Mono\n"
        "font_size = 13.5\n"
        "button_side = left\n"
        "buttons = close, minimize, maximize\n"
        "btn_close_color = #ff0000\n"
        "btn_close_label = X\n";
    titlebar_config_parse(full_payload, &cfg);
    assert(cfg.enabled == 1);
    assert(cfg.height == 32);
    assert(near_double(cfg.bg_focus.r, 0x11 / 255.0));
    assert(near_double(cfg.bg_focus.g, 0x22 / 255.0));
    assert(near_double(cfg.bg_focus.b, 0x33 / 255.0));
    assert(near_double(cfg.fg_focus.r, 0xdd / 255.0));
    assert(cfg.title_align == TB_ALIGN_CENTER);
    assert(cfg.show_title == 1);
    assert(strcmp(cfg.font_family, "JetBrains Mono") == 0);
    assert(near_double(cfg.font_size, 13.5));
    assert(cfg.button_side == TB_SIDE_LEFT);
    assert(cfg.button_count == 3);
    assert(cfg.buttons[0] == TB_BTN_CLOSE);
    assert(cfg.buttons[1] == TB_BTN_MINIMIZE);
    assert(cfg.buttons[2] == TB_BTN_MAXIMIZE);
    assert(cfg.button_style == TB_STYLE_CIRCLE);
    assert(near_double(cfg.btn_close_color.r, 1.0));
    assert(near_double(cfg.btn_close_color.g, 0.0));
    assert(strcmp(cfg.btn_close_label, "X") == 0);

    // Test 3 (Review Focus #4): Malformed, duplicate, and out-of-range clamping
    const char *bad_payload =
        "enabled=true\n"
        "height=999\n"
        "font_size=-5\n"
        "button_size=99\n"
        "button_spacing=2\n"
        "bg_focus=nothex\n"
        "unknown_key=123\n"
        "buttons=close,close,bogus,minimize\n"
        "button_style=symbol\n";
    titlebar_config_parse(bad_payload, &cfg);
    assert(cfg.enabled == 1);
    assert(cfg.height == 48);
    assert(near_double(cfg.font_size, 8.0));
    assert(cfg.button_size == 24);
    assert(cfg.button_spacing == 16);
    assert(near_double(cfg.bg_focus.r, 0x1e / 255.0));
    assert(cfg.button_count == 2);
    assert(cfg.buttons[0] == TB_BTN_CLOSE);
    assert(cfg.buttons[1] == TB_BTN_MINIMIZE);
    assert(cfg.button_style == TB_STYLE_SYMBOL);

    titlebar_config_parse("height=4\nfont_size=99\nbutton_size=1\nbutton_spacing=999\n", &cfg);
    assert(cfg.height == 18);
    assert(near_double(cfg.font_size, 20.0));
    assert(cfg.button_size == 8);
    assert(cfg.button_spacing == 40);

    titlebar_config_parse(NULL, &cfg);
    assert(cfg.enabled == 0);
    assert(cfg.height == 28);
    assert(cfg.button_count == 0);

    // Test 4 (Review Focus #2): Client framing eligibility (CSD & fullscreen excluded)
    Client c = {0};
    c.width = 600;
    c.height = 400;
    c.can_fullscreen = 1;

    cfg.enabled = 0;
    assert(titlebar_should_frame_client(&cfg, &c) == 0);
    cfg.enabled = 1;
    assert(titlebar_should_frame_client(&cfg, NULL) == 0);
    assert(titlebar_should_frame_client(NULL, &c) == 0);
    assert(titlebar_should_frame_client(&cfg, &c) == 1);
    c.is_csd = 1;
    assert(titlebar_should_frame_client(&cfg, &c) == 0);
    c.is_csd = 0;
    c.is_fullscreen = 1;
    assert(titlebar_should_frame_client(&cfg, &c) == 0);
    c.is_fullscreen = 0;
    c.is_splash = 1;
    assert(titlebar_should_frame_client(&cfg, &c) == 0);
    c.is_splash = 0;

    // Test 5: Declarative button hit-testing
    titlebar_config_parse("enabled=1\nheight=28\n", &cfg);
    assert(titlebar_button_index_at(&cfg, 20, 14, 600) == -1);
    assert(titlebar_hit_test(&cfg, 20, 14, 600, &c) == TITLEBAR_CLICK_DRAG);

    titlebar_config_parse("enabled=1\nheight=28\nbutton_side=left\nbutton_style=none\nbuttons=close,minimize,maximize\n", &cfg);
    assert(titlebar_button_index_at(&cfg, 20, 14, 600) == -1);
    assert(titlebar_hit_test(&cfg, 20, 14, 600, &c) == TITLEBAR_CLICK_DRAG);

    titlebar_config_parse("enabled=1\nheight=28\nbutton_side=left\nbutton_style=circle\nbutton_spacing=24\nbuttons=close,minimize,maximize\n", &cfg);
    assert(titlebar_button_index_at(&cfg, 20, 14, 600) == 0);
    assert(titlebar_hit_test(&cfg, 20, 14, 600, &c) == TITLEBAR_CLICK_CLOSE);
    assert(titlebar_button_index_at(&cfg, 44, 14, 600) == 1);
    assert(titlebar_hit_test(&cfg, 44, 14, 600, &c) == TITLEBAR_CLICK_MINIMIZE);
    assert(titlebar_button_index_at(&cfg, 68, 14, 600) == 2);
    assert(titlebar_hit_test(&cfg, 68, 14, 600, &c) == TITLEBAR_CLICK_MAXIMIZE);
    assert(titlebar_button_index_at(&cfg, 120, 14, 600) == -1);
    assert(titlebar_hit_test(&cfg, 120, 14, 600, &c) == TITLEBAR_CLICK_DRAG);
    assert(titlebar_hit_test(&cfg, 20, -1, 600, &c) == TITLEBAR_CLICK_NONE);
    assert(titlebar_hit_test(&cfg, 20, 28, 600, &c) == TITLEBAR_CLICK_NONE);

    // Fixed-size dialog disables maximize click
    Client dialog = {0};
    dialog.width = 400;
    dialog.height = 300;
    dialog.can_fullscreen = 0;
    assert(titlebar_hit_test(&cfg, 20, 14, 400, &dialog) == TITLEBAR_CLICK_CLOSE);
    assert(titlebar_hit_test(&cfg, 44, 14, 400, &dialog) == TITLEBAR_CLICK_MINIMIZE);
    assert(titlebar_hit_test(&cfg, 68, 14, 400, &dialog) == TITLEBAR_CLICK_NONE);

    // Right-aligned buttons: width=600, start_x = 600 - 8 - 3*24 = 520
    titlebar_config_parse("enabled=1\nheight=28\nbutton_side=right\nbutton_style=symbol\nbutton_spacing=24\nbuttons=minimize,maximize,close\n", &cfg);
    assert(titlebar_hit_test(&cfg, 100, 14, 600, &c) == TITLEBAR_CLICK_DRAG);
    assert(titlebar_hit_test(&cfg, 532, 14, 600, &c) == TITLEBAR_CLICK_MINIMIZE);
    assert(titlebar_hit_test(&cfg, 556, 14, 600, &c) == TITLEBAR_CLICK_MAXIMIZE);
    assert(titlebar_hit_test(&cfg, 580, 14, 600, &c) == TITLEBAR_CLICK_CLOSE);

    // Test 6: _MUZU_TITLEBAR_STATE serialization
    cfg.enabled = 1;
    cfg.height = 32;
    char state_buf[128];
    assert(titlebar_format_state(&cfg, 3, state_buf, sizeof(state_buf)) > 0);
    assert(strcmp(state_buf, "enabled=1\nheight=32\nframed_clients=3\n") == 0);

    // Test 7: client_toggle_maximize (borderless, fixed-size, bordered, and framed)
    LayoutConfig lcfg = { .screen_width = 1920, .screen_height = 1080, .top_inset = 30, .bottom_inset = 60 };
    c.width = 800;
    c.height = 600;
    c.can_fullscreen = 1;
    client_toggle_maximize(NULL, &c, &lcfg);
    assert(c.is_maximized == 1);
    assert(c.y == 30);
    assert(c.height == (1080 - 30 - 60));

    client_toggle_maximize(NULL, &dialog, &lcfg);
    assert(dialog.is_maximized == 0);

    Client bordered = {0};
    bordered.width = 800;
    bordered.height = 600;
    bordered.can_fullscreen = 1;
    LayoutConfig bcfg = {
        .screen_width = 1920,
        .screen_height = 1080,
        .top_inset = 30,
        .bottom_inset = 60,
        .border_width = 3
    };
    client_toggle_maximize(NULL, &bordered, &bcfg);
    assert(bordered.is_maximized == 1);
    assert(bordered.width == 1914);
    assert(bordered.height == (1080 - 30 - 60 - 6));

    Client framed = {0};
    framed.frame = 555;
    framed.titlebar_height = 30;
    framed.width = 700;
    framed.height = 500;
    framed.can_fullscreen = 1;
    client_toggle_maximize(NULL, &framed, &lcfg);
    assert(framed.is_maximized == 1);
    assert(framed.width == 1920 && framed.height == 990);
    client_toggle_maximize(NULL, &framed, &lcfg);
    assert(framed.is_maximized == 0);
    assert(framed.width == 700 && framed.height == 500);

    // Test 8: Headless Cairo rendering (no hardcoded X/M/Z; declarative circle/symbol/text)
    Client render_c = {0};
    render_c.is_focused = 1;
    render_c.can_fullscreen = 1;
    render_c.titlebar_hover_btn = -1;
    snprintf(render_c.title, sizeof(render_c.title), "Demo Window");

    // 8a: buttons="" draws solid background only (no X/M/Z at x=14, 30, 46)
    titlebar_config_parse("enabled=1\nheight=28\nbg_focus=#102030\nshow_title=0\n", &cfg);
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 400, 28);
    assert(cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS);
    titlebar_draw_surface(surf, 400, &render_c, &cfg);
    cairo_surface_flush(surf);
    unsigned char *px = cairo_image_surface_get_data(surf);
    int stride = cairo_image_surface_get_stride(surf);
    uint32_t p_bg = *(uint32_t *)(px + 5 * stride + 5 * 4);
    assert(((p_bg >> 16) & 0xFF) == 0x10);
    assert(((p_bg >> 8) & 0xFF) == 0x20);
    assert((p_bg & 0xFF) == 0x30);
    // Verify no legacy X/M/Z buttons drawn at x=14, y=14
    uint32_t p_legacy = *(uint32_t *)(px + 14 * stride + 14 * 4);
    assert(((p_legacy >> 16) & 0xFF) == 0x10);
    assert(((p_legacy >> 8) & 0xFF) == 0x20);
    assert((p_legacy & 0xFF) == 0x30);

    // 8b: Declarative circle buttons on left (close red at center x = 8 + 12 = 20, y = 14)
    titlebar_config_parse(
        "enabled=1\nheight=28\nbg_focus=#102030\nbutton_side=left\n"
        "button_style=circle\nbutton_spacing=24\nbutton_size=12\n"
        "buttons=close,minimize,maximize\nbtn_close_color=#ff0000\n",
        &cfg);
    titlebar_draw_surface(surf, 400, &render_c, &cfg);
    cairo_surface_flush(surf);
    uint32_t p_btn0 = *(uint32_t *)(px + 14 * stride + 20 * 4);
    assert(((p_btn0 >> 16) & 0xFF) > 200);
    assert(((p_btn0 >> 8) & 0xFF) < 40);
    assert((p_btn0 & 0xFF) < 40);

    // 8c: Symbol & text modes, centered title, hovered button, unfocused, and narrow width
    render_c.titlebar_hover_btn = 0;
    titlebar_config_parse(
        "enabled=1\nheight=28\ntitle_align=center\nbutton_side=right\n"
        "button_style=symbol\nbuttons=minimize,maximize,close\n",
        &cfg);
    titlebar_draw_surface(surf, 400, &render_c, &cfg);
    assert(cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS);

    render_c.is_focused = 0;
    titlebar_config_parse(
        "enabled=1\nheight=28\ntitle_align=center\nbutton_side=right\n"
        "button_style=text\nbuttons=close,maximize,minimize\nbtn_close_label=Q\n",
        &cfg);
    titlebar_draw_surface(surf, 400, &render_c, &cfg);
    assert(cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(surf);

    cairo_surface_t *narrow = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 60, 28);
    titlebar_draw_surface(narrow, 60, &render_c, &cfg);
    assert(cairo_surface_status(narrow) == CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(narrow);

    printf("test_titlebar passed!\n");
    return 0;
}
