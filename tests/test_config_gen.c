// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "config_gen.h"

static char *read_file_all(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    assert(f != NULL);
    assert(fseek(f, 0, SEEK_END) == 0);
    long sz = ftell(f);
    assert(sz >= 0);
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    assert(buf != NULL);
    size_t n = fread(buf, 1, (size_t)sz, f);
    assert(n == (size_t)sz);
    buf[sz] = '\0';
    fclose(f);
    if (out_len) *out_len = (size_t)sz;
    return buf;
}

static void remove_dir_recursive(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *ent;
    char path[1024];
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        unlink(path);
    }
    closedir(d);
    rmdir(dir);
}

static void test_config_gen_safe_and_force(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_cfg_gen_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);

    assert(config_gen_write_defaults(tmp_dir, CONFIG_GEN_ALL, 0) == 0);

    const char *names[4] = { "settings.conf", "shortcuts.conf", "rules.conf", "b4u.conf" };
    ConfigGenTarget targets[4] = {
        CONFIG_GEN_SETTINGS, CONFIG_GEN_SHORTCUTS, CONFIG_GEN_RULES, CONFIG_GEN_B4U
    };

    char path[1024];
    for (int i = 0; i < 4; i++) {
        snprintf(path, sizeof(path), "%s/%s", tmp_dir, names[i]);
        struct stat st;
        assert(stat(path, &st) == 0);
        assert((st.st_mode & 0777) == 0600);

        size_t len = 0;
        char *content = read_file_all(path, &len);
        const char *tmpl = config_gen_template(targets[i]);
        assert(tmpl != NULL);
        assert(len == strlen(tmpl));
        assert(memcmp(content, tmpl, len) == 0);
        free(content);
    }

    /* Modify settings.conf and verify force=0 preserves it */
    snprintf(path, sizeof(path), "%s/settings.conf", tmp_dir);
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    fputs("custom = 1\n", f);
    fclose(f);

    assert(config_gen_write_defaults(tmp_dir, CONFIG_GEN_ALL, 0) == 0);
    size_t len = 0;
    char *content = read_file_all(path, &len);
    assert(strcmp(content, "custom = 1\n") == 0);
    free(content);

    /* Re-run with force=1 and verify default template is restored atomically */
    assert(config_gen_write_defaults(tmp_dir, CONFIG_GEN_ALL, 1) == 0);
    struct stat st;
    assert(stat(path, &st) == 0);
    assert((st.st_mode & 0777) == 0600);
    content = read_file_all(path, &len);
    const char *tmpl = config_gen_template(CONFIG_GEN_SETTINGS);
    assert(len == strlen(tmpl));
    assert(memcmp(content, tmpl, len) == 0);
    free(content);

    remove_dir_recursive(tmp_dir);
}

static void test_config_gen_targets(void) {
    ConfigGenTarget t = CONFIG_GEN_NONE;
    assert(config_gen_parse_target("all", &t) == 1 && t == CONFIG_GEN_ALL);
    assert(config_gen_parse_target("settings", &t) == 1 && t == CONFIG_GEN_SETTINGS);
    assert(config_gen_parse_target("shortcuts", &t) == 1 && t == CONFIG_GEN_SHORTCUTS);
    assert(config_gen_parse_target("rules", &t) == 1 && t == CONFIG_GEN_RULES);
    assert(config_gen_parse_target("b4u", &t) == 1 && t == CONFIG_GEN_B4U);

    assert(config_gen_parse_target("bogus", &t) == 0);
    assert(config_gen_parse_target("", &t) == 0);
    assert(config_gen_parse_target(NULL, &t) == 0);
    assert(config_gen_parse_target("all", NULL) == 0);

    assert(config_gen_template(CONFIG_GEN_NONE) == NULL);
    assert(config_gen_template(CONFIG_GEN_ALL) == NULL);
}

