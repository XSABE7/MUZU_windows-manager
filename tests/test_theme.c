#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "theme.h"

static void test_theme_mode_resolution(void) {
    assert(theme_resolve_is_dark("light", NULL) == 0);
    assert(theme_resolve_is_dark("dark", NULL) == 1);
    assert(theme_resolve_is_dark("DARK", NULL) == 1);
    assert(theme_resolve_is_dark("auto", NULL) == 0);
    assert(theme_resolve_is_dark("", NULL) == 0);
    assert(theme_resolve_is_dark(NULL, NULL) == 0);
    assert(theme_resolve_is_dark("midnight", NULL) == 0);
}

static void test_theme_color_to_hex(void) {
    char buf[16];
    ColorRGBA c = { 245.0 / 255.0, 245.0 / 255.0, 245.0 / 255.0, 1.0 };
    theme_color_to_hex(c, buf, sizeof(buf));
    assert(strcmp(buf, "#f5f5f5") == 0);

    ColorRGBA clamped = { -0.5, 1.5, 0.0, 1.0 };
    theme_color_to_hex(clamped, buf, sizeof(buf));
    assert(strcmp(buf, "#00ff00") == 0);

    theme_color_to_hex(c, NULL, 16);
    theme_color_to_hex(c, buf, 0);
}

static void test_theme_palette_load(void) {
    GtkTheme t;
    assert(theme_load(NULL, "light") == 0);
    assert(theme_load_with_ini(&t, "light", NULL) == 1);
    assert(t.is_dark == 0);
    assert(t.bg_surface.a == 1.0);
    assert(t.fg_color.a == 1.0);
    assert(t.hover_bg.a == 1.0);
    assert(t.hover_fg.a == 1.0);
    assert(t.accent_color.a == 1.0);
    assert(t.border_color.a == 1.0);
    assert(t.separator_color.a == 1.0);

    assert(theme_load_with_ini(&t, "dark", NULL) == 1);
    assert(t.is_dark == 1);
    assert(t.bg_surface.r < 0.2);
    assert(t.fg_color.r > 0.8);
    assert(theme_color_to_xpixel(NULL, t.bg_surface, 0x1234UL) == 0x1234UL);
}

int main(void) {
    test_theme_mode_resolution();
    test_theme_color_to_hex();
    test_theme_palette_load();
    printf("All theme tests passed!\n");
    return 0;
}
