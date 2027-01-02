// this for MUZU made in 2026-10-21 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <ctype.h>
#include <pwd.h>
#include <signal.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "config_gen.h"
#include "config_rules.h"
#include "str_util.h"

#define RELEVANT_MODS (Mod1Mask | Mod4Mask | ControlMask | ShiftMask)

#define trim str_trim_inplace
#define discard_rest_of_line file_discard_rest_of_line

static const char *resolve_home_dir(void) {
    const char *home = getenv("HOME");
    if (home && home[0] == '/') return home;
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_dir && pw->pw_dir[0] == '/') return pw->pw_dir;
    return NULL;
}

int config_resolve_muzu_dir(const char *xdg_config_home, const char *home,
                            char *out, size_t len) {
    if (!out || len == 0) return 0;
    if (xdg_config_home && xdg_config_home[0] == '/') {
        int n = snprintf(out, len, "%s/muzuwm", xdg_config_home);
        if (n > 0 && (size_t)n < len) return 1;
        return 0;
    }
    if (home && home[0] == '/') {
        int n = snprintf(out, len, "%s/.config/muzuwm", home);
        if (n > 0 && (size_t)n < len) return 1;
    }
    return 0;
}

static int config_dir(char *out, size_t len) {
    return config_resolve_muzu_dir(getenv("XDG_CONFIG_HOME"), resolve_home_dir(), out, len);
}

static int config_path(const char *name, char *out, size_t len) {
    char dir[512];
    if (!config_dir(dir, sizeof(dir))) return 0;
    int n = snprintf(out, len, "%s/%s", dir, name);
    return (n > 0 && (size_t)n < len);
}

