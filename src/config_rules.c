// this for MUZU made in 2026-10-21 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <ctype.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <sys/stat.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "config_rules.h"

#define RELEVANT_MODS (Mod1Mask | Mod4Mask | ControlMask | ShiftMask)

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static void discard_rest_of_line(FILE *f, const char *buf) {
    if (!f || !buf || strchr(buf, '\n') != NULL) return;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {}
}

static const char *resolve_home_dir(void) {
    const char *home = getenv("HOME");
    if (home && home[0] == '/') return home;
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_dir && pw->pw_dir[0] == '/') return pw->pw_dir;
    return NULL;
}

static int config_dir(char *out, size_t len) {
    const char *home = resolve_home_dir();
    if (!home) return 0;
    int n = snprintf(out, len, "%s/.config/muzuwm", home);
    return (n > 0 && (size_t)n < len);
}

static int config_path(const char *name, char *out, size_t len) {
    char dir[512];
    if (!config_dir(dir, sizeof(dir))) return 0;
    int n = snprintf(out, len, "%s/%s", dir, name);
    return (n > 0 && (size_t)n < len);
}

static void write_default(const char *name, const char *content) {
    char path[600];
    if (!config_path(name, path, sizeof(path))) return;
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd < 0) return;
    FILE *f = fdopen(fd, "w");
    if (!f) {
        close(fd);
        return;
    }
    fputs(content, f);
    fclose(f);
}

void config_rules_ensure_files(void) {
    const char *home = resolve_home_dir();
    if (!home) return;
    char dir[512];
    if (snprintf(dir, sizeof(dir), "%s/.config", home) >= (int)sizeof(dir)) return;
    mkdir(dir, 0700);
    if (!config_dir(dir, sizeof(dir))) return;
    mkdir(dir, 0700);

    write_default("shortcuts.conf",
        "# MUZUwm keyboard shortcuts:  MODS+KEY = ACTION\n"
        "# Modifiers: Super, Alt, Ctrl, Shift\n"
        "# Actions: tile_left tile_right maximize fullscreen float close_window launcher exec <command>\n"
        "#          workspace_1..workspace_10 move_workspace_1..move_workspace_10 workspace_next workspace_prev\n"
        "#          monitor_focus_next monitor_focus_prev monitor_move_next monitor_move_prev\n"
        "#          toggle_tiling_mode free_move_left free_move_right free_move_up free_move_down\n"
        "#          tiling_snap_left tiling_snap_right alttab_next alttab_same_app layout_next slot_1..slot_10\n"
        "Super+F1 = toggle_tiling_mode\n"
        "Super+Ctrl+Left = free_move_left\n"
        "Super+Ctrl+Right = free_move_right\n"
        "Super+Ctrl+Up = free_move_up\n"
        "Super+Ctrl+Down = free_move_down\n"
        "Ctrl+Left = tiling_snap_left\n"
        "Ctrl+Right = tiling_snap_right\n"
        "Alt+Tab = alttab_next\n"
        "Alt+grave = alttab_same_app\n"
        "Super+Space = layout_next\n"
        "# Super+v = exec copyq toggle\n"
        "Super+1 = slot_1\n"
        "Super+2 = slot_2\n"
        "Super+3 = slot_3\n"
        "Super+4 = slot_4\n"
        "Super+5 = slot_5\n"
        "Super+6 = slot_6\n"
        "Super+7 = slot_7\n"
        "Super+8 = slot_8\n"
        "Super+9 = slot_9\n"
        "Super+0 = slot_10\n"
        "Super+Left = tile_left\n"
        "Super+Right = tile_right\n"
        "Super+Up = maximize\n"
        "Super+Down = float\n"
        "Super+Return = exec wezterm\n"
        "Super+b = exec google-chrome\n"
        "Super+q = close_window\n"
        "Super+x = close_window\n"
        "Super+m = maximize\n"
        "Super+z = minimize\n"
        "Super+Ctrl+1 = workspace_1\n"
        "Super+Ctrl+2 = workspace_2\n"
        "Super+Ctrl+3 = workspace_3\n"
        "Super+Ctrl+4 = workspace_4\n"
        "Super+Shift+1 = move_workspace_1\n"
        "Super+Shift+2 = move_workspace_2\n"
        "Super+Shift+3 = move_workspace_3\n"
        "Super+Shift+4 = move_workspace_4\n"
        "Super+Page_Up = workspace_prev\n"
        "Super+Page_Down = workspace_next\n"
        "Super+Alt+Right = monitor_focus_next\n"
        "Super+Alt+Left = monitor_focus_prev\n"
        "Super+Alt+Shift+Right = monitor_move_next\n"
        "Super+Alt+Shift+Left = monitor_move_prev\n");
    write_default("settings.conf",
        "# MUZUwm Core Settings\n"
        "master_count = 1\n"
        "workspace_count = 4\n"
        "enable_alttab = 1\n"
        "focus_follows_mouse = 1\n"
        "enable_desktop_menu = 1\n"
        "border_width = 2\n"
        "new_window_behavior = float\n"
        "focus_border_color = #89b4fa\n"
        "unfocus_border_color = #45475a\n");
    write_default("rules.conf",
        "# MUZUwm Window Rules:  match_type:match_value = key1=val1, key2=val2, ...\n"
        "# match_type: class | instance | title\n"
        "# keys: workspace (1..N), mode (float|tile), sticky (0|1), layer (normal|above|below),\n"
        "#       border (0|1), fullscreen (0|1), center (0|1), focus (0|1), size (WxH)\n"
        "#\n"
        "# class:Gimp = workspace=2, mode=float, center=1\n"
        "# class:pavucontrol = mode=float, center=1, size=720x520\n"
        "# class:Picture-in-Picture = mode=float, sticky=1, layer=above\n"
        "# instance:scratchterm = mode=float, center=1, size=900x540\n");
}

