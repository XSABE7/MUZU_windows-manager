// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "theme.h"

static void assert_color_hex(ColorRGBA c, const char *expected_hex) {
    char buf[16];
    theme_color_to_hex(c, buf, sizeof(buf));
    assert(strcmp(buf, expected_hex) == 0);
    assert(c.a > 0.0 && c.a <= 1.0);
}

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

static void test_theme_default_light(void) {
    GtkTheme t;
    memset(&t, 0xAA, sizeof(t));
    theme_load_with_ini(&t, NULL, "cairo", "/nonexistent/gtk-3.0/settings.ini");

    assert(t.is_dark == 0);
    assert(fabs(t.corner_radius - 0.0) < 1e-9);
    assert_color_hex(t.bg_surface, "#f5f5f5");
    assert_color_hex(t.panel_bg, "#ffffff");
    assert_color_hex(t.border_color, "#d0d0d0");
    assert_color_hex(t.fg_color, "#1f2328");
    assert_color_hex(t.hover_bg, "#e6e6e6");
    assert_color_hex(t.accent_color, "#4a4a4a");
    assert(t.separator_color.a > 0.0);
    assert(t.hover_fg.a > 0.0);
}

static void test_theme_dark(void) {
    GtkTheme t;
    memset(&t, 0xAA, sizeof(t));
    theme_load_with_ini(&t, "dark", "cairo", NULL);

    assert(t.is_dark == 1);
    assert(t.use_gtk3 == 0);
    assert(fabs(t.corner_radius - 0.0) < 1e-9);
    assert_color_hex(t.bg_surface, "#222222");
    assert_color_hex(t.panel_bg, "#2a2a2a");
    assert_color_hex(t.border_color, "#3d3d3d");
    assert_color_hex(t.fg_color, "#e6e6e6");
    assert_color_hex(t.hover_bg, "#363636");
    assert_color_hex(t.accent_color, "#a8a8a8");
}

static void test_theme_auto_ini_detection(void) {
    char p1[] = "/tmp/muzuwm_test_ini_XXXXXX";
    write_temp_ini(p1, "[Settings]\ngtk-application-prefer-dark-theme=1\n");
    assert(theme_resolve_is_dark("auto", p1) == 1);
    GtkTheme t;
    theme_load_with_ini(&t, "auto", "cairo", p1);
    assert(t.is_dark == 1);
    unlink(p1);

    char p2[] = "/tmp/muzuwm_test_ini_XXXXXX";
    write_temp_ini(p2, "[Settings]\ngtk-theme-name=Adwaita-dark\n");
    assert(theme_resolve_is_dark("auto", p2) == 1);
    theme_load_with_ini(&t, "auto", "cairo", p2);
    assert(t.is_dark == 1);
    unlink(p2);

    char p3[] = "/tmp/muzuwm_test_ini_XXXXXX";
    write_temp_ini(p3, "[Settings]\ngtk-theme-name = Yaru-DARK\n");
    assert(theme_resolve_is_dark("auto", p3) == 1);
    unlink(p3);

    char p4[] = "/tmp/muzuwm_test_ini_XXXXXX";
    write_temp_ini(p4, "[Settings]\ngtk-theme-name=Adwaita\ngtk-application-prefer-dark-theme=0\n");
    assert(theme_resolve_is_dark("auto", p4) == 0);
    theme_load_with_ini(&t, "auto", "cairo", p4);
    assert(t.is_dark == 0);
    unlink(p4);
}

static void test_theme_auto_missing_ini_defaults_light(void) {
    assert(theme_resolve_is_dark("auto", NULL) == 0);
    assert(theme_resolve_is_dark("auto", "/tmp/muzuwm_nonexistent_settings_99999.ini") == 0);

    char p_empty[] = "/tmp/muzuwm_test_ini_empty_XXXXXX";
    write_temp_ini(p_empty, "");
    assert(theme_resolve_is_dark("auto", p_empty) == 0);
    unlink(p_empty);

    char p_malformed[] = "/tmp/muzuwm_test_ini_bad_XXXXXX";
    write_temp_ini(p_malformed,
                   "[[[not a section\n"
                   "no_equals_sign\n"
                   "=\n"
                   "[OtherSection]\n"
                   "gtk-application-prefer-dark-theme=1\n"
                   "gtk-theme-name=Something-dark\n");
    assert(theme_resolve_is_dark("auto", p_malformed) == 0);
    unlink(p_malformed);

    /* Comment longer than 512 bytes must not wrap into a fake key=value directive */
    char p_long[] = "/tmp/muzuwm_test_ini_long_XXXXXX";
    char long_buf[700];
    memset(long_buf, 'x', 540);
    long_buf[0] = '#';
    snprintf(long_buf + 540, sizeof(long_buf) - 540, "gtk-application-prefer-dark-theme=1\n");
    write_temp_ini(p_long, long_buf);
    assert(theme_resolve_is_dark("auto", p_long) == 0);
    unlink(p_long);
}

static void test_theme_backend_fallback(void) {
    GtkTheme t;
    theme_load_with_ini(&t, "light", "gtk3", "/nonexistent");
    if (!theme_has_gtk3_support()) {
        assert(t.use_gtk3 == 0);
        assert_color_hex(t.bg_surface, "#f5f5f5");
    }

    theme_load(&t, "light", "cairo");
    assert(t.use_gtk3 == 0);
    assert(t.is_dark == 0);

    assert(theme_color_to_xpixel(NULL, t.bg_surface, 0x1234UL) == 0x1234UL);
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

int main(void) {
    test_theme_default_light();
    test_theme_dark();
    test_theme_auto_ini_detection();
    test_theme_auto_missing_ini_defaults_light();
    test_theme_backend_fallback();
    test_theme_color_to_hex();
    printf("All theme tests passed!\n");
    return 0;
}
