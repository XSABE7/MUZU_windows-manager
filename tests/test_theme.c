#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "theme.h"

static void write_temp_ini(char *tmpl, const char *content) {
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

static void test_theme_mode_resolution(void) {
    assert(theme_resolve_is_dark("light", NULL) == 0);
    assert(theme_resolve_is_dark("dark", NULL) == 1);
    assert(theme_resolve_is_dark("DARK", NULL) == 1);
    assert(theme_resolve_is_dark("auto", NULL) == 0);
    assert(theme_resolve_is_dark("", NULL) == 0);
    assert(theme_resolve_is_dark(NULL, NULL) == 0);
    assert(theme_resolve_is_dark("midnight", NULL) == 0);

    char p1[] = "/tmp/muzuwm_test_ini_XXXXXX";
    write_temp_ini(p1, "[Settings]\ngtk-application-prefer-dark-theme=1\n");
    assert(theme_resolve_is_dark("auto", p1) == 0);
    unlink(p1);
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

static void test_theme_gtk3_load(void) {
    GtkTheme t;
    memset(&t, 0xAA, sizeof(t));
    const char *disp = getenv("DISPLAY");
    if (!disp || disp[0] == '\0') {
        assert(theme_load(&t, "light") == 0);
        assert(t.bg_surface.a == 0.0);
        assert(t.fg_color.a == 0.0);
        return;
    }

    assert(theme_load_with_ini(&t, "light", "/nonexistent/gtk-3.0/settings.ini") == 1);
    assert(t.is_dark == 0);
    assert(t.bg_surface.a > 0.0 && t.bg_surface.a <= 1.0);
    assert(t.fg_color.a > 0.0 && t.fg_color.a <= 1.0);
    assert(t.hover_bg.a > 0.0 && t.hover_bg.a <= 1.0);
    assert(t.hover_fg.a > 0.0 && t.hover_fg.a <= 1.0);
    assert(t.accent_color.a > 0.0 && t.accent_color.a <= 1.0);
    assert(t.border_color.a > 0.0 && t.border_color.a <= 1.0);
    assert(t.separator_color.a > 0.0 && t.separator_color.a <= 1.0);

    assert(theme_load_with_ini(&t, "dark", NULL) == 1);
    assert(t.is_dark == 1);
    assert(t.bg_surface.a > 0.0 && t.bg_surface.a <= 1.0);
    assert(t.fg_color.a > 0.0 && t.fg_color.a <= 1.0);
    assert(t.hover_bg.a > 0.0 && t.hover_bg.a <= 1.0);
    assert(t.hover_fg.a > 0.0 && t.hover_fg.a <= 1.0);
    assert(t.accent_color.a > 0.0 && t.accent_color.a <= 1.0);
    assert(t.border_color.a > 0.0 && t.border_color.a <= 1.0);
    assert(t.separator_color.a > 0.0 && t.separator_color.a <= 1.0);

    assert(theme_color_to_xpixel(NULL, t.bg_surface, 0x1234UL) == 0x1234UL);
}

int main(void) {
    test_theme_mode_resolution();
    test_theme_color_to_hex();
    test_theme_gtk3_load();
    printf("All theme tests passed!\n");
    return 0;
}
