// this for MUZU made in 2027-01-02 by peachyx86SABE7

#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#ifdef __GLIBC__
#include <malloc.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include "config_gen.h"
#include "config_rules.h"
#include "i18n.h"
#include "obrender/render.h"
#include "obrender/theme.h"
#include "str_util.h"

#ifndef MUZUWM_THEMES_DIR
#define MUZUWM_THEMES_DIR "/usr/local/share/muzuwm/themes"
#endif

#define WIN_W 780
#define WIN_H 520
#define OUTER_PAD 8
#define TREE_W 210
#define PANE_GAP 8
#define BOTTOM_H 32
#define TREE_ROW_H 24
#define PANEL_HDR_H 28
#define PANEL_PAD 14
#define FORM_ROW_H 32
#define VAL_OFFSET 240
#define MAX_THEMES 64
#define MAX_SETTINGS 20
#define MAX_VIEW_LINES 256
#define BTN_COUNT 3

typedef enum {
    PAGE_SESSION = 0,
    PAGE_KEYBOARD,
    PAGE_WORKSPACES,
    PAGE_WM_BEHAVIOR,
    PAGE_WM_RULES,
    PAGE_SHORTCUTS,
    PAGE_THEME,
    PAGE_WALLPAPER,
    PAGE_BACKUP,
    PAGE_COUNT
} PageId;

typedef enum {
    KIND_BOOL = 0,
    KIND_ENUM,
    KIND_INT,
    KIND_TEXT,
    KIND_ACTION
} SettingKind;

typedef enum {
    FOCUS_FORM = 0,
    FOCUS_TREE,
    FOCUS_FIND
} FocusArea;

typedef struct {
    const char *id;
    const char *label;
    const char *keywords;
    int page;          /* PageId for leaf, or default PageId for group */
    int parent_idx;    /* -1 for top-level */
    int is_group;
} TreeNode;

typedef struct {
    const char *key;
    const char *label;
    PageId page;
    SettingKind kind;
    int min_val;
    int max_val;
    int step;
    const char *const *options;
    int option_count;
    char value[128];
} SettingItem;

typedef struct {
    Display *dpy;
    int screen;
    Window root;
    Window win;
    Atom wm_delete;
    Atom reload_atom;
    RrInstance *inst;
    RrFont *font;
    RrFont *font_bold;
    RrTheme *theme;

    int group_expanded[12];
    int visible_nodes[12];
    int visible_count;
    PageId current_page;
    int selected_row;      /* index within current page's visible rows */
    int scroll_offset;     /* for rules/shortcuts viewer */
    int hover_tree;
    int hover_row;
    int hover_btn;         /* 0=OK, 1=Cancel, 2=Apply, 3=Find */
    FocusArea focus;
    int dirty;

    char find_query[64];
    char status[256];

    SettingItem items[MAX_SETTINGS];
    int item_count;
    int page_item_idx[MAX_SETTINGS];
    int page_item_count;

    char view_lines[MAX_VIEW_LINES][160];
    int view_line_count;

    char theme_names[MAX_THEMES][64];
    const char *theme_ptrs[MAX_THEMES];
    int theme_count;

    char config_dir[512];
    char settings_path[640];
    char rules_path[640];
    char shortcuts_path[640];
    char wallpaper_path[640];

    /* Cached geometry */
    int tree_x, tree_y, tree_w, tree_h;
    int panel_x, panel_y, panel_w, panel_h;
    int find_x, find_y, find_w, find_h;
    int find_btn_x, find_btn_w;
    int btn_x[BTN_COUNT], btn_w[BTN_COUNT], btn_y, btn_h;
} SettingsApp;

static const TreeNode TREE_NODES[] = {
    { "general_group",    N_("General"),          "general session polkit clipboard autostart compositor keyboard workspace", PAGE_SESSION,     -1, 1 },
    { "session",          N_("Session"),          "session compositor picom polkit clipboard xdg autostart animation animations preset", PAGE_SESSION,      0, 0 },
    { "keyboard",         N_("Keyboard"),         "keyboard layout xkb us th switch super space",                             PAGE_KEYBOARD,     0, 0 },
    { "workspaces",       N_("Workspaces"),       "workspace count alttab desktop menu right click",                          PAGE_WORKSPACES,   0, 0 },
    { "wm_group",         N_("Window Manager"),   "window manager behavior tiling rules keybindings shortcuts bsp float",     PAGE_WM_BEHAVIOR, -1, 1 },
    { "wm_behavior",      N_("Behavior"),         "new window behavior float tile focus follows mouse minimum size gap",      PAGE_WM_BEHAVIOR,  4, 0 },
    { "wm_rules",         N_("Window Rules"),     "rules conf class instance title sticky above below border center",         PAGE_WM_RULES,     4, 0 },
    { "shortcuts",        N_("Keybindings"),      "shortcuts keybindings hotkeys bsp mleft mright focus swap rotate flip",    PAGE_SHORTCUTS,    4, 0 },
    { "appearance_group", N_("Appearance"),       "appearance theme light dark openbox ob ssd borderless titlebar wallpaper", PAGE_THEME,       -1, 1 },
    { "theme",            N_("Theme"),            "theme mode light dark openbox ob ob_theme title_layout titlebar ssd",      PAGE_THEME,        8, 0 },
    { "wallpaper",        N_("Wallpaper"),        "wallpaper background image png jpg",                                       PAGE_WALLPAPER,    8, 0 },
    { "backup",           N_("Backup & Restore"), "backup restore reset defaults settings rules shortcuts",                   PAGE_BACKUP,      -1, 0 },
};
#define TREE_NODE_COUNT ((int)(sizeof(TREE_NODES) / sizeof(TREE_NODES[0])))

static const char *const PAGE_TITLES[PAGE_COUNT] = {
    N_("Session"), N_("Keyboard"), N_("Workspaces"), N_("Window Manager Behavior"),
    N_("Window Rules"), N_("Keybindings"), N_("Theme"), N_("Wallpaper"), N_("Backup & Restore")
};

static const char *const OPT_BEHAVIOR[] = { "float", "tile" };
static const char *const OPT_THEME_MODE[] = { "light", "dark" };
static const char *const OPT_ANIM_PRESET[] = { "hyprland", "subtle", "snappy", "off" };
static const char *const OPT_LAYOUT_OPT[] = {
    "none", "super_space", "alt_shift", "caps_toggle", "ctrl_shift"
};
/* Exact visual order matching old Python UI: OK | Cancel | Apply */
static const char *const BTN_LABELS[BTN_COUNT] = { N_("OK"), N_("Cancel"), N_("Apply") };

