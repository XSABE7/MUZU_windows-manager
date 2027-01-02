// this for MUZU made in 2027-01-02 by peachyx86SABE7, Fix and verify by Antigravity and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <dirent.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "anim_config.h"

static void remove_dir_recursive(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *ent;
    char path[1024];
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        int n = snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        if (n > 0 && (size_t)n < sizeof(path)) {
            struct stat st;
            if (lstat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
                remove_dir_recursive(path);
            } else {
                unlink(path);
            }
        }
    }
    closedir(d);
    rmdir(dir);
}

static void write_text_file(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    size_t len = strlen(content);
    assert(fwrite(content, 1, len, f) == len);
    assert(fclose(f) == 0);
}

static char *read_file_all(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    assert(f != NULL);
    assert(fseek(f, 0, SEEK_END) == 0);
    long sz = ftell(f);
    assert(sz >= 0);
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    assert(buf != NULL);
    if (sz > 0) {
        assert(fread(buf, 1, (size_t)sz, f) == (size_t)sz);
    }
    buf[sz] = '\0';
    fclose(f);
    if (out_len) *out_len = (size_t)sz;
    return buf;
}

static const AnimCurve *find_curve(const AnimConfig *cfg, const char *name) {
    for (int i = 0; i < cfg->curve_count; i++) {
        if (strcmp(cfg->curves[i].name, name) == 0) {
            return &cfg->curves[i];
        }
    }
    return NULL;
}

static void test_init_presets(void) {
    AnimPreset presets[4] = {
        ANIM_PRESET_HYPRLAND,
        ANIM_PRESET_SUBTLE,
        ANIM_PRESET_SNAPPY,
        ANIM_PRESET_OFF
    };

    for (int p = 0; p < 4; p++) {
        AnimConfig cfg;
        memset(&cfg, 0xaa, sizeof(cfg));
        anim_config_init_preset(&cfg, presets[p]);

        assert(cfg.preset == presets[p]);
        assert(cfg.enabled == (presets[p] == ANIM_PRESET_OFF ? 0 : 1));
        assert(cfg.curve_count > 0 && cfg.curve_count <= ANIM_MAX_CURVES);

        for (int i = 0; i < ANIM_LEAF_COUNT; i++) {
            const AnimRule *r = &cfg.rules[i];
            assert(r->leaf == (AnimLeaf)i);
            assert(r->enabled == 0 || r->enabled == 1);
            assert(r->duration_ms >= 0 && r->duration_ms <= 2000);
            assert(find_curve(&cfg, r->curve) != NULL);
            assert(r->style[0] != '\0');
            if (presets[p] == ANIM_PRESET_OFF) {
                assert(r->enabled == 0);
            }
        }
    }

    AnimConfig hyp;
    anim_config_init_preset(&hyp, ANIM_PRESET_HYPRLAND);
    assert(hyp.rules[ANIM_LEAF_WINDOWS_IN].duration_ms == 280);
    assert(strcmp(hyp.rules[ANIM_LEAF_WINDOWS_IN].curve, "overshot") == 0);
    const AnimCurve *overshot = find_curve(&hyp, "overshot");
    assert(overshot != NULL);
    assert(overshot->y2 > 1.0);
    assert(fabs(overshot->x1 - 0.05) < 1e-6);
    assert(fabs(overshot->y1 - 0.9) < 1e-6);
    assert(fabs(overshot->x2 - 0.1) < 1e-6);
    assert(fabs(overshot->y2 - 1.06) < 1e-6);
}

static void test_parse_preset(void) {
    AnimPreset p = ANIM_PRESET_OFF;
    assert(anim_config_parse_preset("hyprland", &p) == 1 && p == ANIM_PRESET_HYPRLAND);
    assert(anim_config_parse_preset("SUBTLE", &p) == 1 && p == ANIM_PRESET_SUBTLE);
    assert(anim_config_parse_preset("Snappy", &p) == 1 && p == ANIM_PRESET_SNAPPY);
    assert(anim_config_parse_preset("off", &p) == 1 && p == ANIM_PRESET_OFF);

    assert(anim_config_parse_preset("unknown", &p) == 0);
    assert(anim_config_parse_preset("", &p) == 0);
    assert(anim_config_parse_preset(NULL, &p) == 0);
    assert(anim_config_parse_preset("hyprland", NULL) == 0);
}