static int read_setting_from_file(const char *path, const char *key, char *out, size_t out_len) {
    if (!path || !key || !out || out_len == 0) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int found = 0;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        discard_rest_of_line(f, line);
        char *entry = trim(line);
        if (entry[0] == '\0' || entry[0] == '#') continue;
        char *eq = strchr(entry, '=');
        if (!eq) continue;
        *eq = '\0';
        if (strcmp(trim(entry), key) == 0) {
            snprintf(out, out_len, "%s", trim(eq + 1));
            found = 1;
            break;
        }
    }
    fclose(f);
    return found;
}

int config_get_setting(const char *key, char *out, size_t out_len) {
    if (!key || !out || out_len == 0) return 0;
    out[0] = '\0';
    char path[600];
    if (config_path("settings.conf", path, sizeof(path)) &&
        read_setting_from_file(path, key, out, out_len)) {
        return 1;
    }
    if (config_path("muzuwm.conf", path, sizeof(path)) &&
        read_setting_from_file(path, key, out, out_len)) {
        return 1;
    }
    if (read_setting_from_file("/etc/muzuwm/muzuwm.conf", key, out, out_len)) {
        return 1;
    }
    return 0;
}

int config_get_master_count(void) {
    char value[32];
    if (!config_get_setting("master_count", value, sizeof(value))) return 1;
    char *end = NULL;
    long count = strtol(value, &end, 10);
    if (!end || *end != '\0' || count < 1 || count > 8) return 1;
    return (int)count;
}

int config_get_workspace_count(void) {
    char value[32];
    if (!config_get_setting("workspace_count", value, sizeof(value))) return 4;
    char *end = NULL;
    long count = strtol(value, &end, 10);
    if (!end || *end != '\0') return 4;
    if (count < 1) return 1;
    if (count > 10) return 10;
    return (int)count;
}

static int parse_bool_setting(const char *key, int default_val) {
    char val[32];
    if (!config_get_setting(key, val, sizeof(val))) return default_val;
    if (strcasecmp(val, "0") == 0 || strcasecmp(val, "false") == 0 ||
        strcasecmp(val, "no") == 0 || strcasecmp(val, "off") == 0) {
        return 0;
    }
    return 1;
}

int config_is_alttab_enabled(void) {
    return parse_bool_setting("enable_alttab", 1);
}

int config_is_focus_follows_mouse_enabled(void) {
    return parse_bool_setting("focus_follows_mouse", 1);
}

int config_is_desktop_menu_enabled(void) {
    return parse_bool_setting("enable_desktop_menu", 1);
}

int config_get_border_width(void) {
    char value[32];
    if (!config_get_setting("border_width", value, sizeof(value))) return 2;
    char *end = NULL;
    long bw = strtol(value, &end, 10);
    if (!end || *end != '\0') return 2;
    if (bw < 0) return 0;
    if (bw > 16) return 16;
    return (int)bw;
}

static int config_get_min_window_dim(const char *key, int fallback) {
    char value[32];
    if (!config_get_setting(key, value, sizeof(value))) return fallback;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (!end || *end != '\0') return fallback;
    if (v < 1) return 1;
    if (v > 4096) return 4096;
    return (int)v;
}

int config_get_min_window_width(void) {
    return config_get_min_window_dim("min_window_width", 100);
}

int config_get_min_window_height(void) {
    return config_get_min_window_dim("min_window_height", 100);
}

ClientMode config_get_new_window_behavior(void) {
    char val[32];
    if (!config_get_setting("new_window_behavior", val, sizeof(val))) {
        return CLIENT_FLOATING;
    }
    if (strcasecmp(val, "tile") == 0) {
        return CLIENT_TILED;
    }
    return CLIENT_FLOATING;
}