static PageId resolve_category_arg(const char *arg) {
    if (!arg || arg[0] == '\0') return PAGE_WM_BEHAVIOR;
    static const struct { const char *alias; PageId page; } aliases[] = {
        { "general", PAGE_SESSION }, { "session", PAGE_SESSION },
        { "keyboard", PAGE_KEYBOARD }, { "workspaces", PAGE_WORKSPACES },
        { "window manager", PAGE_WM_BEHAVIOR }, { "window-manager", PAGE_WM_BEHAVIOR },
        { "wm", PAGE_WM_BEHAVIOR }, { "behavior", PAGE_WM_BEHAVIOR },
        { "rules", PAGE_WM_RULES }, { "window rules", PAGE_WM_RULES },
        { "tiling", PAGE_SHORTCUTS }, { "shortcuts", PAGE_SHORTCUTS },
        { "keybindings", PAGE_SHORTCUTS }, { "appearance", PAGE_THEME },
        { "theme", PAGE_THEME }, { "wallpaper", PAGE_WALLPAPER },
        { "backup", PAGE_BACKUP },
    };
    for (size_t i = 0; i < sizeof(aliases) / sizeof(aliases[0]); i++) {
        if (strcasecmp(arg, aliases[i].alias) == 0) return aliases[i].page;
    }
    return PAGE_WM_BEHAVIOR;
}

static int cmp_theme_names(const void *a, const void *b) {
    return strcasecmp((const char *)a, (const char *)b);
}

static void add_theme_if_new(SettingsApp *app, const char *name) {
    if (!name || name[0] == '\0' || app->theme_count >= MAX_THEMES) return;
    for (int i = 0; i < app->theme_count; i++) {
        if (strcmp(app->theme_names[i], name) == 0) return;
    }
    snprintf(app->theme_names[app->theme_count], sizeof(app->theme_names[0]), "%s", name);
    app->theme_count++;
}

static void scan_theme_dir(SettingsApp *app, const char *dir_path) {
    if (!dir_path || dir_path[0] == '\0') return;
    DIR *dir = opendir(dir_path);
    if (!dir) return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && app->theme_count < MAX_THEMES) {
        if (ent->d_name[0] == '.') continue;
        char rc[768];
        int n = snprintf(rc, sizeof(rc), "%s/%s/openbox-3/themerc", dir_path, ent->d_name);
        if (n > 0 && (size_t)n < sizeof(rc) && access(rc, R_OK) == 0) {
            add_theme_if_new(app, ent->d_name);
        }
    }
    closedir(dir);
}

static void scan_themes(SettingsApp *app) {
    app->theme_count = 0;
    const char *dirs[] = {
        "themes", MUZUWM_THEMES_DIR,
        "/usr/local/share/muzuwm/themes", "/usr/share/muzuwm/themes", NULL
    };
    for (int i = 0; dirs[i]; i++) scan_theme_dir(app, dirs[i]);
    if (app->theme_count == 0) {
        add_theme_if_new(app, "Clearlooks-3.4");
    } else {
        qsort(app->theme_names, (size_t)app->theme_count, sizeof(app->theme_names[0]), cmp_theme_names);
    }
    for (int i = 0; i < app->theme_count; i++) app->theme_ptrs[i] = app->theme_names[i];
}

static void rebuild_visible_tree(SettingsApp *app) {
    app->visible_count = 0;
    for (int i = 0; i < TREE_NODE_COUNT; i++) {
        int p = TREE_NODES[i].parent_idx;
        if (p < 0 || app->group_expanded[p]) {
            app->visible_nodes[app->visible_count++] = i;
        }
    }
}

static void load_view_file(SettingsApp *app, const char *path) {
    app->view_line_count = 0;
    if (!path || path[0] == '\0') return;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof(line), f) && app->view_line_count < MAX_VIEW_LINES) {
        file_discard_rest_of_line(f, line);
        char *t = str_trim_inplace(line);
        if (t[0] == '\0' || t[0] == '#') continue;
        snprintf(app->view_lines[app->view_line_count++],
                 sizeof(app->view_lines[0]), "%s", t);
    }
    fclose(f);
}

static void rebuild_page_items(SettingsApp *app) {
    app->page_item_count = 0;
    app->scroll_offset = 0;
    for (int i = 0; i < app->item_count; i++) {
        if (app->items[i].page == app->current_page) {
            app->page_item_idx[app->page_item_count++] = i;
        }
    }
    if (app->selected_row >= app->page_item_count) app->selected_row = 0;
    if (app->current_page == PAGE_WM_RULES) {
        load_view_file(app, app->rules_path);
    } else if (app->current_page == PAGE_SHORTCUTS) {
        load_view_file(app, app->shortcuts_path);
    }
}

static void select_page(SettingsApp *app, PageId page) {
    if ((int)page < 0 || (int)page >= PAGE_COUNT) return;
    app->current_page = page;
    app->selected_row = 0;
    for (int i = 0; i < TREE_NODE_COUNT; i++) {
        if (!TREE_NODES[i].is_group && TREE_NODES[i].page == (int)page && TREE_NODES[i].parent_idx >= 0) {
            app->group_expanded[TREE_NODES[i].parent_idx] = 1;
        }
    }
    rebuild_visible_tree(app);
    rebuild_page_items(app);
}

static void add_item(SettingsApp *app, PageId page, const char *key, const char *label,
                     SettingKind kind, const char *def, int min_v, int max_v, int step,
                     const char *const *opts, int opt_count) {
    if (app->item_count >= MAX_SETTINGS) return;
    SettingItem *it = &app->items[app->item_count++];
    memset(it, 0, sizeof(*it));
    it->page = page;
    it->key = key;
    it->label = label;
    it->kind = kind;
    it->min_val = min_v;
    it->max_val = max_v;
    it->step = step;
    it->options = opts;
    it->option_count = opt_count;

    if (kind == KIND_ACTION) {
        snprintf(it->value, sizeof(it->value), "%s", def ? def : "");
        return;
    }
    char buf[128] = {0};
    if (config_get_setting(key, buf, sizeof(buf)) && buf[0] != '\0') {
        snprintf(it->value, sizeof(it->value), "%s", buf);
    } else {
        snprintf(it->value, sizeof(it->value), "%s", def ? def : "");
    }
}

