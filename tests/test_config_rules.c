// this for MUZU made in 2026-10-21 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "config_rules.h"

int main(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_rules_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);
    const char *orig_home = getenv("HOME");
    const char *orig_xdg = getenv("XDG_CONFIG_HOME");
    setenv("HOME", tmp_dir, 1);
    unsetenv("XDG_CONFIG_HOME");
    setenv("MUZUWM_SYSTEM_CONFIG", "", 1);

    // 1. Ensure default config files are created
    config_rules_ensure_files();

    char sc_path[512];
    snprintf(sc_path, sizeof(sc_path), "%s/.config/muzuwm/shortcuts.conf", tmp_dir);

    assert(access(sc_path, R_OK) == 0);

    // Settings app values: absent settings use a safe single master default.
    char value[64];
    assert(config_get_setting("__muzu_test_absent_key__", value, sizeof(value)) == 0);
    assert(config_is_alttab_enabled() == 1);
    char settings_path[512];
    snprintf(settings_path, sizeof(settings_path), "%s/.config/muzuwm/settings.conf", tmp_dir);
    FILE *f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "keyboard_layouts=us,th\nenable_alttab=0\n");
    fclose(f);
    assert(config_get_setting("keyboard_layouts", value, sizeof(value)) == 1);
    assert(strcmp(value, "us,th") == 0);
    assert(config_is_alttab_enabled() == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "enable_alttab=off\n");
    fclose(f);
    assert(config_is_alttab_enabled() == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "enable_alttab=1\n");
    fclose(f);
    assert(config_is_alttab_enabled() == 1);

    // Keyboard global layout settings & XKB switch option normalization
    char kbd_buf[64];
    config_get_keyboard_layouts(kbd_buf, sizeof(kbd_buf));
    assert(strcmp(kbd_buf, "us,th") == 0);
    config_get_layout_switch_option(kbd_buf, sizeof(kbd_buf));
    assert(strcmp(kbd_buf, "grp:win_space_toggle") == 0);

    assert(config_normalize_layout_switch_option("super_space", kbd_buf, sizeof(kbd_buf)) == 1);
    assert(strcmp(kbd_buf, "grp:win_space_toggle") == 0);
    assert(config_normalize_layout_switch_option("alt_shift", kbd_buf, sizeof(kbd_buf)) == 1);
    assert(strcmp(kbd_buf, "grp:alt_shift_toggle") == 0);
    assert(config_normalize_layout_switch_option("none", kbd_buf, sizeof(kbd_buf)) == 1);
    assert(kbd_buf[0] == '\0');
    assert(config_normalize_layout_switch_option("us; rm -rf /", kbd_buf, sizeof(kbd_buf)) == 0);
    assert(strcmp(kbd_buf, "grp:win_space_toggle") == 0);

    // Fallback to muzuwm.conf when key is absent in settings.conf
    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "master_count=1\n");
    fclose(f);
    char muzuwm_conf_path[512];
    snprintf(muzuwm_conf_path, sizeof(muzuwm_conf_path), "%s/.config/muzuwm/muzuwm.conf", tmp_dir);
    f = fopen(muzuwm_conf_path, "w");
    assert(f != NULL);
    fprintf(f, "enable_alttab = false\n");
    fclose(f);
    assert(config_is_alttab_enabled() == 0);

    // 2. Default shortcuts
    ShortcutConfig sc = {0};
    shortcuts_load(&sc);
    assert(sc.count >= 7);

    const ShortcutBinding *b_left = shortcuts_match_event(&sc, Mod4Mask, XK_Left);
    assert(b_left && b_left->type == SHORTCUT_ACT_TILE_LEFT);

    // Must match when NumLock (Mod2Mask) or CapsLock (LockMask) is active
    const ShortcutBinding *b_right = shortcuts_match_event(&sc, Mod4Mask | Mod2Mask | LockMask, XK_Right);
    assert(b_right && b_right->type == SHORTCUT_ACT_TILE_RIGHT);

    const ShortcutBinding *b_up = shortcuts_match_event(&sc, Mod4Mask, XK_Up);
    assert(b_up && b_up->type == SHORTCUT_ACT_MAXIMIZE);

    const ShortcutBinding *b_down = shortcuts_match_event(&sc, Mod4Mask, XK_Down);
    assert(b_down && b_down->type == SHORTCUT_ACT_FLOAT);

    const ShortcutBinding *b_term = shortcuts_match_event(&sc, Mod4Mask, XK_Return);
    assert(b_term && b_term->type == SHORTCUT_ACT_EXEC);
    assert(strstr(b_term->exec_cmd, "wezterm") != NULL);

    const MouseBinding *mb_def_left = shortcuts_match_mouse(&sc, Mod4Mask, Button1);
    assert(mb_def_left && mb_def_left->type == SHORTCUT_ACT_MOVE_WINDOW);
    const MouseBinding *mb_def_right = shortcuts_match_mouse(&sc, Mod4Mask, Button3);
    assert(mb_def_right && mb_def_right->type == SHORTCUT_ACT_RESIZE_WINDOW);

    const ShortcutBinding *b_browser = shortcuts_match_event(&sc, Mod4Mask, XK_b);
    assert(b_browser && b_browser->type == SHORTCUT_ACT_EXEC);
    assert(strstr(b_browser->exec_cmd, "chrome") != NULL);

    const ShortcutBinding *b_x = shortcuts_match_event(&sc, Mod4Mask, XK_x);
    assert(b_x && b_x->type == SHORTCUT_ACT_CLOSE);

    const ShortcutBinding *b_m = shortcuts_match_event(&sc, Mod4Mask, XK_m);
    assert(b_m && b_m->type == SHORTCUT_ACT_MAXIMIZE);

    const ShortcutBinding *b_z = shortcuts_match_event(&sc, Mod4Mask, XK_z);
    assert(b_z && b_z->type == SHORTCUT_ACT_MINIMIZE);

    // Super+space is bound to layout_next by default (editable in shortcuts.conf)
    const ShortcutBinding *b_space = shortcuts_match_event(&sc, Mod4Mask, XK_space);
    assert(b_space && b_space->type == SHORTCUT_ACT_LAYOUT_NEXT);

    // Unbound combination matches nothing
    assert(shortcuts_match_event(&sc, Mod4Mask | ShiftMask, XK_Left) == NULL);

    // 4. Malformed / empty lines in shortcuts.conf, plus override, unbind (none), and new binding
    f = fopen(sc_path, "w");
    assert(f != NULL);
    fprintf(f, "=tile_left\nSuper+Up=\n=\n   =   \nCtrl+Alt+t = exec wezterm\nSuper+q = close_window\nSuper+Return = exec xterm\nSuper+f = fullscreen\nSuper+d = launcher\nSuper+b = none\n");
    fclose(f);

    shortcuts_load_file(&sc, sc_path);
    const ShortcutBinding *b_custom = shortcuts_match_event(&sc, ControlMask | Mod1Mask, XK_t);
    assert(b_custom && b_custom->type == SHORTCUT_ACT_EXEC);
    assert(strcmp(b_custom->exec_cmd, "wezterm") == 0);

    const ShortcutBinding *b_close = shortcuts_match_event(&sc, Mod4Mask, XK_q);
    assert(b_close && b_close->type == SHORTCUT_ACT_CLOSE);

    // Override replaces in place; empty action line leaves default Super+Up intact; fullscreen != maximize; launcher parses; none unbinds Super+b
    const ShortcutBinding *b_over = shortcuts_match_event(&sc, Mod4Mask, XK_Return);
    assert(b_over && strcmp(b_over->exec_cmd, "xterm") == 0);
    b_up = shortcuts_match_event(&sc, Mod4Mask, XK_Up);
    assert(b_up && b_up->type == SHORTCUT_ACT_MAXIMIZE);
    const ShortcutBinding *b_fs = shortcuts_match_event(&sc, Mod4Mask, XK_f);
    assert(b_fs && b_fs->type == SHORTCUT_ACT_FULLSCREEN);
    const ShortcutBinding *b_launch = shortcuts_match_event(&sc, Mod4Mask, XK_d);
    assert(b_launch && b_launch->type == SHORTCUT_ACT_LAUNCHER);
    b_browser = shortcuts_match_event(&sc, Mod4Mask, XK_b);
    assert(b_browser && b_browser->type == SHORTCUT_ACT_NONE);

    // 5. Workspace count setting & clamping [1, 10]
    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "master_count=1\n");
    fclose(f);
    assert(config_get_workspace_count() == 4);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "workspace_count=6\n");
    fclose(f);
    assert(config_get_workspace_count() == 6);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "workspace_count=0\n");
    fclose(f);
    assert(config_get_workspace_count() == 1);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "workspace_count=99\n");
    fclose(f);
    assert(config_get_workspace_count() == 10);

    // 6. Workspace switch/move/next/prev shortcuts
    f = fopen(sc_path, "w");
    assert(f != NULL);
    fprintf(f, "Super+Ctrl+2 = workspace_2\nSuper+Shift+3 = move_workspace_3\nSuper+Page_Up = workspace_prev\nSuper+Page_Down = workspace_next\n");
    fclose(f);
    shortcuts_load_file(&sc, sc_path);

    const ShortcutBinding *b_ws2 = shortcuts_match_event(&sc, Mod4Mask | ControlMask, XK_2);
    assert(b_ws2 && b_ws2->type == SHORTCUT_ACT_WS_SWITCH && b_ws2->target_ws == 1);
    const ShortcutBinding *b_mws3 = shortcuts_match_event(&sc, Mod4Mask | ShiftMask, XK_3);
    assert(b_mws3 && b_mws3->type == SHORTCUT_ACT_WS_MOVE && b_mws3->target_ws == 2);
    const ShortcutBinding *b_wsp = shortcuts_match_event(&sc, Mod4Mask, XK_Page_Up);
    assert(b_wsp && b_wsp->type == SHORTCUT_ACT_WS_PREV);
    const ShortcutBinding *b_wsn = shortcuts_match_event(&sc, Mod4Mask, XK_Page_Down);
    assert(b_wsn && b_wsn->type == SHORTCUT_ACT_WS_NEXT);

    // 7. Overlong config/shortcut lines (> 512 bytes) must not split tail into fake entries
    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "# ");
    for (int i = 0; i < 509; i++) fputc('a', f);
    fprintf(f, "workspace_count=9\nenable_alttab=0\n");
    fclose(f);
    assert(config_get_workspace_count() == 4);
    assert(config_is_alttab_enabled() == 0);

    f = fopen(sc_path, "w");
    assert(f != NULL);
    fprintf(f, "# ");
    for (int i = 0; i < 509; i++) fputc('b', f);
    fprintf(f, "Super+q = none\n");
    fclose(f);
    shortcuts_load_file(&sc, sc_path);
    assert(shortcuts_match_event(&sc, Mod4Mask, XK_q)->type == SHORTCUT_ACT_CLOSE);

    // 8. Focus, desktop menu, min window dims, hex color parser, and theme settings
    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "master_count=1\n");
    fclose(f);
    assert(config_is_focus_follows_mouse_enabled() == 1);
    assert(config_is_desktop_menu_enabled() == 1);

    char theme_buf[32];
    config_get_theme_mode(theme_buf, sizeof(theme_buf));
    assert(strcmp(theme_buf, "light") == 0);

    unsigned short r16 = 0, g16 = 0, b16 = 0;
    assert(config_parse_hex_color("#4a4a4a", &r16, &g16, &b16) == 1);
    assert(r16 == 0x4a4a && g16 == 0x4a4a && b16 == 0x4a4a);
    assert(config_parse_hex_color("ff5500", &r16, &g16, &b16) == 1);
    assert(r16 == 0xffff && g16 == 0x5555 && b16 == 0x0000);
    assert(config_parse_hex_color("#123", &r16, &g16, &b16) == 0);
    assert(config_parse_hex_color("#zzzzzz", &r16, &g16, &b16) == 0);
    assert(config_parse_hex_color("", &r16, &g16, &b16) == 0);
    assert(config_parse_hex_color(NULL, &r16, &g16, &b16) == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "focus_follows_mouse=0\nenable_desktop_menu=off\ntheme_mode=dark\ntheme_backend=cairo\n");
    fclose(f);
    assert(config_is_focus_follows_mouse_enabled() == 0);
    assert(config_is_desktop_menu_enabled() == 0);
    config_get_theme_mode(theme_buf, sizeof(theme_buf));
    assert(strcmp(theme_buf, "dark") == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "theme_mode=AUTO\nenable_ssd=0\n");
    fclose(f);
    config_get_theme_mode(theme_buf, sizeof(theme_buf));
    assert(strcmp(theme_buf, "light") == 0);
    assert(config_is_ssd_enabled() == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "theme_mode=midnight\nmin_window_width=250\nmin_window_height=180\n");
    fclose(f);
    config_get_theme_mode(theme_buf, sizeof(theme_buf));
    assert(strcmp(theme_buf, "light") == 0);
    assert(config_is_ssd_enabled() == 1);
    assert(config_get_min_window_width() == 250);
    assert(config_get_min_window_height() == 180);

    // ob_theme and title_layout defaults, round-trip, and traversal guard
    char ob_buf[128];
    char lay_buf[32];
    config_get_ob_theme(ob_buf, sizeof(ob_buf));
    assert(strcmp(ob_buf, "Clearlooks-3.4") == 0);
    config_get_title_layout(lay_buf, sizeof(lay_buf));
    assert(strcmp(lay_buf, "NLIMC") == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "ob_theme=Onyx\ntitle_layout=CIML\n");
    fclose(f);
    config_get_ob_theme(ob_buf, sizeof(ob_buf));
    assert(strcmp(ob_buf, "Onyx") == 0);
    config_get_title_layout(lay_buf, sizeof(lay_buf));
    assert(strcmp(lay_buf, "CIML") == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "ob_theme=../../etc/passwd\ntitle_layout=   \n");
    fclose(f);
    config_get_ob_theme(ob_buf, sizeof(ob_buf));
    assert(strcmp(ob_buf, "Clearlooks-3.4") == 0);
    config_get_title_layout(lay_buf, sizeof(lay_buf));
    assert(strcmp(lay_buf, "NLIMC") == 0);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "min_window_width=-10\nmin_window_height=invalid\n");
    fclose(f);
    assert(config_get_min_window_width() == 1);
    assert(config_get_min_window_height() == 100);

    // Verify default logout shortcut (Super+Shift+e) and logout/exit/quit aliases
    ShortcutConfig lsc;
    shortcuts_init_defaults(&lsc);
    const ShortcutBinding *lb = shortcuts_match_event(&lsc, Mod4Mask | ShiftMask, XK_e);
    assert(lb != NULL && lb->type == SHORTCUT_ACT_LOGOUT);
    char sc_logout_path[512];
    snprintf(sc_logout_path, sizeof(sc_logout_path), "%s/shortcuts_logout.conf", tmp_dir);
    f = fopen(sc_logout_path, "w");
    assert(f != NULL);
    fprintf(f, "Super+Shift+q = exit\nCtrl+Alt+BackSpace = quit\nSuper+Shift+e = logout\n");
    fclose(f);
    shortcuts_load_file(&lsc, sc_logout_path);
    lb = shortcuts_match_event(&lsc, Mod4Mask | ShiftMask, XK_q);
    assert(lb != NULL && lb->type == SHORTCUT_ACT_LOGOUT);
    lb = shortcuts_match_event(&lsc, ControlMask | Mod1Mask, XK_BackSpace);
    assert(lb != NULL && lb->type == SHORTCUT_ACT_LOGOUT);
    lb = shortcuts_match_event(&lsc, Mod4Mask | ShiftMask, XK_e);
    assert(lb != NULL && lb->type == SHORTCUT_ACT_LOGOUT);

    // Multi-monitor focus/move defaults and config parsing
    ShortcutConfig msc;
    shortcuts_init_defaults(&msc);
    const ShortcutBinding *mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask, XK_Right);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_FOCUS_NEXT);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask, XK_Left);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_FOCUS_PREV);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask | ShiftMask, XK_Right);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_MOVE_NEXT);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask | ShiftMask, XK_Left);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_MOVE_PREV);

    char sc_mon_path[512];
    snprintf(sc_mon_path, sizeof(sc_mon_path), "%s/shortcuts_mon.conf", tmp_dir);
    f = fopen(sc_mon_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Super+Alt+Right = monitor_focus_next\n"
            "Super+Alt+Left = monitor_focus_prev\n"
            "Super+Alt+Shift+Right = monitor_move_next\n"
            "Super+Alt+Shift+Left = monitor_move_prev\n");
    fclose(f);
    memset(&msc, 0, sizeof(msc));
    shortcuts_load_file(&msc, sc_mon_path);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask, XK_Right);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_FOCUS_NEXT);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask, XK_Left);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_FOCUS_PREV);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask | ShiftMask, XK_Right);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_MOVE_NEXT);
    mb = shortcuts_match_event(&msc, Mod4Mask | Mod1Mask | ShiftMask, XK_Left);
    assert(mb != NULL && mb->type == SHORTCUT_ACT_MON_MOVE_PREV);

    // 9. Window rules (rules.conf): default file creation, malformed lines, matching, and merging
    char rules_path[512];
    snprintf(rules_path, sizeof(rules_path), "%s/.config/muzuwm/rules.conf", tmp_dir);
    assert(access(rules_path, R_OK) == 0);

    WindowRuleList wr_list;
    config_rules_load_window_rules(&wr_list);
    assert(wr_list.count == 0);

    f = fopen(rules_path, "w");
    assert(f != NULL);
    fprintf(f,
            "# Comment line\n"
            "\n"
            "   \n"
            "missing_equals_sign\n"
            "missing_colon = mode=float\n"
            "class: = mode=float\n"
            "invalid_type:Foo = mode=float\n"
            "class:BadWsZero = workspace=0\n"
            "class:BadWsNeg = workspace=-1\n"
            "class:BadWsAlpha = workspace=abc\n"
            "class:BadSizeZero = size=0x500\n"
            "class:BadSizeZeroH = size=500x0\n"
            "class:BadSizeNeg = size=-100x200\n"
            "class:BadSizeFmt = size=500\n"
            "class:BadSizeTrail = size=500x400x300\n"
            "class:UnknownOnly = bogus_key=1, mode=bogus, layer=top, sticky=maybe, border=2\n"
            "class:Gimp = workspace=2, mode=float, center=1, size=720x520\n"
            "class:gimp = size=900x540, sticky=1\n"
            "instance:scratchterm = mode=float, layer=above, border=0, focus=0\n"
            "title:Picture-in-Picture = mode=float, sticky=1, layer=below, fullscreen=1\n"
            "class:TileMe = workspace=1, mode=tile, layer=normal, border=1, fullscreen=0, center=0, focus=1\n");
    fclose(f);

    config_rules_load_window_rules(&wr_list);
    assert(wr_list.count == 5);

    // Non-matching client returns 0
    WindowRule merged;
    assert(config_rules_match_client(&wr_list, "Firefox", "Navigator", "Mozilla Firefox", &merged) == 0);

    // Case-insensitive class match + top-to-bottom merge overriding only repeated fields
    int matched = config_rules_match_client(&wr_list, "GIMP", "gimp-bin", "GNU Image Manipulation Program", &merged);
    assert(matched == 2);
    assert(merged.has_workspace && merged.workspace == 1); /* workspace=2 -> 0-based 1 */
    assert(merged.has_mode && merged.mode == CLIENT_FLOATING);
    assert(merged.has_center && merged.center == 1);
    assert(merged.has_sticky && merged.sticky == 1);
    assert(merged.has_size && merged.width == 900 && merged.height == 540);
    assert(!merged.has_layer);
    assert(!merged.has_border);
    assert(!merged.has_fullscreen);
    assert(!merged.has_focus);

    // Case-insensitive instance match
    matched = config_rules_match_client(&wr_list, "WezTerm", "ScratchTerm", "Shell", &merged);
    assert(matched == 1);
    assert(merged.has_mode && merged.mode == CLIENT_FLOATING);
    assert(merged.has_layer && merged.layer == 1);
    assert(merged.has_border && merged.border == 0);
    assert(merged.has_focus && merged.focus == 0);

    // Case-insensitive title match
    matched = config_rules_match_client(&wr_list, "Google-chrome", "google-chrome", "picture-in-picture", &merged);
    assert(matched == 1);
    assert(merged.has_mode && merged.mode == CLIENT_FLOATING);
    assert(merged.has_sticky && merged.sticky == 1);
    assert(merged.has_layer && merged.layer == -1);
    assert(merged.has_fullscreen && merged.fullscreen == 1);

    // Tile mode + normal layer + explicit 0/1 flags
    matched = config_rules_match_client(&wr_list, "tileme", NULL, NULL, &merged);
    assert(matched == 1);
    assert(merged.has_workspace && merged.workspace == 0);
    assert(merged.has_mode && merged.mode == CLIENT_TILED);
    assert(merged.has_layer && merged.layer == 0);
    assert(merged.has_border && merged.border == 1);
    assert(merged.has_fullscreen && merged.fullscreen == 0);
    assert(merged.has_center && merged.center == 0);
    assert(merged.has_focus && merged.focus == 1);

    // Direct file load helper + capacity/overlong line safety
    char custom_rules_path[512];
    snprintf(custom_rules_path, sizeof(custom_rules_path), "%s/custom_rules.conf", tmp_dir);
    f = fopen(custom_rules_path, "w");
    assert(f != NULL);
    fprintf(f, "# ");
    for (int i = 0; i < 515; i++) fputc('x', f);
    fprintf(f, "class:OverlongTail = mode=float\n");
    for (int i = 0; i < MAX_WINDOW_RULES + 5; i++) {
        fprintf(f, "class:App%d = workspace=%d\n", i, (i % 10) + 1);
    }
    fclose(f);
    config_rules_load_window_rules_file(&wr_list, custom_rules_path);
    assert(wr_list.count == MAX_WINDOW_RULES);
    assert(config_rules_match_client(&wr_list, "OverlongTail", NULL, NULL, &merged) == 0);

    // Missing file resets count to 0; short final line without trailing newline still parses; mixed valid+invalid kvs keep valid kvs
    config_rules_load_window_rules_file(&wr_list, "/nonexistent/muzuwm/rules.conf");
    assert(wr_list.count == 0);
    assert(config_rules_match_client(NULL, "App0", NULL, NULL, &merged) == 0);

    f = fopen(custom_rules_path, "w");
    assert(f != NULL);
    fprintf(f, "CLASS:NoNewline = workspace=3, bogus=1, size=0x100, mode=float");
    fclose(f);
    config_rules_load_window_rules_file(&wr_list, custom_rules_path);
    assert(wr_list.count == 1);
    assert(config_rules_match_client(&wr_list, "nonewline", NULL, NULL, &merged) == 1);
    assert(merged.has_workspace && merged.workspace == 2);
    assert(merged.has_mode && merged.mode == CLIENT_FLOATING);
    assert(!merged.has_size);

    // 10. new_window_behavior setting (default float, tile, invalid fallback)
    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "master_count=1\n");
    fclose(f);
    assert(config_get_new_window_behavior() == CLIENT_FLOATING);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "new_window_behavior = tile\n");
    fclose(f);
    assert(config_get_new_window_behavior() == CLIENT_TILED);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "new_window_behavior = TILE\n");
    fclose(f);
    assert(config_get_new_window_behavior() == CLIENT_TILED);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "new_window_behavior = float\n");
    fclose(f);
    assert(config_get_new_window_behavior() == CLIENT_FLOATING);

    f = fopen(settings_path, "w");
    assert(f != NULL);
    fprintf(f, "new_window_behavior = bogus\n");
    fclose(f);
    assert(config_get_new_window_behavior() == CLIENT_FLOATING);

    // 11. Removed tiling-mode/free-move/snap actions are omitted from defaults and rejected on load
    ShortcutConfig tsc;
    shortcuts_init_defaults(&tsc);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_F1) == NULL);
    assert(shortcuts_match_event(&tsc, ControlMask, XK_Left) == NULL);
    assert(shortcuts_match_event(&tsc, ControlMask, XK_Right) == NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_Left) == NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_Right) == NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_Up) == NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_Down) == NULL);

    char sc_removed_path[512];
    snprintf(sc_removed_path, sizeof(sc_removed_path), "%s/shortcuts_removed.conf", tmp_dir);
    f = fopen(sc_removed_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Super+F1 = toggle_tiling_mode\n"
            "Ctrl+Left = tiling_snap_left\n"
            "Ctrl+Right = tiling_snap_right\n"
            "Super+Ctrl+Left = free_move_left\n"
            "Super+Ctrl+Right = free_move_right\n"
            "Super+Ctrl+Up = free_move_up\n"
            "Super+Ctrl+Down = free_move_down\n");
    fclose(f);
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_removed_path);
    assert(tsc.count == 0);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_F1) == NULL);
    assert(shortcuts_match_event(&tsc, ControlMask, XK_Left) == NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_Left) == NULL);

    // 12. Data-driven defaults for alttab, layout switch, and window slots
    shortcuts_init_defaults(&tsc);
    const ShortcutBinding *tb = shortcuts_match_event(&tsc, Mod1Mask, XK_Tab);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_ALTTAB_NEXT);
    tb = shortcuts_match_event(&tsc, Mod1Mask, XK_grave);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_ALTTAB_SAME_APP);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_space);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_LAYOUT_NEXT);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_1);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SLOT_RECALL && tb->target_ws == 1);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_0);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SLOT_RECALL && tb->target_ws == 10);

    // Custom remapping and bspwm actions via shortcuts.conf
    char sc_custom_path[512];
    snprintf(sc_custom_path, sizeof(sc_custom_path), "%s/shortcuts_custom.conf", tmp_dir);
    f = fopen(sc_custom_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Super+Tab = alttab_next\n"
            "Alt+Shift+space = layout_next\n"
            "Alt+1 = slot_1\n"
            "Super+v = exec copyq toggle\n"
            "Super+h = focus_west\n"
            "Super+l = focus_east\n"
            "Super+k = focus_north\n"
            "Super+j = focus_south\n"
            "Super+Shift+h = swap_west\n"
            "Super+Shift+l = swap_east\n"
            "Super+Shift+k = swap_north\n"
            "Super+Shift+j = swap_south\n"
            "Super+r = rotate_cw\n"
            "Super+Shift+r = rotate_ccw\n"
            "Super+Ctrl+h = flip_horizontal\n"
            "Super+Ctrl+v = flip_vertical\n"
            "Super+equal = balance\n"
            "Super+Shift+equal = equalize\n");
    fclose(f);
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_custom_path);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_Tab);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_ALTTAB_NEXT);
    tb = shortcuts_match_event(&tsc, Mod1Mask | ShiftMask, XK_space);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_LAYOUT_NEXT);
    tb = shortcuts_match_event(&tsc, Mod1Mask, XK_1);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SLOT_RECALL && tb->target_ws == 1);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_v);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC && strcmp(tb->exec_cmd, "copyq toggle") == 0);

    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_h);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FOCUS_WEST);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_l);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FOCUS_EAST);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_k);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FOCUS_NORTH);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_j);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FOCUS_SOUTH);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_h);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SWAP_WEST);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_l);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SWAP_EAST);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_k);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SWAP_NORTH);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_j);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_SWAP_SOUTH);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_r);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_ROTATE_CW);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_r);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_ROTATE_CCW);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_h);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FLIP_H);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ControlMask, XK_v);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_FLIP_V);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_equal);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_BALANCE);
    tb = shortcuts_match_event(&tsc, Mod4Mask | ShiftMask, XK_equal);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EQUALIZE);

    // 13. Mouse bindings (MLEFT/MRIGHT/MMIDDLE) and legacy file inheritance
    char sc_mouse_path[512];
    snprintf(sc_mouse_path, sizeof(sc_mouse_path), "%s/shortcuts_mouse.conf", tmp_dir);
    f = fopen(sc_mouse_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Super+MLEFT = move_window\n"
            "Alt+MRIGHT = resize_window\n"
            "Ctrl+MMIDDLE = exec xterm\n");
    fclose(f);
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_mouse_path);
    assert(tsc.mouse_count == 3);

    const MouseBinding *mb_m1 = shortcuts_match_mouse(&tsc, Mod4Mask, Button1);
    assert(mb_m1 && mb_m1->type == SHORTCUT_ACT_MOVE_WINDOW);
    mb_m1 = shortcuts_match_mouse(&tsc, Mod4Mask | Mod2Mask | LockMask, Button1);
    assert(mb_m1 && mb_m1->type == SHORTCUT_ACT_MOVE_WINDOW);

    const MouseBinding *mb_m3 = shortcuts_match_mouse(&tsc, Mod1Mask, Button3);
    assert(mb_m3 && mb_m3->type == SHORTCUT_ACT_RESIZE_WINDOW);

    const MouseBinding *mb_m2 = shortcuts_match_mouse(&tsc, ControlMask, Button2);
    assert(mb_m2 && mb_m2->type == SHORTCUT_ACT_EXEC && strcmp(mb_m2->exec_cmd, "xterm") == 0);
    assert(shortcuts_match_mouse(&tsc, Mod4Mask, Button2) == NULL);

    // test_legacy_shortcuts_inherit_mouse_defaults: legacy file without mouse lines preserves defaults
    char sc_legacy_path[512];
    snprintf(sc_legacy_path, sizeof(sc_legacy_path), "%s/shortcuts_legacy.conf", tmp_dir);
    f = fopen(sc_legacy_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Super+Return = exec xterm\n"
            "Super+q = close_window\n");
    fclose(f);

    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_legacy_path);
    mb_m1 = shortcuts_match_mouse(&tsc, Mod4Mask, Button1);
    assert(mb_m1 && mb_m1->type == SHORTCUT_ACT_MOVE_WINDOW);
    mb_m3 = shortcuts_match_mouse(&tsc, Mod4Mask, Button3);
    assert(mb_m3 && mb_m3->type == SHORTCUT_ACT_RESIZE_WINDOW);

    shortcuts_init_defaults(&tsc);
    shortcuts_load_file(&tsc, sc_legacy_path);
    mb_m1 = shortcuts_match_mouse(&tsc, Mod4Mask, Button1);
    assert(mb_m1 && mb_m1->type == SHORTCUT_ACT_MOVE_WINDOW);
    mb_m3 = shortcuts_match_mouse(&tsc, Mod4Mask, Button3);
    assert(mb_m3 && mb_m3->type == SHORTCUT_ACT_RESIZE_WINDOW);

    // 14. Long exec command (158 bytes) and Print / XF86Audio* keysyms parse cleanly
    const char *shot_cmd =
        "if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r -c; "
        "elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi";
    char sc_media_path[512];
    snprintf(sc_media_path, sizeof(sc_media_path), "%s/shortcuts_media.conf", tmp_dir);
    f = fopen(sc_media_path, "w");
    assert(f != NULL);
    fprintf(f,
            "Print = exec %s\n"
            "Shift+Print = exec xfce4-screenshooter -f -c\n"
            "Alt+Print = exec xfce4-screenshooter -w -c\n"
            "Super+Print = exec xfce4-screenshooter -r\n"
            "XF86AudioRaiseVolume = exec wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 5%%+\n"
            "XF86AudioLowerVolume = exec wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%%-\n"
            "XF86AudioMute = exec wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle\n",
            shot_cmd);
    fclose(f);
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_media_path);
    tb = shortcuts_match_event(&tsc, 0, XK_Print);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC && strcmp(tb->exec_cmd, shot_cmd) == 0);
    assert(shortcuts_match_event(&tsc, ShiftMask, XK_Print) != NULL);
    assert(shortcuts_match_event(&tsc, Mod1Mask, XK_Print) != NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_Print) != NULL);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioRaiseVolume")) != NULL);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioLowerVolume")) != NULL);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioMute")) != NULL);

    // Verify repo config/shortcuts.conf parses all essential app, screenshot, and audio bindings
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, "config/shortcuts.conf");
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_Return) != NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_b) != NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_e) != NULL);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_d) != NULL);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_v);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC &&
           strcmp(tb->exec_cmd,
                  "if command -v copyq >/dev/null 2>&1; then exec copyq toggle; "
                  "elif command -v xfce4-popup-clipman >/dev/null 2>&1; then exec xfce4-popup-clipman; fi") == 0);
    tb = shortcuts_match_event(&tsc, 0, XK_Print);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC && strcmp(tb->exec_cmd, shot_cmd) == 0);
    tb = shortcuts_match_event(&tsc, ShiftMask, XK_Print);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC &&
           strcmp(tb->exec_cmd,
                  "if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -f -c; "
                  "elif command -v flameshot >/dev/null 2>&1; then exec flameshot full -c; fi") == 0);
    tb = shortcuts_match_event(&tsc, Mod1Mask, XK_Print);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC &&
           strcmp(tb->exec_cmd,
                  "if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -w -c; fi") == 0);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_Print);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC &&
           strcmp(tb->exec_cmd,
                  "if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r; "
                  "elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi") == 0);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioRaiseVolume")) != NULL);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioLowerVolume")) != NULL);
    assert(shortcuts_match_event(&tsc, 0, XStringToKeysym("XF86AudioMute")) != NULL);

    // Exact boundary: MAX_EXEC_CMD - 1 (255 bytes) accepted, MAX_EXEC_CMD (256 bytes) rejected
    char sc_overlong_path[512];
    snprintf(sc_overlong_path, sizeof(sc_overlong_path), "%s/shortcuts_overlong.conf", tmp_dir);
    f = fopen(sc_overlong_path, "w");
    assert(f != NULL);
    fprintf(f, "Super+u = exec ");
    for (int i = 0; i < MAX_EXEC_CMD - 1; i++) fputc('b', f);
    fprintf(f, "\nSuper+y = exec ");
    for (int i = 0; i < MAX_EXEC_CMD; i++) fputc('a', f);
    fputc('\n', f);
    fclose(f);
    memset(&tsc, 0, sizeof(tsc));
    shortcuts_load_file(&tsc, sc_overlong_path);
    tb = shortcuts_match_event(&tsc, Mod4Mask, XK_u);
    assert(tb != NULL && tb->type == SHORTCUT_ACT_EXEC && strlen(tb->exec_cmd) == MAX_EXEC_CMD - 1);
    assert(shortcuts_match_event(&tsc, Mod4Mask, XK_y) == NULL);

    // 15. Shared shortcuts_parse_action_name() helper
    ShortcutActionType act_type = SHORTCUT_ACT_NONE;
    int act_ws = -1;
    char act_cmd[MAX_EXEC_CMD];

    assert(shortcuts_parse_action_name("tile_left", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 1);
    assert(act_type == SHORTCUT_ACT_TILE_LEFT && act_cmd[0] == '\0');

    assert(shortcuts_parse_action_name("  workspace_3\t", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 1);
    assert(act_type == SHORTCUT_ACT_WS_SWITCH && act_ws == 2 && act_cmd[0] == '\0');

    assert(shortcuts_parse_action_name("move_workspace_4", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 1);
    assert(act_type == SHORTCUT_ACT_WS_MOVE && act_ws == 3 && act_cmd[0] == '\0');

    char mutable_exec[] = "  exec xterm  ";
    assert(shortcuts_parse_action_name(mutable_exec, &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 1);
    assert(act_type == SHORTCUT_ACT_EXEC && strcmp(act_cmd, "xterm") == 0);
    assert(strcmp(mutable_exec, "  exec xterm  ") == 0);

    /* Invalid / boundary inputs return 0 */
    assert(shortcuts_parse_action_name("workspace_0", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("workspace_11", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("nonexistent", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name(NULL, &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("   \t\n ", &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("tile_left", NULL, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name("tile_left", &act_type, NULL, act_cmd, sizeof(act_cmd)) == 0);

    /* Caller may pass NULL/0 for cmd when exec command string is not needed */
    assert(shortcuts_parse_action_name("tile_right", &act_type, &act_ws, NULL, 0) == 1);
    assert(act_type == SHORTCUT_ACT_TILE_RIGHT);
    assert(shortcuts_parse_action_name("exec xterm", &act_type, &act_ws, NULL, 0) == 1);
    assert(act_type == SHORTCUT_ACT_EXEC);

    /* Overlong action string (> cmd_len + 16 and > 512) rejected */
    char overlong_action[600];
    memset(overlong_action, 'a', sizeof(overlong_action) - 1);
    overlong_action[sizeof(overlong_action) - 1] = '\0';
    assert(shortcuts_parse_action_name(overlong_action, &act_type, &act_ws, act_cmd, sizeof(act_cmd)) == 0);
    assert(shortcuts_parse_action_name(overlong_action, &act_type, &act_ws, NULL, 0) == 0);

    char small_cmd[8];
    assert(shortcuts_parse_action_name("exec too_long_command_for_small_cmd", &act_type, &act_ws, small_cmd, sizeof(small_cmd)) == 0);

    /* Test XDG_CONFIG_HOME resolution helper */
    char cfg_buf[128];
    assert(config_resolve_muzu_dir("/tmp/myxdg", "/home/u", cfg_buf, sizeof(cfg_buf)) == 1);
    assert(strcmp(cfg_buf, "/tmp/myxdg/muzuwm") == 0);
    assert(config_resolve_muzu_dir("relative/bad", "/home/u", cfg_buf, sizeof(cfg_buf)) == 1);
    assert(strcmp(cfg_buf, "/home/u/.config/muzuwm") == 0);
    assert(config_resolve_muzu_dir(NULL, "/home/u", cfg_buf, sizeof(cfg_buf)) == 1);
    assert(strcmp(cfg_buf, "/home/u/.config/muzuwm") == 0);
    assert(config_resolve_muzu_dir(NULL, NULL, cfg_buf, sizeof(cfg_buf)) == 0);
    assert(config_resolve_muzu_dir("/tmp/myxdg", "/home/u", cfg_buf, 5) == 0);

    /* Test role: window rule matching */
    char role_path[512];
    snprintf(role_path, sizeof(role_path), "%s/role_rules.conf", tmp_dir);
    FILE *rf = fopen(role_path, "w");
    assert(rf != NULL);
    fputs("role:Preferences = mode=float, center=1\n", rf);
    fclose(rf);
    WindowRuleList rlist;
    config_rules_load_window_rules_file(&rlist, role_path);
    WindowRule role_matched;
    assert(config_rules_match_client_ex(&rlist, "Firefox", "firefox", "Settings", "Preferences", &role_matched) == 1);
    assert(role_matched.has_mode && role_matched.mode == CLIENT_FLOATING && role_matched.has_center && role_matched.center == 1);
    assert(config_rules_match_client_ex(&rlist, "Firefox", "firefox", "Settings", "browser", &role_matched) == 0);
    assert(config_rules_match_client(&rlist, "Firefox", "firefox", "Settings", &role_matched) == 0);

    /* Test window_gap config setting (default 0, clamp [0, 64]) */
    {
        char gap_cfg[512];
        snprintf(gap_cfg, sizeof(gap_cfg), "%s/.config/muzuwm/settings.conf", tmp_dir);
        unsetenv("XDG_CONFIG_HOME");
        setenv("HOME", tmp_dir, 1);

        FILE *gf = fopen(gap_cfg, "w");
        assert(gf != NULL);
        fputs("workspace_count = 4\n", gf);
        fclose(gf);
        assert(config_get_window_gap() == 0);

        gf = fopen(gap_cfg, "w");
        assert(gf != NULL);
        fputs("window_gap = 12\n", gf);
        fclose(gf);
        assert(config_get_window_gap() == 12);

        gf = fopen(gap_cfg, "w");
        assert(gf != NULL);
        fputs("window_gap = -5\n", gf);
        fclose(gf);
        assert(config_get_window_gap() == 0);

        gf = fopen(gap_cfg, "w");
        assert(gf != NULL);
        fputs("window_gap = 200\n", gf);
        fclose(gf);
        assert(config_get_window_gap() == 64);

        gf = fopen(gap_cfg, "w");
        assert(gf != NULL);
        fputs("window_gap = abc\n", gf);
        fclose(gf);
        assert(config_get_window_gap() == 0);
    }

    if (orig_home) setenv("HOME", orig_home, 1);
    if (orig_xdg) setenv("XDG_CONFIG_HOME", orig_xdg, 1);
    char rm_cmd[600];
    snprintf(rm_cmd, sizeof(rm_cmd), "rm -rf %s", tmp_dir);
    assert(system(rm_cmd) == 0);

    printf("test_config_rules passed!\n");
    return 0;
}