static void test_config_gen_templates_clean(void) {
    ConfigGenTarget targets[4] = {
        CONFIG_GEN_SETTINGS, CONFIG_GEN_SHORTCUTS, CONFIG_GEN_RULES, CONFIG_GEN_B4U
    };
    const char *forbidden[] = {
        "#89b4fa", "#45475a", "#16161a", "#1e1e2e",
        "Super+F1", "toggle_tiling_mode", "tiling_snap_",
        "free_move_", "Super+Shift+Drag", "@MOVE", "[kb]"
    };
    size_t n_forbidden = sizeof(forbidden) / sizeof(forbidden[0]);

    for (int i = 0; i < 4; i++) {
        const char *tmpl = config_gen_template(targets[i]);
        assert(tmpl != NULL && tmpl[0] != '\0');
        for (size_t j = 0; j < n_forbidden; j++) {
            assert(strstr(tmpl, forbidden[j]) == NULL);
        }
    }

    const char *settings = config_gen_template(CONFIG_GEN_SETTINGS);
    assert(strstr(settings, "enable_compositor") != NULL);
    assert(strstr(settings, "enable_polkit") != NULL);
    assert(strstr(settings, "desktop_shell") == NULL);
    assert(strstr(settings, "enable_clipboard = 1") != NULL);
    assert(strstr(settings, "enable_xdg_autostart") != NULL);
    assert(strstr(settings, "keyboard_layouts") != NULL);
    assert(strstr(settings, "layout_switch_option") != NULL);
    assert(strstr(settings, "workspace_count") != NULL);
    assert(strstr(settings, "enable_alttab") != NULL);
    assert(strstr(settings, "enable_desktop_menu") != NULL);
    assert(strstr(settings, "focus_follows_mouse") != NULL);
    assert(strstr(settings, "new_window_behavior = float") != NULL);
    assert(strstr(settings, "min_window_width = 100") != NULL);
    assert(strstr(settings, "min_window_height = 100") != NULL);
    assert(strstr(settings, "theme_mode = light") != NULL);
    assert(strstr(settings, "theme_backend = gtk3") != NULL);
    assert(strstr(settings, "border_width") == NULL);
    assert(strstr(settings, "focus_border_color") == NULL);
    assert(strstr(settings, "unfocus_border_color") == NULL);
    assert(strstr(settings, "Super+") == NULL);

    const char *shortcuts = config_gen_template(CONFIG_GEN_SHORTCUTS);
    assert(strstr(shortcuts, "Super+MLEFT = move_window") != NULL);
    assert(strstr(shortcuts, "Super+MRIGHT = resize_window") != NULL);
    assert(strstr(shortcuts, "focus_west") != NULL);
    assert(strstr(shortcuts, "focus_east") != NULL);
    assert(strstr(shortcuts, "focus_north") != NULL);
    assert(strstr(shortcuts, "focus_south") != NULL);
    assert(strstr(shortcuts, "swap_west") != NULL);
    assert(strstr(shortcuts, "swap_east") != NULL);
    assert(strstr(shortcuts, "swap_north") != NULL);
    assert(strstr(shortcuts, "swap_south") != NULL);
    assert(strstr(shortcuts, "rotate_cw") != NULL);
    assert(strstr(shortcuts, "rotate_ccw") != NULL);
    assert(strstr(shortcuts, "flip_horizontal") != NULL);
    assert(strstr(shortcuts, "flip_vertical") != NULL);
    assert(strstr(shortcuts, "balance") != NULL);
    assert(strstr(shortcuts, "equalize") != NULL);

    const char *sec_apps = strstr(shortcuts, "# --- Essential Apps ---");
    const char *sec_media = strstr(shortcuts, "# --- Screenshot & Audio ---");
    assert(sec_apps != NULL && sec_media != NULL && sec_apps < sec_media);
    const char *s_term = strstr(shortcuts, "Super+Return = exec wezterm start --always-new-process || alacritty || xterm");
    const char *s_browser = strstr(shortcuts, "Super+b = exec x-www-browser || firefox || google-chrome");
    assert(s_term != NULL && s_term > sec_apps && s_term < sec_media);
    assert(s_browser != NULL && s_browser > sec_apps && s_browser < sec_media);
    assert(strstr(shortcuts, "Super+e = exec thunar || pcmanfm || nautilus || xdg-open \"$HOME\"") != NULL);
    assert(strstr(shortcuts, "Super+d = launcher") != NULL);
    assert(strstr(shortcuts, "Super+v = exec if command -v copyq >/dev/null 2>&1; then exec copyq toggle; elif command -v xfce4-popup-clipman >/dev/null 2>&1; then exec xfce4-popup-clipman; fi") != NULL);
    assert(strstr(shortcuts, "Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r -c; elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi") != NULL);
    assert(strstr(shortcuts, "Shift+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -f -c; elif command -v flameshot >/dev/null 2>&1; then exec flameshot full -c; fi") != NULL);
    assert(strstr(shortcuts, "Alt+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -w -c; fi") != NULL);
    assert(strstr(shortcuts, "Super+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r; elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi") != NULL);
    assert(strstr(shortcuts, "XF86AudioRaiseVolume =") != NULL);
    assert(strstr(shortcuts, "XF86AudioLowerVolume =") != NULL);
    assert(strstr(shortcuts, "XF86AudioMute =") != NULL);

    const char *rules = config_gen_template(CONFIG_GEN_RULES);
    assert(strstr(rules, "# class:Xfce4-appfinder =") != NULL);
    assert(strstr(rules, "# class:Xfce4-screenshooter =") != NULL);
    assert(strstr(rules, "# class:copyq =") != NULL);

    const char *b4u = config_gen_template(CONFIG_GEN_B4U);
    assert(strstr(b4u, "enabled_border = 0") != NULL);
    assert(strstr(b4u, "width = 1") != NULL);
    assert(strstr(b4u, "focus_color = #4a4a4a") != NULL);
    assert(strstr(b4u, "unfocus_color = #b8b8b8") != NULL);
    assert(strstr(b4u, "windowdeco = 0\n# 0 is no 1 windows like on right side 2 is mac left") != NULL);
    assert(strstr(b4u, "resize_border = 0") != NULL);
}

static void test_repo_configs_match_generator(void) {
    struct {
        const char *path;
        ConfigGenTarget target;
    } pairs[3] = {
        { "config/muzuwm.conf", CONFIG_GEN_SETTINGS },
        { "config/shortcuts.conf", CONFIG_GEN_SHORTCUTS },
        { "config/b4u.conf", CONFIG_GEN_B4U }
    };

    for (int i = 0; i < 3; i++) {
        size_t len = 0;
        char *content = read_file_all(pairs[i].path, &len);
        const char *tmpl = config_gen_template(pairs[i].target);
        assert(tmpl != NULL);
        assert(len == strlen(tmpl));
        assert(memcmp(content, tmpl, len) == 0);
        free(content);
    }
}

int main(void) {
    test_config_gen_safe_and_force();
    test_config_gen_targets();
    test_config_gen_templates_clean();
    test_repo_configs_match_generator();
    printf("All config_gen tests passed!\n");
    return 0;
}