static int hex_nibble(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
    return -1;
}

int config_parse_hex_color(const char *hex, unsigned short *r16, unsigned short *g16, unsigned short *b16) {
    if (!hex) return 0;
    if (hex[0] == '#') hex++;
    if (strlen(hex) != 6) return 0;

    int d[6];
    for (int i = 0; i < 6; i++) {
        d[i] = hex_nibble(hex[i]);
        if (d[i] < 0) return 0;
    }

    unsigned int r8 = (unsigned int)((d[0] << 4) | d[1]);
    unsigned int g8 = (unsigned int)((d[2] << 4) | d[3]);
    unsigned int b8 = (unsigned int)((d[4] << 4) | d[5]);
    if (r16) *r16 = (unsigned short)(r8 * 257U);
    if (g16) *g16 = (unsigned short)(g8 * 257U);
    if (b16) *b16 = (unsigned short)(b8 * 257U);
    return 1;
}

static void read_validated_hex_setting(const char *key, const char *fallback, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[32];
    if (config_get_setting(key, val, sizeof(val)) &&
        config_parse_hex_color(val, NULL, NULL, NULL)) {
        if (val[0] == '#') {
            snprintf(out, out_len, "%s", val);
        } else {
            snprintf(out, out_len, "#%s", val);
        }
        return;
    }
    snprintf(out, out_len, "%s", fallback);
}

void config_get_focus_border_color(char *out, size_t out_len) {
    read_validated_hex_setting("focus_border_color", "#89b4fa", out, out_len);
}

void config_get_unfocus_border_color(char *out, size_t out_len) {
    read_validated_hex_setting("unfocus_border_color", "#45475a", out, out_len);
}

static int is_safe_xkb_chars(const char *s, int allow_colon) {
    if (!s || s[0] == '\0') return 0;
    if (!isalnum((unsigned char)s[0])) return 0;
    for (size_t i = 0; s[i] != '\0'; i++) {
        unsigned char c = (unsigned char)s[i];
        int ok = isalnum(c) || c == ',' || c == '_' || c == '-' || c == '(' || c == ')';
        if (allow_colon && c == ':') ok = 1;
        if (!ok) return 0;
    }
    return 1;
}

void config_get_keyboard_layouts(char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[128];
    if (config_get_setting("keyboard_layouts", val, sizeof(val)) && is_safe_xkb_chars(val, 0)) {
        snprintf(out, out_len, "%s", val);
        return;
    }
    snprintf(out, out_len, "%s", "us,th");
}

int config_normalize_layout_switch_option(const char *raw, char *out, size_t out_len) {
    if (!out || out_len == 0) return 0;
    if (!raw || raw[0] == '\0' || strcasecmp(raw, "super_space") == 0) {
        snprintf(out, out_len, "%s", "grp:win_space_toggle");
        return 1;
    }
    if (strcasecmp(raw, "none") == 0) {
        out[0] = '\0';
        return 1;
    }
    if (strcasecmp(raw, "alt_shift") == 0) {
        snprintf(out, out_len, "%s", "grp:alt_shift_toggle");
        return 1;
    }
    if (strcasecmp(raw, "caps_toggle") == 0) {
        snprintf(out, out_len, "%s", "grp:caps_toggle");
        return 1;
    }
    if (strcasecmp(raw, "ctrl_shift") == 0) {
        snprintf(out, out_len, "%s", "grp:ctrl_shift_toggle");
        return 1;
    }
    if (is_safe_xkb_chars(raw, 1)) {
        snprintf(out, out_len, "%s", raw);
        return 1;
    }
    snprintf(out, out_len, "%s", "grp:win_space_toggle");
    return 0;
}

void config_get_layout_switch_option(char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[128] = {0};
    if (!config_get_setting("layout_switch_option", val, sizeof(val))) {
        config_normalize_layout_switch_option("super_space", out, out_len);
        return;
    }
    config_normalize_layout_switch_option(val, out, out_len);
}

void config_spawn_command(const char *cmd) {
    if (!cmd || cmd[0] == '\0') return;
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        signal(SIGCHLD, SIG_DFL);
        signal(SIGPIPE, SIG_DFL);
        execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(1);
    }
}

/* ---------------------------------------------------------------- shortcuts */

static KeySym lower_keysym(KeySym s) {
    KeySym lo = s, up = s;
    XConvertCase(s, &lo, &up);
    return lo;
}