static void load_settings(SettingsApp *app) {
    config_rules_ensure_files();
    if (config_resolve_muzu_dir(getenv("XDG_CONFIG_HOME"), getenv("HOME"),
                                app->config_dir, sizeof(app->config_dir))) {
        snprintf(app->settings_path, sizeof(app->settings_path), "%s/settings.conf", app->config_dir);
        snprintf(app->rules_path, sizeof(app->rules_path), "%s/rules.conf", app->config_dir);
        snprintf(app->shortcuts_path, sizeof(app->shortcuts_path), "%s/shortcuts.conf", app->config_dir);
        snprintf(app->wallpaper_path, sizeof(app->wallpaper_path), "%s/wallpaper.png", app->config_dir);
    }
    scan_themes(app);
    app->item_count = 0;

    // Session
    add_item(app, PAGE_SESSION,    "enable_compositor",    _("Compositor (picom)"),       KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_SESSION,    "enable_animations",    _("Animations"),               KIND_BOOL, "1",        0, 1, 1, NULL,            0);
    add_item(app, PAGE_SESSION,    "animation_preset",     _("Animation preset"),         KIND_ENUM, "hyprland", 0, 0, 0, OPT_ANIM_PRESET, 4);
    add_item(app, PAGE_SESSION,    "enable_polkit",        _("Polkit agent"),             KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_SESSION,    "enable_clipboard",     _("Clipboard daemon"),         KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_SESSION,    "enable_xdg_autostart", _("XDG autostart"),            KIND_BOOL, "0", 0, 1, 1, NULL, 0);
    // Keyboard
    add_item(app, PAGE_KEYBOARD,   "keyboard_layouts",     _("Keyboard layouts"),         KIND_TEXT, "us,th", 0, 0, 0, NULL, 0);
    add_item(app, PAGE_KEYBOARD,   "layout_switch_option", _("Layout switch option"),     KIND_ENUM, "none", 0, 0, 0, OPT_LAYOUT_OPT, 5);
    // Workspaces
    add_item(app, PAGE_WORKSPACES, "workspace_count",      _("Workspace count"),          KIND_INT,  "4", 1, 12, 1, NULL, 0);
    add_item(app, PAGE_WORKSPACES, "enable_alttab",        _("Alt+Tab switcher"),         KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_WORKSPACES, "enable_desktop_menu",  _("Desktop right-click menu"), KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    // Window Manager -> Behavior
    add_item(app, PAGE_WM_BEHAVIOR, "new_window_behavior", _("New window behavior"),      KIND_ENUM, "float", 0, 0, 0, OPT_BEHAVIOR, 2);
    add_item(app, PAGE_WM_BEHAVIOR, "focus_follows_mouse", _("Focus follows mouse"),      KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_WM_BEHAVIOR, "min_window_width",    _("Min window width"),         KIND_INT,  "100", 50, 1920, 10, NULL, 0);
    add_item(app, PAGE_WM_BEHAVIOR, "min_window_height",   _("Min window height"),        KIND_INT,  "100", 50, 1080, 10, NULL, 0);
    add_item(app, PAGE_WM_BEHAVIOR, "window_gap",          _("Window gap (px)"),          KIND_INT,  "0", 0, 64, 2, NULL, 0);
    // Appearance -> Theme
    add_item(app, PAGE_THEME,      "theme_mode",           _("Palette mode"),             KIND_ENUM, "light", 0, 0, 0, OPT_THEME_MODE, 2);
    add_item(app, PAGE_THEME,      "enable_ssd",           _("Window borders (SSD)"),     KIND_BOOL, "1", 0, 1, 1, NULL, 0);
    add_item(app, PAGE_THEME,      "ob_theme",             _("Openbox theme"),            KIND_ENUM, "Clearlooks-3.4", 0, 0, 0, app->theme_ptrs, app->theme_count);
    add_item(app, PAGE_THEME,      "title_layout",         _("Title layout (NLIMCDS)"),   KIND_TEXT, "NLIMC", 0, 0, 0, NULL, 0);

    rebuild_page_items(app);
}

static int validate_item_text(const SettingItem *it) {
    if (it->value[0] == '\0') return 0;
    if (strcmp(it->key, "title_layout") == 0) {
        for (size_t i = 0; it->value[i]; i++) {
            if (!strchr("NLIMCDS", (char)toupper((unsigned char)it->value[i]))) return 0;
        }
        return 1;
    }
    if (strcmp(it->key, "keyboard_layouts") == 0) {
        for (size_t i = 0; it->value[i]; i++) {
            unsigned char c = (unsigned char)it->value[i];
            if (!(isalnum(c) || strchr("_,:+-", c))) return 0;
        }
        return 1;
    }
    return 1;
}

static const char *find_item_value(const SettingsApp *app, const char *key) {
    for (int i = 0; i < app->item_count; i++) {
        if (strcmp(app->items[i].key, key) == 0) return app->items[i].value;
    }
    return NULL;
}

static int save_settings(SettingsApp *app) {
    if (app->settings_path[0] == '\0') return 0;
    for (int i = 0; i < app->item_count; i++) {
        if (app->items[i].kind == KIND_TEXT && !validate_item_text(&app->items[i])) {
            snprintf(app->status, sizeof(app->status), _("Invalid value for %s"), app->items[i].key);
            return 0;
        }
    }

    char tmp[680];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp.XXXXXX", app->settings_path);
    if (n <= 0 || (size_t)n >= sizeof(tmp)) return 0;

    int fd = mkstemp(tmp);
    if (fd < 0) {
        snprintf(app->status, sizeof(app->status), _("Save failed: %s"), strerror(errno));
        return 0;
    }
    fchmod(fd, 0644);
    FILE *out = fdopen(fd, "w");
    if (!out) {
        close(fd);
        unlink(tmp);
        return 0;
    }

    int written[MAX_SETTINGS] = {0};
    FILE *in = fopen(app->settings_path, "r");
    if (in) {
        char line[512];
        while (fgets(line, sizeof(line), in)) {
            char copy[512];
            snprintf(copy, sizeof(copy), "%s", line);
            char *t = str_trim_inplace(copy);
            int replaced = 0;
            if (t[0] != '\0' && t[0] != '#') {
                char *eq = strchr(t, '=');
                if (eq) {
                    *eq = '\0';
                    char *k = str_trim_inplace(t);
                    for (int i = 0; i < app->item_count; i++) {
                        if (strcmp(k, app->items[i].key) == 0) {
                            fprintf(out, "%s = %s\n", app->items[i].key, app->items[i].value);
                            written[i] = 1;
                            replaced = 1;
                            break;
                        }
                    }
                }
            }
            if (!replaced) {
                fputs(line, out);
                size_t len = strlen(line);
                if (len == 0 || line[len - 1] != '\n') fputc('\n', out);
            }
        }
        fclose(in);
    } else {
        fprintf(out, "# MUZUwm Core Settings\n");
    }

    for (int i = 0; i < app->item_count; i++) {
        if (!written[i]) {
            fprintf(out, "%s = %s\n", app->items[i].key, app->items[i].value);
        }
    }

    if (fflush(out) != 0 || fsync(fileno(out)) != 0 || fclose(out) != 0) {
        unlink(tmp);
        snprintf(app->status, sizeof(app->status), "%s", _("Write error"));
        return 0;
    }
    if (rename(tmp, app->settings_path) != 0) {
        unlink(tmp);
        snprintf(app->status, sizeof(app->status), "%s", _("Rename failed"));
        return 0;
    }
    return 1;
}

static void notify_wm_reload(SettingsApp *app) {
    if (!app->dpy || app->root == None || app->reload_atom == None) return;
    static unsigned long seq = 0;
    seq++;
    XChangeProperty(app->dpy, app->root, app->reload_atom, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)&seq, 1);
    XFlush(app->dpy);
}