void config_rules_ensure_files(void) {
    char dir[512];
    if (!config_dir(dir, sizeof(dir))) return;
    config_gen_write_defaults(dir, CONFIG_GEN_ALL, 0);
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
    const char *sys_conf = getenv("MUZUWM_SYSTEM_CONFIG");
    if (!sys_conf) sys_conf = "/etc/muzuwm/muzuwm.conf";
    if (sys_conf[0] != '\0' && read_setting_from_file(sys_conf, key, out, out_len)) {
        return 1;
    }
    return 0;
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

int config_is_ssd_enabled(void) {
    return parse_bool_setting("enable_ssd", 1);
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

int config_get_window_gap(void) {
    char value[32];
    if (!config_get_setting("window_gap", value, sizeof(value))) return 0;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (!end || *end != '\0') return 0;
    if (v < 0) return 0;
    if (v > 64) return 64;
    return (int)v;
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

static void read_enum_setting(const char *key, const char * const *allowed,
                              size_t n_allowed, const char *fallback,
                              char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[32];
    if (config_get_setting(key, val, sizeof(val))) {
        for (size_t i = 0; i < n_allowed; i++) {
            if (strcasecmp(val, allowed[i]) == 0) {
                snprintf(out, out_len, "%s", allowed[i]);
                return;
            }
        }
    }
    snprintf(out, out_len, "%s", fallback);
}

void config_get_theme_mode(char *out, size_t out_len) {
    static const char * const modes[] = { "light", "dark" };
    read_enum_setting("theme_mode", modes, 2, "light", out, out_len);
}

void config_get_ob_theme(char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[128];
    if (config_get_setting("ob_theme", val, sizeof(val))) {
        char *t = str_trim_inplace(val);
        if (t[0] != '\0' && strstr(t, "..") == NULL) {
            snprintf(out, out_len, "%s", t);
            return;
        }
    }
    snprintf(out, out_len, "%s", "Clearlooks-3.4");
}

void config_get_title_layout(char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char val[32];
    if (config_get_setting("title_layout", val, sizeof(val))) {
        char *t = str_trim_inplace(val);
        if (t[0] != '\0') {
            snprintf(out, out_len, "%s", t);
            return;
        }
    }
    snprintf(out, out_len, "%s", "NLIMC");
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

static unsigned int parse_mouse_button(const char *name) {
    if (strcasecmp(name, "MLEFT") == 0) return Button1;
    if (strcasecmp(name, "MMIDDLE") == 0) return Button2;
    if (strcasecmp(name, "MRIGHT") == 0) return Button3;
    return 0;
}

// Parses "Super+Shift+b" or "Super+MLEFT" into modifier mask and keysym or mouse button; returns 0 on malformed input
static int parse_combo_target(char *combo, unsigned int *mods,
                              int *is_mouse, KeySym *sym, unsigned int *button) {
    *mods = 0;
    *is_mouse = 0;
    *sym = NoSymbol;
    *button = 0;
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
    unsigned int btn = parse_mouse_button(last);
    if (btn != 0) {
        *is_mouse = 1;
        *button = btn;
        return 1;
    }
    *sym = parse_key_name(last);
    return *sym != NoSymbol;
}

static int parse_action(char *action, ShortcutActionType *type, int *target_ws, char *cmd, size_t cmd_len) {
    static const struct {
        const char *name;
        ShortcutActionType type;
    } action_table[] = {
        { "tile_left",          SHORTCUT_ACT_TILE_LEFT },
        { "tile_right",         SHORTCUT_ACT_TILE_RIGHT },
        { "maximize",           SHORTCUT_ACT_MAXIMIZE },
        { "fullscreen",         SHORTCUT_ACT_FULLSCREEN },
        { "toggle_shade",       SHORTCUT_ACT_TOGGLE_SHADE },
        { "float",              SHORTCUT_ACT_FLOAT },
        { "close_window",       SHORTCUT_ACT_CLOSE },
        { "close",              SHORTCUT_ACT_CLOSE },
        { "minimize",           SHORTCUT_ACT_MINIMIZE },
        { "hide",               SHORTCUT_ACT_MINIMIZE },
        { "launcher",           SHORTCUT_ACT_LAUNCHER },
        { "layout_next",        SHORTCUT_ACT_LAYOUT_NEXT },
        { "layout_toggle",      SHORTCUT_ACT_LAYOUT_NEXT },
        { "alttab_next",        SHORTCUT_ACT_ALTTAB_NEXT },
        { "alttab_same_app",    SHORTCUT_ACT_ALTTAB_SAME_APP },
        { "workspace_next",     SHORTCUT_ACT_WS_NEXT },
        { "workspace_prev",     SHORTCUT_ACT_WS_PREV },
        { "monitor_focus_next", SHORTCUT_ACT_MON_FOCUS_NEXT },
        { "monitor_focus_prev", SHORTCUT_ACT_MON_FOCUS_PREV },
        { "monitor_move_next",  SHORTCUT_ACT_MON_MOVE_NEXT },
        { "monitor_move_prev",  SHORTCUT_ACT_MON_MOVE_PREV },
        { "focus_west",         SHORTCUT_ACT_FOCUS_WEST },
        { "focus_east",         SHORTCUT_ACT_FOCUS_EAST },
        { "focus_north",        SHORTCUT_ACT_FOCUS_NORTH },
        { "focus_south",        SHORTCUT_ACT_FOCUS_SOUTH },
        { "swap_west",          SHORTCUT_ACT_SWAP_WEST },
        { "swap_east",          SHORTCUT_ACT_SWAP_EAST },
        { "swap_north",         SHORTCUT_ACT_SWAP_NORTH },
        { "swap_south",         SHORTCUT_ACT_SWAP_SOUTH },
        { "rotate_cw",          SHORTCUT_ACT_ROTATE_CW },
        { "rotate_ccw",         SHORTCUT_ACT_ROTATE_CCW },
        { "flip_horizontal",    SHORTCUT_ACT_FLIP_H },
        { "flip_vertical",      SHORTCUT_ACT_FLIP_V },
        { "balance",            SHORTCUT_ACT_BALANCE },
        { "equalize",           SHORTCUT_ACT_EQUALIZE },
        { "move_window",        SHORTCUT_ACT_MOVE_WINDOW },
        { "resize_window",      SHORTCUT_ACT_RESIZE_WINDOW },
        { "logout",             SHORTCUT_ACT_LOGOUT },
        { "exit",               SHORTCUT_ACT_LOGOUT },
        { "quit",               SHORTCUT_ACT_LOGOUT },
    };

    cmd[0] = '\0';
    *target_ws = 0;
    if (strcasecmp(action, "none") == 0) {
        *type = SHORTCUT_ACT_NONE;
        return 1;
    }
    for (size_t i = 0; i < sizeof(action_table) / sizeof(action_table[0]); i++) {
        if (strcmp(action, action_table[i].name) == 0) {
            *type = action_table[i].type;
            return 1;
        }
    }
    if (strncmp(action, "slot_", 5) == 0) {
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
        if (c[0] == '\0' || strlen(c) >= cmd_len) return 0;
        snprintf(cmd, cmd_len, "%s", c);
        *type = SHORTCUT_ACT_EXEC;
    } else {
        return 0;
    }
    return 1;
}

static int is_ascii_space(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

int shortcuts_parse_action_name(const char *action, ShortcutActionType *type,
                                int *target_ws, char *cmd, size_t cmd_len) {
    if (!action || !type || !target_ws) return 0;

    char scratch[MAX_EXEC_CMD];
    char *out_cmd = (cmd && cmd_len > 0) ? cmd : scratch;
    size_t out_len = (cmd && cmd_len > 0) ? cmd_len : sizeof(scratch);

    char buf[513];
    size_t max_len = sizeof(buf) - 1;
    if (cmd && cmd_len > 0 && cmd_len <= max_len - 16) {
        max_len = cmd_len + 16;
    }

    size_t raw_len = strnlen(action, max_len + 1);
    if (raw_len > max_len) {
        out_cmd[0] = '\0';
        *target_ws = 0;
        return 0;
    }

    memcpy(buf, action, raw_len);
    buf[raw_len] = '\0';

    char *trimmed = buf;
    while (*trimmed && is_ascii_space(*trimmed)) trimmed++;
    size_t tlen = strlen(trimmed);
    while (tlen > 0 && is_ascii_space(trimmed[tlen - 1])) trimmed[--tlen] = '\0';
    if (tlen == 0) {
        out_cmd[0] = '\0';
        *target_ws = 0;
        return 0;
    }

    return parse_action(trimmed, type, target_ws, out_cmd, out_len);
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

static void shortcuts_set_mouse(ShortcutConfig *sc, unsigned int mods, unsigned int button,
                                ShortcutActionType type, const char *cmd) {
    int limit = sc->mouse_count;
    if (limit > MAX_MOUSE_BINDINGS) limit = MAX_MOUSE_BINDINGS;
    int idx = -1;
    for (int i = 0; i < limit; i++) {
        if (sc->mouse_bindings[i].mod_mask == mods && sc->mouse_bindings[i].button == button) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        if (sc->mouse_count >= MAX_MOUSE_BINDINGS) return;
        idx = sc->mouse_count++;
    }
    sc->mouse_bindings[idx].mod_mask = mods;
    sc->mouse_bindings[idx].button = button;
    sc->mouse_bindings[idx].type = type;
    snprintf(sc->mouse_bindings[idx].exec_cmd, sizeof(sc->mouse_bindings[idx].exec_cmd),
             "%s", cmd ? cmd : "");
}

static void shortcuts_init_mouse_defaults(ShortcutConfig *sc) {
    sc->mouse_count = 0;
    shortcuts_set_mouse(sc, Mod4Mask, Button1, SHORTCUT_ACT_MOVE_WINDOW, NULL);
    shortcuts_set_mouse(sc, Mod4Mask, Button3, SHORTCUT_ACT_RESIZE_WINDOW, NULL);
}

void shortcuts_init_defaults(ShortcutConfig *sc) {
    if (!sc) return;
    sc->count = 0;
    shortcuts_init_mouse_defaults(sc);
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

        unsigned int mods = 0;
        int is_mouse = 0;
        KeySym sym = NoSymbol;
        unsigned int button = 0;
        if (!parse_combo_target(combo, &mods, &is_mouse, &sym, &button)) continue;
        ShortcutActionType type;
        int target_ws = 0;
        char cmd[MAX_EXEC_CMD];
        if (!parse_action(action, &type, &target_ws, cmd, sizeof(cmd))) continue;
        if (is_mouse) {
            shortcuts_set_mouse(sc, mods, button, type, cmd);
        } else {
            shortcuts_set(sc, mods, sym, type, target_ws, cmd);
        }
    }
    fclose(f);

    if (sc->mouse_count == 0) {
        shortcuts_init_mouse_defaults(sc);
    }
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
        /* Alt+Tab bindings are grabbed conditionally by actions.c. */
        if (t == SHORTCUT_ACT_ALTTAB_NEXT || t == SHORTCUT_ACT_ALTTAB_SAME_APP) {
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

const MouseBinding *shortcuts_match_mouse(const ShortcutConfig *sc, unsigned int state, unsigned int button) {
    if (!sc) return NULL;
    unsigned int mods = state & RELEVANT_MODS;
    int limit = sc->mouse_count;
    if (limit > MAX_MOUSE_BINDINGS) limit = MAX_MOUSE_BINDINGS;
    for (int i = 0; i < limit; i++) {
        if (sc->mouse_bindings[i].mod_mask == mods && sc->mouse_bindings[i].button == button) {
            return &sc->mouse_bindings[i];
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
    else if (strcasecmp(mtype, "role") == 0) out_rule->match_type = RULE_MATCH_ROLE;
    else return 0;

    if (strlen(mval) >= sizeof(out_rule->match_value)) return 0;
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
                               const char *res_name, const char *title,
                               const char *role) {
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
    case RULE_MATCH_ROLE:
        target = role;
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

int config_rules_match_client_ex(const WindowRuleList *list, const char *res_class,
                                 const char *res_name, const char *title,
                                 const char *role, WindowRule *out_merged) {
    if (out_merged) {
        memset(out_merged, 0, sizeof(*out_merged));
    }
    if (!list || !out_merged) return 0;

    int limit = list->count;
    if (limit > MAX_WINDOW_RULES) limit = MAX_WINDOW_RULES;

    int matched = 0;
    for (int i = 0; i < limit; i++) {
        const WindowRule *r = &list->rules[i];
        if (rule_matches_client(r, res_class, res_name, title, role)) {
            merge_window_rule(out_merged, r);
            matched++;
        }
    }
    return matched;
}

int config_rules_match_client(const WindowRuleList *list, const char *res_class,
                              const char *res_name, const char *title,
                              WindowRule *out_merged) {
    return config_rules_match_client_ex(list, res_class, res_name, title, NULL, out_merged);
}