static KeySym parse_key_name(const char *name) {
    static const struct { const char *alias; KeySym sym; } aliases[] = {
        {"enter", XK_Return}, {"return", XK_Return}, {"esc", XK_Escape},
        {"escape", XK_Escape}, {"space", XK_space}, {"tab", XK_Tab},
        {"grave", XK_grave}, {"asciitilde", XK_grave}, {"tilde", XK_grave},
        {"left", XK_Left}, {"right", XK_Right}, {"up", XK_Up}, {"down", XK_Down},
        {"page_up", XK_Page_Up}, {"page_down", XK_Page_Down},
        {"prior", XK_Prior}, {"next", XK_Next},
    };
    for (size_t i = 0; i < sizeof(aliases) / sizeof(aliases[0]); i++) {
        if (strcasecmp(name, aliases[i].alias) == 0) return aliases[i].sym;
    }
    KeySym s = XStringToKeysym(name);
    if (s == NoSymbol && name[0] && name[1] == '\0') {
        char lc[2] = { (char)tolower((unsigned char)name[0]), '\0' };
        s = XStringToKeysym(lc);
    }
    return s;
}

// Parses "Super+Shift+b" into modifier mask and keysym; returns 0 on malformed input
static int parse_combo(char *combo, unsigned int *mods, KeySym *sym) {
    *mods = 0;
    *sym = NoSymbol;
    char *save = NULL;
    char *tok = strtok_r(combo, "+", &save);
    char *last = NULL;
    while (tok) {
        char *t = trim(tok);
        if (t[0] == '\0') return 0;
        if (last) {
            if (strcasecmp(last, "super") == 0 || strcasecmp(last, "mod4") == 0) *mods |= Mod4Mask;
            else if (strcasecmp(last, "alt") == 0 || strcasecmp(last, "mod1") == 0) *mods |= Mod1Mask;
            else if (strcasecmp(last, "ctrl") == 0 || strcasecmp(last, "control") == 0) *mods |= ControlMask;
            else if (strcasecmp(last, "shift") == 0) *mods |= ShiftMask;
            else return 0;
        }
        last = t;
        tok = strtok_r(NULL, "+", &save);
    }
    if (!last) return 0;
    *sym = parse_key_name(last);
    return *sym != NoSymbol;
}

static int parse_action(char *action, ShortcutActionType *type, int *target_ws, char *cmd, size_t cmd_len) {
    cmd[0] = '\0';
    *target_ws = 0;
    if (strcasecmp(action, "none") == 0) *type = SHORTCUT_ACT_NONE;
    else if (strcmp(action, "tile_left") == 0) *type = SHORTCUT_ACT_TILE_LEFT;
    else if (strcmp(action, "tile_right") == 0) *type = SHORTCUT_ACT_TILE_RIGHT;
    else if (strcmp(action, "maximize") == 0) *type = SHORTCUT_ACT_MAXIMIZE;
    else if (strcmp(action, "fullscreen") == 0) *type = SHORTCUT_ACT_FULLSCREEN;
    else if (strcmp(action, "float") == 0) *type = SHORTCUT_ACT_FLOAT;
    else if (strcmp(action, "close_window") == 0 || strcmp(action, "close") == 0) *type = SHORTCUT_ACT_CLOSE;
    else if (strcmp(action, "minimize") == 0 || strcmp(action, "hide") == 0) *type = SHORTCUT_ACT_MINIMIZE;
    else if (strcmp(action, "launcher") == 0) *type = SHORTCUT_ACT_LAUNCHER;
    else if (strcmp(action, "layout_next") == 0 || strcmp(action, "layout_toggle") == 0) *type = SHORTCUT_ACT_LAYOUT_NEXT;
    else if (strcmp(action, "alttab_next") == 0) *type = SHORTCUT_ACT_ALTTAB_NEXT;
    else if (strcmp(action, "alttab_same_app") == 0) *type = SHORTCUT_ACT_ALTTAB_SAME_APP;
    else if (strcmp(action, "tiling_snap_left") == 0) *type = SHORTCUT_ACT_SNAP_LEFT_TILING;
    else if (strcmp(action, "tiling_snap_right") == 0) *type = SHORTCUT_ACT_SNAP_RIGHT_TILING;
    else if (strcmp(action, "workspace_next") == 0) *type = SHORTCUT_ACT_WS_NEXT;
    else if (strcmp(action, "workspace_prev") == 0) *type = SHORTCUT_ACT_WS_PREV;
    else if (strcmp(action, "monitor_focus_next") == 0) *type = SHORTCUT_ACT_MON_FOCUS_NEXT;
    else if (strcmp(action, "monitor_focus_prev") == 0) *type = SHORTCUT_ACT_MON_FOCUS_PREV;
    else if (strcmp(action, "monitor_move_next") == 0) *type = SHORTCUT_ACT_MON_MOVE_NEXT;
    else if (strcmp(action, "monitor_move_prev") == 0) *type = SHORTCUT_ACT_MON_MOVE_PREV;
    else if (strcmp(action, "toggle_tiling_mode") == 0) *type = SHORTCUT_ACT_TOGGLE_TILING_MODE;
    else if (strcmp(action, "free_move_left") == 0) *type = SHORTCUT_ACT_FREE_MOVE_LEFT;
    else if (strcmp(action, "free_move_right") == 0) *type = SHORTCUT_ACT_FREE_MOVE_RIGHT;
    else if (strcmp(action, "free_move_up") == 0) *type = SHORTCUT_ACT_FREE_MOVE_UP;
    else if (strcmp(action, "free_move_down") == 0) *type = SHORTCUT_ACT_FREE_MOVE_DOWN;
    else if (strcmp(action, "logout") == 0 || strcmp(action, "exit") == 0 || strcmp(action, "quit") == 0) *type = SHORTCUT_ACT_LOGOUT;
    else if (strncmp(action, "slot_", 5) == 0) {
        char *end = NULL;
        long n = strtol(action + 5, &end, 10);
        if (!end || *end != '\0' || n < 1 || n > 10) return 0;
        *type = SHORTCUT_ACT_SLOT_RECALL;
        *target_ws = (int)n;
    } else if (strncmp(action, "workspace_", 10) == 0) {
        char *end = NULL;
        long n = strtol(action + 10, &end, 10);
        if (!end || *end != '\0' || n < 1 || n > 10) return 0;
        *type = SHORTCUT_ACT_WS_SWITCH;
        *target_ws = (int)(n - 1);
    } else if (strncmp(action, "move_workspace_", 15) == 0) {
        char *end = NULL;
        long n = strtol(action + 15, &end, 10);
        if (!end || *end != '\0' || n < 1 || n > 10) return 0;
        *type = SHORTCUT_ACT_WS_MOVE;
        *target_ws = (int)(n - 1);
    } else if (strncmp(action, "exec", 4) == 0 && isspace((unsigned char)action[4])) {
        char *c = trim(action + 4);
        if (c[0] == '\0') return 0;
        snprintf(cmd, cmd_len, "%s", c);
        *type = SHORTCUT_ACT_EXEC;
    } else {
        return 0;
    }
    return 1;
}