static int is_bool_on(const char *v) {
    return (v && (strcmp(v, "1") == 0 || strcasecmp(v, "true") == 0 ||
                  strcasecmp(v, "yes") == 0 || strcasecmp(v, "on") == 0));
}

static void adjust_item(SettingsApp *app, SettingItem *it, int delta) {
    if (it->kind == KIND_BOOL) {
        snprintf(it->value, sizeof(it->value), "%d", is_bool_on(it->value) ? 0 : 1);
    } else if (it->kind == KIND_INT) {
        int cur = atoi(it->value) + delta * it->step;
        if (cur < it->min_val) cur = it->min_val;
        if (cur > it->max_val) cur = it->max_val;
        snprintf(it->value, sizeof(it->value), "%d", cur);
    } else if (it->kind == KIND_ENUM && it->option_count > 0) {
        int idx = 0;
        for (int i = 0; i < it->option_count; i++) {
            if (strcmp(it->value, it->options[i]) == 0) { idx = i; break; }
        }
        idx = (idx + (delta >= 0 ? 1 : -1) + it->option_count) % it->option_count;
        snprintf(it->value, sizeof(it->value), "%s", it->options[idx]);
    } else {
        return;
    }
    app->dirty = 1;
    app->status[0] = '\0';
}

static void reload_ob_theme(SettingsApp *app) {
    const char *ob_name = find_item_value(app, "ob_theme");
    if (!ob_name || ob_name[0] == '\0') ob_name = "Clearlooks-3.4";
    RrTheme *next = RrThemeNew(app->inst, ob_name, TRUE,
                               app->font_bold, app->font,
                               app->font_bold, app->font,
                               app->font_bold, app->font);
    if (!next) return;
    if (app->theme) RrThemeFree(app->theme);
    app->theme = next;
    if (app->win != None && app->theme->menu_border_color) {
        XSetWindowBorder(app->dpy, app->win, RrColorPixel(app->theme->menu_border_color));
    }
}

static int apply_changes(SettingsApp *app) {
    if (!save_settings(app)) return 0;
    app->dirty = 0;
    reload_ob_theme(app);
    notify_wm_reload(app);
    snprintf(app->status, sizeof(app->status), "%s", _("Saved & reloaded"));
    return 1;
}

static void run_find(SettingsApp *app) {
    if (app->find_query[0] == '\0') {
        snprintf(app->status, sizeof(app->status), "%s", _("Type a keyword to find"));
        return;
    }
    for (int i = 0; i < TREE_NODE_COUNT; i++) {
        if (TREE_NODES[i].is_group) continue;
        const char *loc_label = _(TREE_NODES[i].label);
        if (strcasestr(TREE_NODES[i].label, app->find_query) ||
            strcasestr(loc_label, app->find_query) ||
            strcasestr(TREE_NODES[i].keywords, app->find_query)) {
            select_page(app, (PageId)TREE_NODES[i].page);
            snprintf(app->status, sizeof(app->status), _("Found: %s"), loc_label);
            return;
        }
    }
    snprintf(app->status, sizeof(app->status), _("No match for '%s'"), app->find_query);
}

static void trigger_page_action(SettingsApp *app) {
    if (app->current_page == PAGE_WALLPAPER) {
        if (unlink(app->wallpaper_path) == 0 || errno == ENOENT) {
            snprintf(app->status, sizeof(app->status), "%s", _("Wallpaper cleared"));
        } else {
            snprintf(app->status, sizeof(app->status), _("Clear failed: %s"), strerror(errno));
        }
    } else if (app->current_page == PAGE_BACKUP) {
        if (app->config_dir[0] != '\0' &&
            config_gen_write_defaults(app->config_dir, CONFIG_GEN_ALL, 1) == 0) {
            load_settings(app);
            app->dirty = 0;
            reload_ob_theme(app);
            notify_wm_reload(app);
            snprintf(app->status, sizeof(app->status), "%s", _("Defaults restored & reloaded"));
        } else {
            snprintf(app->status, sizeof(app->status), "%s", _("Reset failed"));
        }
    }
}

static void compute_layout(SettingsApp *app) {
    app->tree_x = OUTER_PAD;
    app->tree_y = OUTER_PAD;
    app->tree_w = TREE_W;
    app->tree_h = WIN_H - OUTER_PAD * 3 - BOTTOM_H;

    app->panel_x = app->tree_x + app->tree_w + PANE_GAP;
    app->panel_y = OUTER_PAD;
    app->panel_w = WIN_W - app->panel_x - OUTER_PAD;
    app->panel_h = app->tree_h;

    int by = WIN_H - OUTER_PAD - BOTTOM_H;
    app->btn_h = 26;
    app->btn_y = by + (BOTTOM_H - app->btn_h) / 2;

    app->find_x = OUTER_PAD;
    app->find_y = app->btn_y;
    app->find_w = 150;
    app->find_h = app->btn_h;
    app->find_btn_x = app->find_x + app->find_w + 6;
    app->find_btn_w = 68;

    int x = WIN_W - OUTER_PAD;
    for (int i = BTN_COUNT - 1; i >= 0; i--) {
        app->btn_w[i] = 76;
        x -= app->btn_w[i];
        app->btn_x[i] = x;
        x -= 6;
    }
}

static void paint_copy(Display *dpy, RrAppearance *a, int w, int h,
                       Pixmap dst, GC gc, int dst_x, int dst_y) {
    if (!a || w <= 0 || h <= 0) return;
    Pixmap oldp = RrPaintPixmap(a, w, h);
    if (a->pixmap != None) {
        XCopyArea(dpy, a->pixmap, dst, gc, 0, 0, (unsigned int)w, (unsigned int)h, dst_x, dst_y);
    }
    if (oldp != None) XFreePixmap(dpy, oldp);
}

static void draw_text_in(Display *dpy, RrAppearance *tx, RrAppearance *parent,
                         int parent_x, int parent_y, const char *str,
                         int w, int h, Pixmap dst, GC gc, int dst_x, int dst_y,
                         RrJustify justify) {
    if (!tx || tx->textures <= 0 || !str || w <= 0 || h <= 0) return;
    tx->surface.parent = parent;
    tx->surface.parentx = parent_x;
    tx->surface.parenty = parent_y;
    tx->texture[0].type = RR_TEXTURE_TEXT;
    tx->texture[0].data.text.string = str;
    tx->texture[0].data.text.maxwidth = w;
    tx->texture[0].data.text.justify = justify;
    paint_copy(dpy, tx, w, h, dst, gc, dst_x, dst_y);
    tx->texture[0].data.text.string = NULL;
}

