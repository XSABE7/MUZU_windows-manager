// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "config_gen.h"

static const char TEMPLATE_SETTINGS[] =
    "# MUZUwm Core Settings (~/.config/muzuwm/settings.conf)\n"
    "# Optional Features (1 = enabled, 0 = disabled)\n"
    "enable_compositor = 1\n"
    "enable_polkit = 1\n"
    "enable_clipboard = 1\n"
    "enable_xdg_autostart = 0\n"
    "\n"
    "# Global Keyboard Layout (language switch shortcut lives in shortcuts.conf as layout_next)\n"
    "keyboard_layouts = us,th\n"
    "layout_switch_option = none\n"
    "\n"
    "# Workspaces & Interaction\n"
    "workspace_count = 4\n"
    "enable_alttab = 1\n"
    "enable_desktop_menu = 1\n"
    "focus_follows_mouse = 1\n"
    "new_window_behavior = float\n"
    "\n"
    "# Default Minimum Window Size (used when an app does not define PMinSize)\n"
    "min_window_width = 100\n"
    "min_window_height = 100\n"
    "window_gap = 0\n"
    "\n"
    "# Theme Settings (borders & window decorations live in b4u.conf)\n"
    "theme_mode = light\n"
    "theme_backend = gtk3\n";

static const char TEMPLATE_SHORTCUTS[] =
    "# MUZUwm Keyboard Shortcuts (~/.config/muzuwm/shortcuts.conf)\n"
    "# Format: MODS+KEY = ACTION\n"
    "# Modifiers: Super, Alt, Ctrl, Shift\n"
    "\n"
    "# --- Window Management ---\n"
    "Super+Left = tile_left\n"
    "Super+Right = tile_right\n"
    "Super+Up = maximize\n"
    "Super+Down = float\n"
    "Super+m = maximize\n"
    "Super+f = fullscreen\n"
    "Super+z = minimize\n"
    "Super+q = close_window\n"
    "Super+x = close_window\n"
    "\n"
    "# --- Mouse Window Actions ---\n"
    "Super+MLEFT = move_window\n"
    "Super+MRIGHT = resize_window\n"
    "\n"
    "# --- Window Switcher (Alt+Tab) ---\n"
    "Alt+Tab = alttab_next\n"
    "Alt+grave = alttab_same_app\n"
    "\n"
    "# --- Window Slots (1-10) ---\n"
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
    "\n"
    "# --- Workspaces ---\n"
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
    "\n"
    "# --- Multi-Monitor ---\n"
    "Super+Alt+Left = monitor_focus_prev\n"
    "Super+Alt+Right = monitor_focus_next\n"
    "Super+Alt+Shift+Left = monitor_move_prev\n"
    "Super+Alt+Shift+Right = monitor_move_next\n"
    "\n"
    "# --- BSP Tree Navigation & Layout (optional; uncomment to enable) ---\n"
    "# Super+h = focus_west\n"
    "# Super+j = focus_south\n"
    "# Super+k = focus_north\n"
    "# Super+l = focus_east\n"
    "# Super+Shift+h = swap_west\n"
    "# Super+Shift+j = swap_south\n"
    "# Super+Shift+k = swap_north\n"
    "# Super+Shift+l = swap_east\n"
    "# Super+r = rotate_cw\n"
    "# Super+Shift+r = rotate_ccw\n"
    "# Super+Ctrl+h = flip_horizontal\n"
    "# Super+Ctrl+v = flip_vertical\n"
    "# Super+equal = balance\n"
    "# Super+Shift+equal = equalize\n"
    "\n"
    "# --- Keyboard Language Layout ---\n"
    "Super+Space = layout_next\n"
    "\n"
    "# --- Essential Apps ---\n"
    "Super+Return = exec wezterm start --always-new-process || alacritty || xterm\n"
    "Super+b = exec x-www-browser || firefox || google-chrome\n"
    "Super+e = exec thunar || pcmanfm || nautilus || xdg-open \"$HOME\"\n"
    "Super+d = launcher\n"
    "Super+v = exec if command -v copyq >/dev/null 2>&1; then exec copyq toggle; elif command -v xfce4-popup-clipman >/dev/null 2>&1; then exec xfce4-popup-clipman; fi\n"
    "\n"
    "# --- Screenshot & Audio ---\n"
    "Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r -c; elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi\n"
    "Shift+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -f -c; elif command -v flameshot >/dev/null 2>&1; then exec flameshot full -c; fi\n"
    "Alt+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -w -c; fi\n"
    "Super+Print = exec if command -v xfce4-screenshooter >/dev/null 2>&1; then exec xfce4-screenshooter -r; elif command -v flameshot >/dev/null 2>&1; then exec flameshot gui; fi\n"
    "XF86AudioRaiseVolume = exec wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 5%+ || pactl set-sink-volume @DEFAULT_SINK@ +5%\n"
    "XF86AudioLowerVolume = exec wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%- || pactl set-sink-volume @DEFAULT_SINK@ -5%\n"
    "XF86AudioMute = exec wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle || pactl set-sink-mute @DEFAULT_SINK@ toggle\n"
    "\n"
    "# --- Session ---\n"
    "Super+Shift+e = logout\n";

static const char TEMPLATE_RULES[] =
    "# MUZUwm Window Rules:  match_type:match_value = key1=val1, key2=val2, ...\n"
    "# match_type: class | instance | title\n"
    "# keys: workspace (1..N), mode (float|tile), sticky (0|1), layer (normal|above|below),\n"
    "#       border (0|1), fullscreen (0|1), center (0|1), focus (0|1), size (WxH)\n"
    "#\n"
    "# class:Gimp = workspace=2, mode=float, center=1\n"
    "# class:pavucontrol = mode=float, center=1, size=720x520\n"
    "# class:Picture-in-Picture = mode=float, sticky=1, layer=above\n"
    "# instance:scratchterm = mode=float, center=1, size=900x540\n"
    "# class:Xfce4-appfinder = mode=float, center=1, size=620x420\n"
    "# class:Xfce4-screenshooter = mode=float, center=1\n"
    "# class:Xfce4-clipman = mode=float, center=1\n"
    "# class:copyq = mode=float, center=1, size=600x450\n";