static void shortcuts_set(ShortcutConfig *sc, unsigned int mods, KeySym sym,
                          ShortcutActionType type, int target_ws, const char *cmd) {
    KeySym lo = lower_keysym(sym);
    int idx = -1;
    for (int i = 0; i < sc->count; i++) {
        if (sc->bindings[i].mod_mask == mods && lower_keysym(sc->bindings[i].keysym) == lo) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        if (sc->count >= MAX_SHORTCUTS) return;
        idx = sc->count++;
    }
    sc->bindings[idx].mod_mask = mods;
    sc->bindings[idx].keysym = sym;
    sc->bindings[idx].type = type;
    sc->bindings[idx].target_ws = target_ws;
    snprintf(sc->bindings[idx].exec_cmd, sizeof(sc->bindings[idx].exec_cmd), "%s", cmd ? cmd : "");
}

void shortcuts_init_defaults(ShortcutConfig *sc) {
    if (!sc) return;
    sc->count = 0;
    shortcuts_set(sc, Mod4Mask, XK_Left, SHORTCUT_ACT_TILE_LEFT, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Right, SHORTCUT_ACT_TILE_RIGHT, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Up, SHORTCUT_ACT_MAXIMIZE, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Down, SHORTCUT_ACT_FLOAT, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Return, SHORTCUT_ACT_EXEC, 0, "wezterm");
    shortcuts_set(sc, Mod4Mask, XK_b, SHORTCUT_ACT_EXEC, 0, "google-chrome");
    shortcuts_set(sc, Mod4Mask, XK_q, SHORTCUT_ACT_CLOSE, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_x, SHORTCUT_ACT_CLOSE, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_m, SHORTCUT_ACT_MAXIMIZE, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_z, SHORTCUT_ACT_MINIMIZE, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_1, SHORTCUT_ACT_WS_SWITCH, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_2, SHORTCUT_ACT_WS_SWITCH, 1, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_3, SHORTCUT_ACT_WS_SWITCH, 2, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_4, SHORTCUT_ACT_WS_SWITCH, 3, NULL);
    shortcuts_set(sc, Mod4Mask | ShiftMask, XK_1, SHORTCUT_ACT_WS_MOVE, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ShiftMask, XK_2, SHORTCUT_ACT_WS_MOVE, 1, NULL);
    shortcuts_set(sc, Mod4Mask | ShiftMask, XK_3, SHORTCUT_ACT_WS_MOVE, 2, NULL);
    shortcuts_set(sc, Mod4Mask | ShiftMask, XK_4, SHORTCUT_ACT_WS_MOVE, 3, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Page_Up, SHORTCUT_ACT_WS_PREV, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_Page_Down, SHORTCUT_ACT_WS_NEXT, 0, NULL);
    shortcuts_set(sc, Mod4Mask | Mod1Mask, XK_Right, SHORTCUT_ACT_MON_FOCUS_NEXT, 0, NULL);
    shortcuts_set(sc, Mod4Mask | Mod1Mask, XK_Left, SHORTCUT_ACT_MON_FOCUS_PREV, 0, NULL);
    shortcuts_set(sc, Mod4Mask | Mod1Mask | ShiftMask, XK_Right, SHORTCUT_ACT_MON_MOVE_NEXT, 0, NULL);
    shortcuts_set(sc, Mod4Mask | Mod1Mask | ShiftMask, XK_Left, SHORTCUT_ACT_MON_MOVE_PREV, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_F1, SHORTCUT_ACT_TOGGLE_TILING_MODE, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_Left, SHORTCUT_ACT_FREE_MOVE_LEFT, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_Right, SHORTCUT_ACT_FREE_MOVE_RIGHT, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_Up, SHORTCUT_ACT_FREE_MOVE_UP, 0, NULL);
    shortcuts_set(sc, Mod4Mask | ControlMask, XK_Down, SHORTCUT_ACT_FREE_MOVE_DOWN, 0, NULL);
    shortcuts_set(sc, ControlMask, XK_Left, SHORTCUT_ACT_SNAP_LEFT_TILING, 0, NULL);
    shortcuts_set(sc, ControlMask, XK_Right, SHORTCUT_ACT_SNAP_RIGHT_TILING, 0, NULL);
    shortcuts_set(sc, Mod1Mask, XK_Tab, SHORTCUT_ACT_ALTTAB_NEXT, 0, NULL);
    shortcuts_set(sc, Mod1Mask, XK_grave, SHORTCUT_ACT_ALTTAB_SAME_APP, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_space, SHORTCUT_ACT_LAYOUT_NEXT, 0, NULL);
    shortcuts_set(sc, Mod4Mask, XK_1, SHORTCUT_ACT_SLOT_RECALL, 1, NULL);
    shortcuts_set(sc, Mod4Mask, XK_2, SHORTCUT_ACT_SLOT_RECALL, 2, NULL);
    shortcuts_set(sc, Mod4Mask, XK_3, SHORTCUT_ACT_SLOT_RECALL, 3, NULL);
    shortcuts_set(sc, Mod4Mask, XK_4, SHORTCUT_ACT_SLOT_RECALL, 4, NULL);
    shortcuts_set(sc, Mod4Mask, XK_5, SHORTCUT_ACT_SLOT_RECALL, 5, NULL);
    shortcuts_set(sc, Mod4Mask, XK_6, SHORTCUT_ACT_SLOT_RECALL, 6, NULL);
    shortcuts_set(sc, Mod4Mask, XK_7, SHORTCUT_ACT_SLOT_RECALL, 7, NULL);
    shortcuts_set(sc, Mod4Mask, XK_8, SHORTCUT_ACT_SLOT_RECALL, 8, NULL);
    shortcuts_set(sc, Mod4Mask, XK_9, SHORTCUT_ACT_SLOT_RECALL, 9, NULL);
    shortcuts_set(sc, Mod4Mask, XK_0, SHORTCUT_ACT_SLOT_RECALL, 10, NULL);
    shortcuts_set(sc, Mod4Mask | ShiftMask, XK_e, SHORTCUT_ACT_LOGOUT, 0, NULL);
}