static void test_load_from_file_valid_and_override(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_anim_load_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);
    char path[1024];
    snprintf(path, sizeof(path), "%s/settings.conf", tmp_dir);

    write_text_file(
        path,
        "# animation settings\n"
        "enable_animations = 1\n"
        "animation_preset = snappy\n"
        "anim_bezier = bouncy, 0.12, 0.85, 0.22, 1.25\n"
        "anim_bezier = overshot, 0.08, 0.92, 0.12, 1.15\n"
        "anim_rule = windows_in, 1, 310, bouncy, slide\n"
        "anim_rule = windows_out, 1, 175, overshot, fade\n"
        "anim_rule = shade, 0, 0, linear, none\n");

    AnimConfig cfg;
    assert(anim_config_load_from_file(path, &cfg) == 0);
    assert(cfg.enabled == 1);
    assert(cfg.preset == ANIM_PRESET_SNAPPY);

    const AnimCurve *bouncy = find_curve(&cfg, "bouncy");
    assert(bouncy != NULL);
    assert(fabs(bouncy->x1 - 0.12) < 1e-6);
    assert(fabs(bouncy->y2 - 1.25) < 1e-6);

    const AnimCurve *overshot = find_curve(&cfg, "overshot");
    assert(overshot != NULL);
    assert(fabs(overshot->x1 - 0.08) < 1e-6);
    assert(fabs(overshot->y2 - 1.15) < 1e-6);

    assert(cfg.rules[ANIM_LEAF_WINDOWS_IN].enabled == 1);
    assert(cfg.rules[ANIM_LEAF_WINDOWS_IN].duration_ms == 310);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_IN].curve, "bouncy") == 0);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_IN].style, "slide") == 0);

    assert(cfg.rules[ANIM_LEAF_WINDOWS_OUT].enabled == 1);
    assert(cfg.rules[ANIM_LEAF_WINDOWS_OUT].duration_ms == 175);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_OUT].curve, "overshot") == 0);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_OUT].style, "fade") == 0);

    assert(cfg.rules[ANIM_LEAF_SHADE].enabled == 0);
    assert(cfg.rules[ANIM_LEAF_SHADE].duration_ms == 0);
    assert(strcmp(cfg.rules[ANIM_LEAF_SHADE].style, "none") == 0);

    remove_dir_recursive(tmp_dir);
}

static void test_load_from_file_rejects_invalid(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_anim_bad_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);
    char path[1024];
    snprintf(path, sizeof(path), "%s/settings.conf", tmp_dir);

    write_text_file(
        path,
        "animation_preset = hyprland\n"
        "enable_animations = maybe\n"
        "animation_preset = bogus\n"
        "anim_bezier = badx, 1.5, 0.5, 0.2, 1.0\n"
        "anim_bezier = badx2, 0.1, 0.5, -0.2, 1.0\n"
        "anim_bezier = bady, 0.1, 3.0, 0.2, 1.0\n"
        "anim_bezier = bady2, 0.1, 0.5, 0.2, -2.5\n"
        "anim_bezier = bad\"name, 0.1, 0.5, 0.2, 1.0\n"
        "anim_bezier = ctrl\x07name, 0.1, 0.5, 0.2, 1.0\n"
        "anim_bezier = this_curve_name_is_way_too_long_32c, 0.1, 0.5, 0.2, 1.0\n"
        "anim_rule = windows_in, 1, 5000, overshot, popin\n"
        "anim_rule = windows_in, 1, -1, overshot, popin\n"
        "anim_rule = windows_in, 1, 200, missingCurve, popin\n"
        "anim_rule = bogus_leaf, 1, 200, overshot, popin\n"
        "anim_rule = windows_in, 1, 200, overshot, morph\n"
        "anim_rule = windows_move, 1, 200, easeOut, popin\n"
        "anim_rule = windows_out, 1, 200, easeIn, \x1b[31mfade\n"
        "anim_rule = fade, 2, 200, fadeCurve, fade\n");

    AnimConfig cfg;
    assert(anim_config_load_from_file(path, &cfg) == 0);
    assert(cfg.enabled == 1);
    assert(cfg.preset == ANIM_PRESET_HYPRLAND);
    assert(find_curve(&cfg, "badx") == NULL);
    assert(find_curve(&cfg, "badx2") == NULL);
    assert(find_curve(&cfg, "bady") == NULL);
    assert(find_curve(&cfg, "bady2") == NULL);
    assert(cfg.rules[ANIM_LEAF_WINDOWS_IN].duration_ms == 280);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_IN].curve, "overshot") == 0);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_IN].style, "popin") == 0);
    assert(cfg.rules[ANIM_LEAF_WINDOWS_MOVE].duration_ms == 260);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_MOVE].style, "morph") == 0);
    assert(cfg.rules[ANIM_LEAF_WINDOWS_OUT].duration_ms == 180);
    assert(strcmp(cfg.rules[ANIM_LEAF_WINDOWS_OUT].style, "popin") == 0);
    assert(cfg.rules[ANIM_LEAF_FADE].duration_ms == 180);

    /* Enforce ANIM_MAX_CURVES and ANIM_MAX_RULES caps */
    char buf[4096];
    size_t off = 0;
    for (int i = 0; i < 20; i++) {
        int n = snprintf(buf + off, sizeof(buf) - off,
                         "anim_bezier = c%d, 0.1, 0.2, 0.3, 0.4\n", i);
        assert(n > 0 && off + (size_t)n < sizeof(buf));
        off += (size_t)n;
    }
    for (int i = 0; i < 16; i++) {
        int n = snprintf(buf + off, sizeof(buf) - off,
                         "anim_rule = fade, 1, %d, linear, fade\n", 100 + i);
        assert(n > 0 && off + (size_t)n < sizeof(buf));
        off += (size_t)n;
    }
    int n = snprintf(buf + off, sizeof(buf) - off,
                     "anim_rule = fade, 1, 999, linear, fade\n");
    assert(n > 0 && off + (size_t)n < sizeof(buf));
    write_text_file(path, buf);

    assert(anim_config_load_from_file(path, &cfg) == 0);
    assert(cfg.curve_count == ANIM_MAX_CURVES);
    assert(cfg.rules[ANIM_LEAF_FADE].duration_ms == 115);

    assert(anim_config_load_from_file(NULL, &cfg) == -1);
    assert(anim_config_load_from_file(path, NULL) == -1);

    remove_dir_recursive(tmp_dir);
}