static void draw_box_border(Display *dpy, Pixmap dst, RrTheme *t, int x, int y, int w, int h) {
    if (t->menu_border_color && w > 1 && h > 1) {
        XDrawRectangle(dpy, dst, RrColorGC(t->menu_border_color),
                       x, y, (unsigned int)(w - 1), (unsigned int)(h - 1));
    }
}

static void draw_button(Display *dpy, Pixmap dst, GC gc, RrTheme *t,
                        int x, int y, int w, int h, const char *label, int hi, int disabled) {
    RrAppearance *bg = hi ? t->a_menu_selected : t->a_menu_title;
    RrAppearance *tx = disabled ? t->a_menu_text_disabled
                                : (hi ? t->a_menu_text_selected : t->a_menu_text_title);
    if (!bg) bg = t->a_menu;
    if (!tx) tx = t->a_menu_text_normal;
    if (bg != t->a_menu) {
        bg->surface.parent = t->a_menu;
        bg->surface.parentx = x;
        bg->surface.parenty = y;
        paint_copy(dpy, bg, w, h, dst, gc, x, y);
    }
    draw_box_border(dpy, dst, t, x, y, w, h);
    int px = (bg != t->a_menu) ? 4 : x + 4;
    int py = (bg != t->a_menu) ? 2 : y + 2;
    draw_text_in(dpy, tx, bg, px, py, label, w - 8, h - 4, dst, gc, x + 4, y + 2, RR_JUSTIFY_CENTER);
}

static void format_val(const SettingItem *it, int active, char *out, size_t out_len) {
    if (it->kind == KIND_BOOL) {
        snprintf(out, out_len, "%s", is_bool_on(it->value) ? _("[x] On") : _("[ ] Off"));
    } else if (it->kind == KIND_ENUM || it->kind == KIND_INT) {
        snprintf(out, out_len, "<  %s  >", it->value);
    } else {
        snprintf(out, out_len, active ? "%s_" : "%s", it->value);
    }
}

static void render_tree(SettingsApp *app, Pixmap canvas, GC gc, RrTheme *t) {
    draw_box_border(app->dpy, canvas, t, app->tree_x, app->tree_y, app->tree_w, app->tree_h);
    for (int v = 0; v < app->visible_count; v++) {
        int idx = app->visible_nodes[v];
        const TreeNode *node = &TREE_NODES[idx];
        int ry = app->tree_y + 4 + v * TREE_ROW_H;
        if (ry + TREE_ROW_H > app->tree_y + app->tree_h - 2) break;

        int is_sel = (!node->is_group && node->page == (int)app->current_page);
        int is_hi = (is_sel || v == app->hover_tree);
        RrAppearance *bg = is_hi ? t->a_menu_selected : t->a_menu_normal;
        RrAppearance *tx = is_hi ? t->a_menu_text_selected : t->a_menu_text_normal;
        if (bg) {
            bg->surface.parent = t->a_menu;
            bg->surface.parentx = app->tree_x + 1;
            bg->surface.parenty = ry;
            paint_copy(app->dpy, bg, app->tree_w - 2, TREE_ROW_H, canvas, gc, app->tree_x + 1, ry);
        }

        char line[128];
        const char *loc_label = _(node->label);
        if (node->is_group) {
            snprintf(line, sizeof(line), "%s %s", app->group_expanded[idx] ? "v" : ">", loc_label);
        } else if (node->parent_idx >= 0) {
            snprintf(line, sizeof(line), "    %s", loc_label);
        } else {
            snprintf(line, sizeof(line), "%s", loc_label);
        }
        RrAppearance *par = (is_hi && bg) ? bg : t->a_menu;
        int px = (is_hi && bg) ? 8 : app->tree_x + 9;
        int py = (is_hi && bg) ? 2 : ry + 2;
        draw_text_in(app->dpy, tx, par, px, py, line, app->tree_w - 18, TREE_ROW_H - 4,
                     canvas, gc, app->tree_x + 9, ry + 2, RR_JUSTIFY_LEFT);
    }
}

static void render_panel_info_page(SettingsApp *app, Pixmap canvas, GC gc, RrTheme *t) {
    int x = app->panel_x + PANEL_PAD;
    int y = app->panel_y + PANEL_HDR_H + PANEL_PAD;
    int w = app->panel_w - 2 * PANEL_PAD;

    if (app->current_page == PAGE_WM_RULES || app->current_page == PAGE_SHORTCUTS) {
        const char *path = (app->current_page == PAGE_WM_RULES) ? app->rules_path : app->shortcuts_path;
        char hdr[700];
        snprintf(hdr, sizeof(hdr), _("File: %s (%d entries, scroll wheel / Up / Down)"), path, app->view_line_count);
        draw_text_in(app->dpy, t->a_menu_text_disabled ? t->a_menu_text_disabled : t->a_menu_text_normal,
                     t->a_menu, x, y, hdr, w, 22, canvas, gc, x, y, RR_JUSTIFY_LEFT);
        y += 28;
        int max_rows = (app->panel_y + app->panel_h - PANEL_PAD - y) / 22;
        for (int r = 0; r < max_rows; r++) {
            int li = app->scroll_offset + r;
            if (li >= app->view_line_count) break;
            draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu,
                         x, y + r * 22, app->view_lines[li], w, 20,
                         canvas, gc, x, y + r * 22, RR_JUSTIFY_LEFT);
        }
        return;
    }

    if (app->current_page == PAGE_WALLPAPER) {
        struct stat sb;
        char info[720];
        if (stat(app->wallpaper_path, &sb) == 0 && S_ISREG(sb.st_mode)) {
            snprintf(info, sizeof(info), _("Current wallpaper: %s (%ld KB)"),
                     app->wallpaper_path, (long)(sb.st_size / 1024));
        } else {
            snprintf(info, sizeof(info), _("No wallpaper set (%s)"), app->wallpaper_path);
        }
        draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu, x, y, info, w, 24,
                     canvas, gc, x, y, RR_JUSTIFY_LEFT);
        draw_button(app->dpy, canvas, gc, t, x, y + 38, 150, 28, _("Clear Wallpaper"),
                    app->hover_row == 0, 0);
        return;
    }

    if (app->current_page == PAGE_BACKUP) {
        char info[600];
        snprintf(info, sizeof(info), _("Config directory: %s"), app->config_dir);
        draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu, x, y, info, w, 24,
                     canvas, gc, x, y, RR_JUSTIFY_LEFT);
        draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu, x, y + 26,
                     _("Reset restores default settings.conf, shortcuts.conf, and rules.conf."),
                     w, 22, canvas, gc, x, y + 26, RR_JUSTIFY_LEFT);
        draw_button(app->dpy, canvas, gc, t, x, y + 60, 176, 28, _("Reset Defaults"),
                    app->hover_row == 0, 0);
    }
}