void shortcuts_load_file(ShortcutConfig *sc, const char *path) {
    if (!sc || !path) return;
    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        discard_rest_of_line(f, line);
        char *l = trim(line);
        if (l[0] == '\0' || l[0] == '#') continue;
        char *eq = strchr(l, '=');
        if (!eq) continue;
        *eq = '\0';
        char *combo = trim(l);
        char *action = trim(eq + 1);
        if (combo[0] == '\0' || action[0] == '\0') continue;

        unsigned int mods;
        KeySym sym;
        if (!parse_combo(combo, &mods, &sym)) continue;
        ShortcutActionType type;
        int target_ws = 0;
        char cmd[256];
        if (!parse_action(action, &type, &target_ws, cmd, sizeof(cmd))) continue;
        shortcuts_set(sc, mods, sym, type, target_ws, cmd);
    }
    fclose(f);
}

void shortcuts_load(ShortcutConfig *sc) {
    if (!sc) return;
    shortcuts_init_defaults(sc);
    char path[600];
    if (config_path("shortcuts.conf", path, sizeof(path))) {
        shortcuts_load_file(sc, path);
    }
}

void shortcuts_grab_keys(Display *dpy, Window root, const ShortcutConfig *sc) {
    if (!dpy || !sc) return;
    const unsigned int locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (int i = 0; i < sc->count; i++) {
        ShortcutActionType t = sc->bindings[i].type;
        if (t == SHORTCUT_ACT_NONE) continue;
        /* Tiling-only and Alt+Tab bindings are grabbed conditionally by actions.c. */
        if (t == SHORTCUT_ACT_ALTTAB_NEXT || t == SHORTCUT_ACT_ALTTAB_SAME_APP ||
            t == SHORTCUT_ACT_SNAP_LEFT_TILING || t == SHORTCUT_ACT_SNAP_RIGHT_TILING ||
            (t >= SHORTCUT_ACT_FREE_MOVE_LEFT && t <= SHORTCUT_ACT_FREE_MOVE_DOWN)) {
            continue;
        }
        KeyCode kc = XKeysymToKeycode(dpy, sc->bindings[i].keysym);
        if (kc == 0) continue;
        for (int l = 0; l < 4; l++) {
            XGrabKey(dpy, kc, sc->bindings[i].mod_mask | locks[l], root, True,
                     GrabModeAsync, GrabModeAsync);
        }
    }
}