static void test_render_picom_safety_and_ordering(void) {
    AnimConfig cfg;
    anim_config_init_preset(&cfg, ANIM_PRESET_HYPRLAND);

    char small[64];
    assert(anim_config_render_picom(&cfg, small, sizeof(small)) == -1);
    assert(anim_config_render_picom(NULL, small, sizeof(small)) == -1);
    assert(anim_config_render_picom(&cfg, NULL, 1024) == -1);

    char out[32768];
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);

    assert(strstr(out, "opacity = 0.94;") != NULL);
    assert(strstr(out, "inactive-opacity") == NULL);
    assert(strstr(out, "dim = 0.04;") == NULL);
    assert(strstr(out, "corner-radius = 12;") != NULL);
    assert(strstr(out, "shadow = true;") != NULL);
    assert(strstr(out, "dual_kawase") != NULL);
    assert(strstr(out, "cubic-bezier(0.05, 0.9, 0.1, 1.06)") != NULL);

    const char *normal = strstr(out, "match = \"(window_type = 'normal' || window_type = 'dialog')");
    const char *hint   = strstr(out, "match = \"_MUZU_ANIM_HINT = 'minimize'\";");
    const char *ws     = strstr(out, "match = \"_MUZU_WS_SLIDE = 'slide_out_left'\";");
    const char *fs     = strstr(out, "match = \"fullscreen\";");

    assert(normal != NULL);
    assert(hint != NULL);
    assert(ws != NULL);
    assert(fs != NULL);
    assert(hint > normal);
    assert(ws > hint);
    assert(fs > ws);
    assert(strstr(fs, "animations = ();") != NULL);

    /* Rule 2 must always exclude fullscreen, and omit hint exclusions when all active */
    const char *normal_end = strstr(normal, "\";");
    assert(normal_end != NULL);
    char rule2_match[1024];
    size_t mlen = (size_t)(normal_end - normal);
    assert(mlen < sizeof(rule2_match));
    memcpy(rule2_match, normal, mlen);
    rule2_match[mlen] = '\0';
    assert(strstr(rule2_match, "&& !fullscreen") != NULL);
    assert(strstr(rule2_match, "!(_MUZU_ANIM_HINT") == NULL);
    assert(strstr(rule2_match, "!(_MUZU_WS_SLIDE") == NULL);

    /* Individually disabling minimize/shade/workspaces must exclude them from rule 2 */
    const AnimLeaf leaves[3] = { ANIM_LEAF_MINIMIZE, ANIM_LEAF_SHADE, ANIM_LEAF_WORKSPACES };
    const char *exclusions[3] = {
        "&& !(_MUZU_ANIM_HINT = 'minimize' || _MUZU_ANIM_HINT = 'restore')",
        "&& !(_MUZU_ANIM_HINT = 'shade' || _MUZU_ANIM_HINT = 'unshade')",
        "&& !(_MUZU_WS_SLIDE = 'slide_out_left' || _MUZU_WS_SLIDE = 'slide_out_right' || _MUZU_WS_SLIDE = 'slide_in_right' || _MUZU_WS_SLIDE = 'slide_in_left')"
    };
    for (int i = 0; i < 3; i++) {
        AnimConfig dcfg;
        anim_config_init_preset(&dcfg, ANIM_PRESET_HYPRLAND);
        dcfg.rules[leaves[i]].enabled = 0;
        assert(anim_config_render_picom(&dcfg, out, sizeof(out)) == 0);
        const char *m = strstr(out, "match = \"(window_type = 'normal' || window_type = 'dialog')");
        assert(m != NULL);
        const char *mend = strstr(m, "\";");
        assert(mend != NULL);
        mlen = (size_t)(mend - m);
        assert(mlen < sizeof(rule2_match));
        memcpy(rule2_match, m, mlen);
        rule2_match[mlen] = '\0';
        assert(strstr(rule2_match, "&& !fullscreen") != NULL);
        for (int j = 0; j < 3; j++) {
            if (j == i) {
                assert(strstr(rule2_match, exclusions[j]) != NULL);
            } else {
                assert(strstr(rule2_match, exclusions[j]) == NULL);
            }
        }
    }

    /* All three individually disabled while windows_in stays enabled */
    {
        AnimConfig dcfg;
        anim_config_init_preset(&dcfg, ANIM_PRESET_HYPRLAND);
        dcfg.rules[ANIM_LEAF_MINIMIZE].enabled = 0;
        dcfg.rules[ANIM_LEAF_SHADE].enabled = 0;
        dcfg.rules[ANIM_LEAF_WORKSPACES].enabled = 0;
        assert(anim_config_render_picom(&dcfg, out, sizeof(out)) == 0);
        const char *m = strstr(out, "match = \"(window_type = 'normal' || window_type = 'dialog')");
        assert(m != NULL);
        const char *mend = strstr(m, "\";");
        assert(mend != NULL);
        mlen = (size_t)(mend - m);
        assert(mlen < sizeof(rule2_match));
        memcpy(rule2_match, m, mlen);
        rule2_match[mlen] = '\0';
        assert(strstr(rule2_match, "&& !fullscreen") != NULL);
        for (int j = 0; j < 3; j++) {
            assert(strstr(rule2_match, exclusions[j]) != NULL);
        }
    }

    /* Ensure decimal dots inside cubic-bezier expressions even if LC_NUMERIC changes */
    const char *old_loc = setlocale(LC_NUMERIC, NULL);
    char saved_loc[64] = "";
    if (old_loc) {
        snprintf(saved_loc, sizeof(saved_loc), "%s", old_loc);
    }
    const char *candidates[] = { "de_DE.UTF-8", "fr_FR.UTF-8", "C.UTF-8", "C" };
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (setlocale(LC_NUMERIC, candidates[i]) != NULL) {
            char loc_out[32768];
            assert(anim_config_render_picom(&cfg, loc_out, sizeof(loc_out)) == 0);
            assert(strstr(loc_out, "cubic-bezier(0.05, 0.9, 0.1, 1.06)") != NULL);
            assert(strstr(loc_out, "duration = 0.28;") != NULL);
        }
    }
    if (saved_loc[0] != '\0') {
        setlocale(LC_NUMERIC, saved_loc);
    }

    /* Disabled via enable_animations = 0 */
    cfg.enabled = 0;
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);
    assert(strstr(out, "animations = ();") != NULL);
    assert(strstr(out, "cubic-bezier(") == NULL);
    assert(strstr(out, "corner-radius = 12;") != NULL);
    assert(strstr(out, "shadow = true;") != NULL);
    assert(strstr(out, "dual_kawase") != NULL);

    /* Disabled via animation_preset = off */
    anim_config_init_preset(&cfg, ANIM_PRESET_OFF);
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);
    assert(strstr(out, "animations = ();") != NULL);
    assert(strstr(out, "cubic-bezier(") == NULL);
    assert(strstr(out, "corner-radius = 12;") != NULL);
    assert(strstr(out, "shadow = true;") != NULL);
    assert(strstr(out, "dual_kawase") != NULL);

    /* Subtle and snappy render cleanly */
    anim_config_init_preset(&cfg, ANIM_PRESET_SUBTLE);
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);
    assert(strstr(out, "cubic-bezier(0.2, 0.9, 0.2, 1.0)") != NULL);

    anim_config_init_preset(&cfg, ANIM_PRESET_SNAPPY);
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);
    assert(strstr(out, "cubic-bezier(0.1, 1.0, 0.2, 1.0)") != NULL);

    /* duration_ms = 0 omits rule (picom v13 requires duration > 0); 1ms never rounds to 0.0 */
    anim_config_init_preset(&cfg, ANIM_PRESET_HYPRLAND);
    cfg.rules[ANIM_LEAF_WINDOWS_IN].duration_ms = 0;
    cfg.rules[ANIM_LEAF_WINDOWS_OUT].duration_ms = 1;
    assert(anim_config_render_picom(&cfg, out, sizeof(out)) == 0);
    assert(strstr(out, "duration = 0.0;") == NULL);
    assert(strstr(out, "duration = 0.001;") != NULL);
}