static void render_panel(SettingsApp *app, Pixmap canvas, GC gc, RrTheme *t) {
    draw_box_border(app->dpy, canvas, t, app->panel_x, app->panel_y, app->panel_w, app->panel_h);
    RrAppearance *hdr = t->a_menu_title ? t->a_menu_title : t->a_menu;
    if (hdr != t->a_menu) {
        hdr->surface.parent = t->a_menu;
        hdr->surface.parentx = app->panel_x + 1;
        hdr->surface.parenty = app->panel_y + 1;
        paint_copy(app->dpy, hdr, app->panel_w - 2, PANEL_HDR_H, canvas, gc,
                   app->panel_x + 1, app->panel_y + 1);
    }
    if (t->menu_sep_color) {
        XFillRectangle(app->dpy, canvas, RrColorGC(t->menu_sep_color),
                       app->panel_x + 1, app->panel_y + PANEL_HDR_H,
                       (unsigned int)(app->panel_w - 2), 1);
    }
    char ptitle[128];
    snprintf(ptitle, sizeof(ptitle), "%s", _(PAGE_TITLES[app->current_page]));
    draw_text_in(app->dpy, t->a_menu_text_title, hdr,
                 (hdr != t->a_menu) ? PANEL_PAD : app->panel_x + PANEL_PAD,
                 (hdr != t->a_menu) ? 4 : app->panel_y + 4,
                 ptitle, app->panel_w - 2 * PANEL_PAD, PANEL_HDR_H - 8,
                 canvas, gc, app->panel_x + PANEL_PAD, app->panel_y + 5, RR_JUSTIFY_LEFT);

    if (app->page_item_count == 0) {
        render_panel_info_page(app, canvas, gc, t);
        return;
    }

    int rx = app->panel_x + PANEL_PAD;
    int rw = app->panel_w - 2 * PANEL_PAD;
    for (int r = 0; r < app->page_item_count; r++) {
        SettingItem *it = &app->items[app->page_item_idx[r]];
        int ry = app->panel_y + PANEL_HDR_H + PANEL_PAD + r * FORM_ROW_H;
        int is_hi = ((app->focus == FOCUS_FORM && r == app->selected_row) || r == app->hover_row);
        RrAppearance *bg = is_hi ? t->a_menu_selected : t->a_menu_normal;
        RrAppearance *tx = is_hi ? t->a_menu_text_selected : t->a_menu_text_normal;
        if (bg) {
            bg->surface.parent = t->a_menu;
            bg->surface.parentx = rx;
            bg->surface.parenty = ry;
            paint_copy(app->dpy, bg, rw, FORM_ROW_H - 4, canvas, gc, rx, ry);
        }
        RrAppearance *par = (is_hi && bg) ? bg : t->a_menu;
        int px_l = (is_hi && bg) ? 8 : rx + 8;
        int py_l = (is_hi && bg) ? 4 : ry + 4;
        draw_text_in(app->dpy, tx, par, px_l, py_l, it->label,
                     VAL_OFFSET - 16, FORM_ROW_H - 12, canvas, gc, rx + 8, ry + 4, RR_JUSTIFY_LEFT);

        char val_buf[160];
        format_val(it, (app->focus == FOCUS_FORM && r == app->selected_row), val_buf, sizeof(val_buf));
        int px_r = (is_hi && bg) ? VAL_OFFSET : rx + VAL_OFFSET;
        draw_text_in(app->dpy, tx, par, px_r, py_l, val_buf,
                     rw - VAL_OFFSET - 8, FORM_ROW_H - 12, canvas, gc,
                     rx + VAL_OFFSET, ry + 4, RR_JUSTIFY_RIGHT);
    }

    if (app->current_page == PAGE_THEME && t->name) {
        char note[192];
        snprintf(note, sizeof(note), _("Active obrender theme: %s"), t->name);
        draw_text_in(app->dpy, t->a_menu_text_disabled ? t->a_menu_text_disabled : t->a_menu_text_normal,
                     t->a_menu, rx + 4, app->panel_y + app->panel_h - 34, note, rw - 8, 22,
                     canvas, gc, rx + 4, app->panel_y + app->panel_h - 34, RR_JUSTIFY_LEFT);
    }
}

static void render(SettingsApp *app) {
    RrTheme *t = app->theme;
    if (!t || !t->a_menu || app->win == None) return;

    Pixmap canvas = XCreatePixmap(app->dpy, app->win, WIN_W, WIN_H, (unsigned int)RrDepth(app->inst));
    if (canvas == None) return;
    GC gc = XCreateGC(app->dpy, canvas, 0, NULL);
    if (!gc) { XFreePixmap(app->dpy, canvas); return; }

    paint_copy(app->dpy, t->a_menu, WIN_W, WIN_H, canvas, gc, 0, 0);
    render_tree(app, canvas, gc, t);
    render_panel(app, canvas, gc, t);

    // Bottom bar: Find entry + Find button + status + OK | Cancel | Apply
    draw_box_border(app->dpy, canvas, t, app->find_x, app->find_y, app->find_w, app->find_h);
    char fbuf[80];
    snprintf(fbuf, sizeof(fbuf), app->focus == FOCUS_FIND ? "%s_" : "%s", app->find_query);
    draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu,
                 app->find_x + 6, app->find_y + 3, fbuf, app->find_w - 12, app->find_h - 6,
                 canvas, gc, app->find_x + 6, app->find_y + 3, RR_JUSTIFY_LEFT);
    draw_button(app->dpy, canvas, gc, t, app->find_btn_x, app->find_y, app->find_btn_w, app->find_h,
                _("Find"), app->hover_btn == 3, 0);

    int status_x = app->find_btn_x + app->find_btn_w + 10;
    int status_w = app->btn_x[0] - status_x - 10;
    if (app->status[0] != '\0' && status_w > 20) {
        draw_text_in(app->dpy, t->a_menu_text_normal, t->a_menu,
                     status_x, app->find_y + 2, app->status, status_w, app->find_h - 4,
                     canvas, gc, status_x, app->find_y + 2, RR_JUSTIFY_LEFT);
    }

    for (int i = 0; i < BTN_COUNT; i++) {
        int disabled = (i == 2 && !app->dirty);
        draw_button(app->dpy, canvas, gc, t, app->btn_x[i], app->btn_y, app->btn_w[i], app->btn_h,
                    _(BTN_LABELS[i]), app->hover_btn == i && !disabled, disabled);
    }

    XSetWindowBackgroundPixmap(app->dpy, app->win, canvas);
    XClearWindow(app->dpy, app->win);
    XFreeGC(app->dpy, gc);
    XFreePixmap(app->dpy, canvas);
    XFlush(app->dpy);
}