const ShortcutBinding *shortcuts_match_event(const ShortcutConfig *sc, unsigned int state, KeySym sym) {
    if (!sc) return NULL;
    unsigned int mods = state & RELEVANT_MODS;
    KeySym lo = lower_keysym(sym);
    for (int i = 0; i < sc->count; i++) {
        if (sc->bindings[i].mod_mask == mods && lower_keysym(sc->bindings[i].keysym) == lo) {
            return &sc->bindings[i];
        }
    }
    return NULL;
}

/* ------------------------------------------------------------- window rules */

static int parse_rule_bool(const char *val, int *out) {
    if (strcmp(val, "0") == 0) {
        *out = 0;
        return 1;
    }
    if (strcmp(val, "1") == 0) {
        *out = 1;
        return 1;
    }
    return 0;
}

static int parse_rule_size(const char *val, int *out_w, int *out_h) {
    if (!val || !isdigit((unsigned char)val[0])) return 0;
    char *sep = NULL;
    long w = strtol(val, &sep, 10);
    if (!sep || (*sep != 'x' && *sep != 'X')) return 0;
    if (!isdigit((unsigned char)sep[1])) return 0;
    char *end = NULL;
    long h = strtol(sep + 1, &end, 10);
    if (!end || *end != '\0') return 0;
    if (w <= 0 || h <= 0 || w > 32768 || h > 32768) return 0;
    *out_w = (int)w;
    *out_h = (int)h;
    return 1;
}

static int apply_rule_kv(WindowRule *rule, const char *key, const char *val) {
    if (strcasecmp(key, "workspace") == 0) {
        if (!isdigit((unsigned char)val[0])) return 0;
        char *end = NULL;
        long ws = strtol(val, &end, 10);
        if (!end || *end != '\0' || ws < 1 || ws > 10) return 0;
        rule->has_workspace = 1;
        rule->workspace = (int)(ws - 1);
        return 1;
    }
    if (strcasecmp(key, "mode") == 0) {
        if (strcasecmp(val, "float") == 0) {
            rule->has_mode = 1;
            rule->mode = CLIENT_FLOATING;
            return 1;
        }
        if (strcasecmp(val, "tile") == 0) {
            rule->has_mode = 1;
            rule->mode = CLIENT_TILED;
            return 1;
        }
        return 0;
    }
    if (strcasecmp(key, "layer") == 0) {
        if (strcasecmp(val, "normal") == 0) rule->layer = 0;
        else if (strcasecmp(val, "above") == 0) rule->layer = 1;
        else if (strcasecmp(val, "below") == 0) rule->layer = -1;
        else return 0;
        rule->has_layer = 1;
        return 1;
    }
    if (strcasecmp(key, "size") == 0) {
        int w = 0, h = 0;
        if (!parse_rule_size(val, &w, &h)) return 0;
        rule->has_size = 1;
        rule->width = w;
        rule->height = h;
        return 1;
    }

    const struct {
        const char *name;
        int *has;
        int *val;
    } bool_fields[] = {
        {"sticky",     &rule->has_sticky,     &rule->sticky},
        {"border",     &rule->has_border,     &rule->border},
        {"fullscreen", &rule->has_fullscreen, &rule->fullscreen},
        {"center",     &rule->has_center,     &rule->center},
        {"focus",      &rule->has_focus,      &rule->focus},
    };
    for (size_t i = 0; i < sizeof(bool_fields) / sizeof(bool_fields[0]); i++) {
        if (strcasecmp(key, bool_fields[i].name) == 0) {
            int parsed = 0;
            if (!parse_rule_bool(val, &parsed)) return 0;
            *bool_fields[i].has = 1;
            *bool_fields[i].val = parsed;
            return 1;
        }
    }
    return 0;
}