static const char TEMPLATE_B4U[] =
    "# MUZUwm Border & Decoration Theme Configuration (~/.config/muzuwm/b4u.conf)\n"
    "enabled_border = 0\n"
    "width = 1\n"
    "focus_color = #4a4a4a\n"
    "unfocus_color = #b8b8b8\n"
    "# if no color code is NaN and it no show anything\n"
    "windowdeco = 0\n"
    "# 0 is no 1 windows like on right side 2 is mac left\n"
    "resize_border = 0\n"
    "# 0..16 px clickable resize grip border (works without Super)\n";

typedef struct {
    ConfigGenTarget flag;
    const char *name;
    const char *filename;
    const char *tmpl;
} ConfigGenEntry;

static const ConfigGenEntry CONFIG_ENTRIES[] = {
    { CONFIG_GEN_SETTINGS,  "settings",  "settings.conf",  TEMPLATE_SETTINGS  },
    { CONFIG_GEN_SHORTCUTS, "shortcuts", "shortcuts.conf", TEMPLATE_SHORTCUTS },
    { CONFIG_GEN_RULES,     "rules",     "rules.conf",     TEMPLATE_RULES     },
    { CONFIG_GEN_B4U,       "b4u",       "b4u.conf",       TEMPLATE_B4U       },
};

const char *config_gen_template(ConfigGenTarget single_target) {
    size_t count = sizeof(CONFIG_ENTRIES) / sizeof(CONFIG_ENTRIES[0]);
    for (size_t i = 0; i < count; i++) {
        if (CONFIG_ENTRIES[i].flag == single_target) {
            return CONFIG_ENTRIES[i].tmpl;
        }
    }
    return NULL;
}

int config_gen_parse_target(const char *name, ConfigGenTarget *out) {
    if (!name || !out || name[0] == '\0') return 0;
    if (strcmp(name, "all") == 0) {
        *out = CONFIG_GEN_ALL;
        return 1;
    }
    size_t count = sizeof(CONFIG_ENTRIES) / sizeof(CONFIG_ENTRIES[0]);
    for (size_t i = 0; i < count; i++) {
        if (strcmp(name, CONFIG_ENTRIES[i].name) == 0) {
            *out = CONFIG_ENTRIES[i].flag;
            return 1;
        }
    }
    return 0;
}

static int ensure_dir_recursive(const char *dir) {
    struct stat st;
    if (stat(dir, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 0 : -1;
    }

    char buf[1024];
    int n = snprintf(buf, sizeof(buf), "%s", dir);
    if (n <= 0 || (size_t)n >= sizeof(buf)) return -1;

    /* Strip trailing slashes except root "/" */
    size_t len = (size_t)n;
    while (len > 1 && buf[len - 1] == '/') {
        buf[--len] = '\0';
    }

    for (size_t i = 1; i < len; i++) {
        if (buf[i] == '/') {
            buf[i] = '\0';
            if (mkdir(buf, 0700) != 0 && errno != EEXIST) {
                return -1;
            }
            buf[i] = '/';
        }
    }

    if (mkdir(buf, 0700) != 0) {
        if (errno != EEXIST) return -1;
        if (stat(buf, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    }
    return 0;
}

static int write_file_atomic(const char *dir, const char *filename, const char *content, int force) {
    char target_path[1024];
    int n = snprintf(target_path, sizeof(target_path), "%s/%s", dir, filename);
    if (n <= 0 || (size_t)n >= sizeof(target_path)) return -1;

    if (!force) {
        if (access(target_path, F_OK) == 0) {
            return 0;
        }
        if (errno != ENOENT) {
            return -1;
        }
    }

    char tmp_path[1024];
    n = snprintf(tmp_path, sizeof(tmp_path), "%s/.%s.tmp.XXXXXX", dir, filename);
    if (n <= 0 || (size_t)n >= sizeof(tmp_path)) return -1;

    int fd = mkstemp(tmp_path);
    if (fd < 0) return -1;

    if (fchmod(fd, 0600) != 0) {
        close(fd);
        unlink(tmp_path);
        return -1;
    }

    size_t len = strlen(content);
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, content + off, len - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            close(fd);
            unlink(tmp_path);
            return -1;
        }
        off += (size_t)w;
    }

    if (close(fd) != 0) {
        unlink(tmp_path);
        return -1;
    }

    if (rename(tmp_path, target_path) != 0) {
        unlink(tmp_path);
        return -1;
    }
    return 0;
}

int config_gen_write_defaults(const char *dir, ConfigGenTarget targets, int force) {
    if (!dir || dir[0] == '\0') return -1;
    if ((targets & ~CONFIG_GEN_ALL) != 0) return -1;
    if (targets == CONFIG_GEN_NONE) return 0;

    if (ensure_dir_recursive(dir) != 0) return -1;

    size_t count = sizeof(CONFIG_ENTRIES) / sizeof(CONFIG_ENTRIES[0]);
    for (size_t i = 0; i < count; i++) {
        if (targets & CONFIG_ENTRIES[i].flag) {
            if (write_file_atomic(dir, CONFIG_ENTRIES[i].filename,
                                  CONFIG_ENTRIES[i].tmpl, force) != 0) {
                return -1;
            }
        }
    }
    return 0;
}