static int hit_tree(const SettingsApp *app, int x, int y) {
    if (x < app->tree_x || x >= app->tree_x + app->tree_w) return -1;
    int rel = y - (app->tree_y + 4);
    if (rel < 0) return -1;
    int v = rel / TREE_ROW_H;
    return (v < app->visible_count) ? v : -1;
}

static int hit_form_row(const SettingsApp *app, int x, int y) {
    int rx = app->panel_x + PANEL_PAD;
    int rw = app->panel_w - 2 * PANEL_PAD;
    if (x < rx || x >= rx + rw) return -1;
    int top = app->panel_y + PANEL_HDR_H + PANEL_PAD;
    if (app->page_item_count > 0) {
        int rel = y - top;
        if (rel < 0) return -1;
        int r = rel / FORM_ROW_H;
        return (r < app->page_item_count) ? r : -1;
    }
    if (app->current_page == PAGE_WALLPAPER && x <= rx + 150 && y >= top + 38 && y < top + 66) return 0;
    if (app->current_page == PAGE_BACKUP && x <= rx + 176 && y >= top + 60 && y < top + 88) return 0;
    return -1;
}

static int hit_btn(const SettingsApp *app, int x, int y) {
    if (y < app->btn_y || y >= app->btn_y + app->btn_h) return -1;
    if (x >= app->find_btn_x && x < app->find_btn_x + app->find_btn_w) return 3;
    for (int i = 0; i < BTN_COUNT; i++) {
        if (x >= app->btn_x[i] && x < app->btn_x[i] + app->btn_w[i]) return i;
    }
    return -1;
}

static int hit_find(const SettingsApp *app, int x, int y) {
    return (x >= app->find_x && x < app->find_x + app->find_w &&
            y >= app->find_y && y < app->find_y + app->find_h);
}