static void test_sync_picom_dir(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_anim_sync_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);

    char gen_path[1024];
    char user_path[1024];
    char settings_path[1024];
    snprintf(gen_path, sizeof(gen_path), "%s/picom.generated.conf", tmp_dir);
    snprintf(user_path, sizeof(user_path), "%s/picom.conf", tmp_dir);
    snprintf(settings_path, sizeof(settings_path), "%s/settings.conf", tmp_dir);

    /* First sync without settings.conf uses defaults, writes 0600, returns 1 */
    assert(anim_config_sync_picom_dir(tmp_dir) == 1);
    struct stat st1;
    assert(stat(gen_path, &st1) == 0);
    assert((st1.st_mode & 0777) == 0600);

    /* Second sync with unchanged state returns 0 and preserves inode */
    assert(anim_config_sync_picom_dir(tmp_dir) == 0);
    struct stat st2;
    assert(stat(gen_path, &st2) == 0);
    assert(st1.st_ino == st2.st_ino);

    /* Changing settings.conf updates generated file and returns 1 */
    write_text_file(settings_path, "animation_preset = off\n");
    assert(anim_config_sync_picom_dir(tmp_dir) == 1);
    struct stat st3;
    assert(stat(gen_path, &st3) == 0);
    assert((st3.st_mode & 0777) == 0600);
    size_t len = 0;
    char *content = read_file_all(gen_path, &len);
    assert(strstr(content, "cubic-bezier(") == NULL);
    free(content);

    /* When user picom.conf exists, sync returns 0 and touches neither file */
    unlink(gen_path);
    write_text_file(user_path, "# user override\n");
    assert(anim_config_sync_picom_dir(tmp_dir) == 0);
    assert(access(gen_path, F_OK) != 0);
    content = read_file_all(user_path, &len);
    assert(strcmp(content, "# user override\n") == 0);
    free(content);

    /* Also verify anim_config_sync_picom() honors XDG_CONFIG_HOME */
    char xdg_dir[] = "/tmp/muzuwm_test_anim_xdg_XXXXXX";
    assert(mkdtemp(xdg_dir) != NULL);
    const char *old_xdg = getenv("XDG_CONFIG_HOME");
    char saved_xdg[1024] = "";
    if (old_xdg) snprintf(saved_xdg, sizeof(saved_xdg), "%s", old_xdg);
    assert(setenv("XDG_CONFIG_HOME", xdg_dir, 1) == 0);
    assert(anim_config_sync_picom() == 1);
    assert(anim_config_sync_picom() == 0);
    snprintf(gen_path, sizeof(gen_path), "%s/muzuwm/picom.generated.conf", xdg_dir);
    assert(stat(gen_path, &st1) == 0);
    assert((st1.st_mode & 0777) == 0600);
    if (old_xdg) {
        setenv("XDG_CONFIG_HOME", saved_xdg, 1);
    } else {
        unsetenv("XDG_CONFIG_HOME");
    }

    remove_dir_recursive(xdg_dir);
    remove_dir_recursive(tmp_dir);
}

int main(void) {
    test_init_presets();
    test_parse_preset();
    test_load_from_file_valid_and_override();
    test_load_from_file_rejects_invalid();
    test_render_picom_safety_and_ordering();
    test_sync_picom_dir();
    printf("All anim_config tests passed!\n");
    return 0;
}