static int parse_rule_line(char *line, WindowRule *out_rule) {
    memset(out_rule, 0, sizeof(*out_rule));
    char *l = trim(line);
    if (l[0] == '\0' || l[0] == '#') return 0;

    char *eq = strchr(l, '=');
    if (!eq) return 0;
    *eq = '\0';
    char *lhs = trim(l);
    char *rhs = trim(eq + 1);
    if (lhs[0] == '\0' || rhs[0] == '\0') return 0;

    char *colon = strchr(lhs, ':');
    if (!colon) return 0;
    *colon = '\0';
    char *mtype = trim(lhs);
    char *mval = trim(colon + 1);
    if (mtype[0] == '\0' || mval[0] == '\0') return 0;

    if (strcasecmp(mtype, "class") == 0) out_rule->match_type = RULE_MATCH_CLASS;
    else if (strcasecmp(mtype, "instance") == 0) out_rule->match_type = RULE_MATCH_INSTANCE;
    else if (strcasecmp(mtype, "title") == 0) out_rule->match_type = RULE_MATCH_TITLE;
    else return 0;

    snprintf(out_rule->match_value, sizeof(out_rule->match_value), "%s", mval);

    int applied = 0;
    char *save = NULL;
    for (char *tok = strtok_r(rhs, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char *kv = trim(tok);
        if (kv[0] == '\0') continue;
        char *veq = strchr(kv, '=');
        if (!veq) continue;
        *veq = '\0';
        char *k = trim(kv);
        char *v = trim(veq + 1);
        if (k[0] == '\0' || v[0] == '\0') continue;
        if (apply_rule_kv(out_rule, k, v)) {
            applied++;
        }
    }
    return applied > 0;
}

static int rule_matches_client(const WindowRule *r, const char *res_class,
                               const char *res_name, const char *title) {
    const char *target = NULL;
    switch (r->match_type) {
    case RULE_MATCH_CLASS:
        target = res_class;
        break;
    case RULE_MATCH_INSTANCE:
        target = res_name;
        break;
    case RULE_MATCH_TITLE:
        target = title;
        break;
    }
    return (target && target[0] != '\0' && strcasecmp(r->match_value, target) == 0);
}

static void merge_window_rule(WindowRule *dst, const WindowRule *src) {
    if (src->has_workspace) {
        dst->has_workspace = 1;
        dst->workspace = src->workspace;
    }
    if (src->has_mode) {
        dst->has_mode = 1;
        dst->mode = src->mode;
    }
    if (src->has_sticky) {
        dst->has_sticky = 1;
        dst->sticky = src->sticky;
    }
    if (src->has_layer) {
        dst->has_layer = 1;
        dst->layer = src->layer;
    }
    if (src->has_border) {
        dst->has_border = 1;
        dst->border = src->border;
    }
    if (src->has_fullscreen) {
        dst->has_fullscreen = 1;
        dst->fullscreen = src->fullscreen;
    }
    if (src->has_center) {
        dst->has_center = 1;
        dst->center = src->center;
    }
    if (src->has_focus) {
        dst->has_focus = 1;
        dst->focus = src->focus;
    }
    if (src->has_size) {
        dst->has_size = 1;
        dst->width = src->width;
        dst->height = src->height;
    }
}

void config_rules_load_window_rules_file(WindowRuleList *out, const char *path) {
    if (!out) return;
    out->count = 0;
    if (!path) return;

    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[512];
    while (out->count < MAX_WINDOW_RULES && fgets(line, sizeof(line), f)) {
        int had_nl = (strchr(line, '\n') != NULL);
        int truncated = (!had_nl && !feof(f));
        discard_rest_of_line(f, line);
        if (truncated) continue;

        WindowRule rule;
        if (parse_rule_line(line, &rule)) {
            out->rules[out->count++] = rule;
        }
    }
    fclose(f);
}

void config_rules_load_window_rules(WindowRuleList *out) {
    if (!out) return;
    out->count = 0;
    char path[600];
    if (config_path("rules.conf", path, sizeof(path))) {
        config_rules_load_window_rules_file(out, path);
    }
}

int config_rules_match_client(const WindowRuleList *list, const char *res_class,
                              const char *res_name, const char *title,
                              WindowRule *out_merged) {
    if (out_merged) {
        memset(out_merged, 0, sizeof(*out_merged));
    }
    if (!list || !out_merged) return 0;

    int limit = list->count;
    if (limit > MAX_WINDOW_RULES) limit = MAX_WINDOW_RULES;

    int matched = 0;
    for (int i = 0; i < limit; i++) {
        const WindowRule *r = &list->rules[i];
        if (rule_matches_client(r, res_class, res_name, title)) {
            merge_window_rule(out_merged, r);
            matched++;
        }
    }
    return matched;
}