int main(int argc, char **argv) {
#ifdef __GLIBC__
    mallopt(M_ARENA_MAX, 1);
#endif
    muzu_i18n_init(MUZUWM_LOCALE_DIR);
    const char *cat_arg = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: muzuwm-settings [--category PAGE] [--list-categories]\n");
            return 0;
        } else if (strcmp(argv[i], "--list-categories") == 0) {
            for (int n = 0; n < TREE_NODE_COUNT; n++) {
                if (!TREE_NODES[n].is_group) printf("%s\n", TREE_NODES[n].id);
            }
            return 0;
        } else if (strcmp(argv[i], "--category") == 0 && i + 1 < argc) {
            cat_arg = argv[++i];
        } else if (strncmp(argv[i], "--category=", 11) == 0) {
            cat_arg = argv[i] + 11;
        }
    }

    SettingsApp app;
    memset(&app, 0, sizeof(app));
    app.hover_tree = -1;
    app.hover_row = -1;
    app.hover_btn = -1;
    for (int i = 0; i < TREE_NODE_COUNT; i++) app.group_expanded[i] = 1;
    load_settings(&app);
    select_page(&app, resolve_category_arg(cat_arg));
    compute_layout(&app);

    app.dpy = XOpenDisplay(NULL);
    if (!app.dpy) {
        fprintf(stderr, "muzuwm-settings: DISPLAY is not set or cannot open X11 display.\n");
        return 1;
    }
    app.screen = DefaultScreen(app.dpy);
    app.root = RootWindow(app.dpy, app.screen);
    app.wm_delete = XInternAtom(app.dpy, "WM_DELETE_WINDOW", False);
    app.reload_atom = XInternAtom(app.dpy, "_MUZU_RELOAD_SETTINGS", False);

    app.inst = RrInstanceNew(app.dpy, app.screen);
    if (!app.inst) {
        fprintf(stderr, "muzuwm-settings: failed to initialize obrender.\n");
        XCloseDisplay(app.dpy);
        return 1;
    }
    app.font = RrFontOpen(app.inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    app.font_bold = RrFontOpen(app.inst, "Sans", 10, RR_FONTWEIGHT_BOLD, RR_FONTSLANT_NORMAL);
    reload_ob_theme(&app);
    if (!app.theme) {
        fprintf(stderr, "muzuwm-settings: failed to load Openbox theme.\n");
        if (app.font) RrFontClose(app.font);
        if (app.font_bold) RrFontClose(app.font_bold);
        RrInstanceFree(app.inst);
        XCloseDisplay(app.dpy);
        return 1;
    }

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.colormap = RrColormap(app.inst);
    attrs.border_pixel = app.theme->menu_border_color ? RrColorPixel(app.theme->menu_border_color) : BlackPixel(app.dpy, app.screen);
    attrs.background_pixel = app.theme->menu_color ? RrColorPixel(app.theme->menu_color) : WhitePixel(app.dpy, app.screen);
    attrs.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | PointerMotionMask | LeaveWindowMask;

    app.win = XCreateWindow(app.dpy, app.root, 120, 120, WIN_W, WIN_H, 1,
                            RrDepth(app.inst), InputOutput, RrVisual(app.inst),
                            CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &attrs);
    const char *win_title = _("MUZUwm Settings");
    XStoreName(app.dpy, app.win, win_title);
    Atom net_wm_name = XInternAtom(app.dpy, "_NET_WM_NAME", False);
    Atom utf8_string = XInternAtom(app.dpy, "UTF8_STRING", False);
    if (net_wm_name != None && utf8_string != None) {
        XChangeProperty(app.dpy, app.win, net_wm_name, utf8_string, 8,
                        PropModeReplace, (const unsigned char *)win_title,
                        (int)strlen(win_title));
    }
    XSetWMProtocols(app.dpy, app.win, &app.wm_delete, 1);

    XSizeHints hints;
    memset(&hints, 0, sizeof(hints));
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = WIN_W;
    hints.min_height = hints.max_height = WIN_H;
    XSetWMNormalHints(app.dpy, app.win, &hints);

    XClassHint ch = { (char *)"muzuwm-settings", (char *)"MUZUwm-Settings" };
    XSetClassHint(app.dpy, app.win, &ch);

    XMapWindow(app.dpy, app.win);
    render(&app);
#ifdef __GLIBC__
    malloc_trim(0);
#endif

    while (1) {
        XEvent ev;
        XNextEvent(app.dpy, &ev);
        if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == app.wm_delete) {
            break;
        } else if (ev.type == Expose && ev.xexpose.count == 0) {
            render(&app);
        } else if (ev.type == LeaveNotify) {
            if (app.hover_tree != -1 || app.hover_row != -1 || app.hover_btn != -1) {
                app.hover_tree = app.hover_row = app.hover_btn = -1;
                render(&app);
            }
        } else if (ev.type == MotionNotify) {
            int ht = hit_tree(&app, ev.xmotion.x, ev.xmotion.y);
            int hr = hit_form_row(&app, ev.xmotion.x, ev.xmotion.y);
            int hb = hit_btn(&app, ev.xmotion.x, ev.xmotion.y);
            if (ht != app.hover_tree || hr != app.hover_row || hb != app.hover_btn) {
                app.hover_tree = ht;
                app.hover_row = hr;
                app.hover_btn = hb;
                render(&app);
            }
        } else if (ev.type == ButtonPress) {
            if (ev.xbutton.button == Button4 || ev.xbutton.button == Button5) {
                if (app.current_page == PAGE_WM_RULES || app.current_page == PAGE_SHORTCUTS) {
                    app.scroll_offset += (ev.xbutton.button == Button4) ? -2 : 2;
                    if (app.scroll_offset < 0) app.scroll_offset = 0;
                    if (app.scroll_offset > app.view_line_count - 1) {
                        app.scroll_offset = app.view_line_count > 0 ? app.view_line_count - 1 : 0;
                    }
                    render(&app);
                }
                continue;
            }
            if (ev.xbutton.button != Button1) continue;

            if (hit_find(&app, ev.xbutton.x, ev.xbutton.y)) {
                app.focus = FOCUS_FIND;
                render(&app);
                continue;
            }
            int hb = hit_btn(&app, ev.xbutton.x, ev.xbutton.y);
            if (hb == 3) {
                run_find(&app);
                render(&app);
                continue;
            } else if (hb == 0) {
                if (!app.dirty || apply_changes(&app)) break;
                render(&app);
                continue;
            } else if (hb == 1) {
                break;
            } else if (hb == 2) {
                if (app.dirty) apply_changes(&app);
                render(&app);
                continue;
            }

            int ht = hit_tree(&app, ev.xbutton.x, ev.xbutton.y);
            if (ht >= 0) {
                app.focus = FOCUS_TREE;
                int idx = app.visible_nodes[ht];
                const TreeNode *node = &TREE_NODES[idx];
                if (node->is_group) {
                    app.group_expanded[idx] = !app.group_expanded[idx];
                    app.current_page = (PageId)node->page;
                    app.selected_row = 0;
                    rebuild_visible_tree(&app);
                    rebuild_page_items(&app);
                } else {
                    select_page(&app, (PageId)node->page);
                }
                render(&app);
                continue;
            }

            int hr = hit_form_row(&app, ev.xbutton.x, ev.xbutton.y);
            if (hr >= 0) {
                app.focus = FOCUS_FORM;
                if (app.page_item_count == 0) {
                    trigger_page_action(&app);
                } else {
                    app.selected_row = hr;
                    SettingItem *it = &app.items[app.page_item_idx[hr]];
                    if (it->kind != KIND_TEXT) {
                        int mid = app.panel_x + PANEL_PAD + VAL_OFFSET +
                                  (app.panel_w - 2 * PANEL_PAD - VAL_OFFSET) / 2;
                        int delta = (it->kind == KIND_BOOL || ev.xbutton.x >= mid) ? 1 : -1;
                        adjust_item(&app, it, delta);
                    }
                }
                render(&app);
            }
        } else if (ev.type == KeyPress) {
            char kbuf[8] = {0};
            KeySym sym = NoSymbol;
            int klen = XLookupString(&ev.xkey, kbuf, (int)sizeof(kbuf) - 1, &sym, NULL);
            if (sym == XK_Escape) {
                break;
            } else if (app.focus == FOCUS_FIND) {
                if (sym == XK_Return || sym == XK_KP_Enter) {
                    run_find(&app);
                } else if (sym == XK_BackSpace) {
                    size_t len = strlen(app.find_query);
                    if (len > 0) app.find_query[len - 1] = '\0';
                } else if (sym == XK_Tab) {
                    app.focus = FOCUS_FORM;
                } else if (klen == 1 && isprint((unsigned char)kbuf[0])) {
                    size_t len = strlen(app.find_query);
                    if (len + 1 < sizeof(app.find_query)) {
                        app.find_query[len] = kbuf[0];
                        app.find_query[len + 1] = '\0';
                    }
                } else {
                    continue;
                }
                render(&app);
                continue;
            }

            if (app.current_page == PAGE_WM_RULES || app.current_page == PAGE_SHORTCUTS) {
                if (sym == XK_Up) {
                    if (app.scroll_offset > 0) app.scroll_offset--;
                } else if (sym == XK_Down) {
                    if (app.scroll_offset + 1 < app.view_line_count) app.scroll_offset++;
                } else {
                    continue;
                }
                render(&app);
                continue;
            }

            if (app.page_item_count == 0) {
                if (sym == XK_Return || sym == XK_space) {
                    trigger_page_action(&app);
                    render(&app);
                }
                continue;
            }

            SettingItem *it = &app.items[app.page_item_idx[app.selected_row]];
            if (sym == XK_Up || (it->kind != KIND_TEXT && sym == XK_k)) {
                app.focus = FOCUS_FORM;
                app.selected_row = (app.selected_row - 1 + app.page_item_count) % app.page_item_count;
            } else if (sym == XK_Down || sym == XK_Tab || (it->kind != KIND_TEXT && sym == XK_j)) {
                app.focus = FOCUS_FORM;
                app.selected_row = (app.selected_row + 1) % app.page_item_count;
            } else if (sym == XK_ISO_Left_Tab) {
                app.focus = FOCUS_FORM;
                app.selected_row = (app.selected_row - 1 + app.page_item_count) % app.page_item_count;
            } else if (sym == XK_Left || sym == XK_minus) {
                if (it->kind != KIND_TEXT) adjust_item(&app, it, -1);
            } else if (sym == XK_Right || sym == XK_plus || sym == XK_equal || sym == XK_space) {
                if (it->kind != KIND_TEXT) adjust_item(&app, it, 1);
            } else if (sym == XK_Return || sym == XK_KP_Enter) {
                apply_changes(&app);
            } else if (it->kind == KIND_TEXT && sym == XK_BackSpace) {
                size_t len = strlen(it->value);
                if (len > 0) {
                    it->value[len - 1] = '\0';
                    app.dirty = 1;
                    app.status[0] = '\0';
                }
            } else if (it->kind == KIND_TEXT && klen == 1 && isprint((unsigned char)kbuf[0])) {
                size_t len = strlen(it->value);
                if (len + 1 < sizeof(it->value)) {
                    it->value[len] = kbuf[0];
                    it->value[len + 1] = '\0';
                    app.dirty = 1;
                    app.status[0] = '\0';
                }
            } else {
                continue;
            }
            render(&app);
        }
    }

    XDestroyWindow(app.dpy, app.win);
    if (app.theme) RrThemeFree(app.theme);
    if (app.font) RrFontClose(app.font);
    if (app.font_bold) RrFontClose(app.font_bold);
    RrInstanceFree(app.inst);
    XCloseDisplay(app.dpy);
    return 0;
}
