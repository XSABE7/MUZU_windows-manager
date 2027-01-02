// this for MUZU made in 11-21-2026 11:06:39 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium, peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_CONFIG_RULES_H
#define MUZU_CONFIG_RULES_H

#include <X11/Xlib.h>
#include <stddef.h>
#include "wm.h"

#define MAX_SHORTCUTS 96
#define MAX_MOUSE_BINDINGS 16
#define MAX_WINDOW_RULES 64
#define MAX_EXEC_CMD 256

typedef enum {
    SHORTCUT_ACT_NONE = 0,
    SHORTCUT_ACT_TILE_LEFT,
    SHORTCUT_ACT_TILE_RIGHT,
    SHORTCUT_ACT_MAXIMIZE,
    SHORTCUT_ACT_FULLSCREEN,
    SHORTCUT_ACT_TOGGLE_SHADE,
    SHORTCUT_ACT_FLOAT,
    SHORTCUT_ACT_CLOSE,
    SHORTCUT_ACT_MINIMIZE,
    SHORTCUT_ACT_LAUNCHER,
    SHORTCUT_ACT_LAYOUT_NEXT,
    SHORTCUT_ACT_EXEC,
    SHORTCUT_ACT_WS_SWITCH,
    SHORTCUT_ACT_WS_MOVE,
    SHORTCUT_ACT_WS_NEXT,
    SHORTCUT_ACT_WS_PREV,
    SHORTCUT_ACT_SLOT_RECALL,
    SHORTCUT_ACT_ALTTAB_NEXT,
    SHORTCUT_ACT_ALTTAB_SAME_APP,
    SHORTCUT_ACT_MON_FOCUS_NEXT,
    SHORTCUT_ACT_MON_FOCUS_PREV,
    SHORTCUT_ACT_MON_MOVE_NEXT,
    SHORTCUT_ACT_MON_MOVE_PREV,
    SHORTCUT_ACT_FOCUS_WEST,
    SHORTCUT_ACT_FOCUS_EAST,
    SHORTCUT_ACT_FOCUS_NORTH,
    SHORTCUT_ACT_FOCUS_SOUTH,
    SHORTCUT_ACT_SWAP_WEST,
    SHORTCUT_ACT_SWAP_EAST,
    SHORTCUT_ACT_SWAP_NORTH,
    SHORTCUT_ACT_SWAP_SOUTH,
    SHORTCUT_ACT_ROTATE_CW,
    SHORTCUT_ACT_ROTATE_CCW,
    SHORTCUT_ACT_FLIP_H,
    SHORTCUT_ACT_FLIP_V,
    SHORTCUT_ACT_BALANCE,
    SHORTCUT_ACT_EQUALIZE,
    SHORTCUT_ACT_MOVE_WINDOW,
    SHORTCUT_ACT_RESIZE_WINDOW,
    SHORTCUT_ACT_LOGOUT
} ShortcutActionType;

typedef struct {
    unsigned int mod_mask;
    unsigned int button; /* Button1, Button2, Button3 */
    ShortcutActionType type;
    char exec_cmd[MAX_EXEC_CMD];
} MouseBinding;

typedef struct {
    unsigned int mod_mask;
    KeySym keysym;
    ShortcutActionType type;
    int target_ws;
    char exec_cmd[MAX_EXEC_CMD];
} ShortcutBinding;

typedef struct {
    ShortcutBinding bindings[MAX_SHORTCUTS];
    int count;
    MouseBinding mouse_bindings[MAX_MOUSE_BINDINGS];
    int mouse_count;
} ShortcutConfig;

typedef enum {
    RULE_MATCH_CLASS = 0,
    RULE_MATCH_INSTANCE,
    RULE_MATCH_TITLE,
    RULE_MATCH_ROLE
} RuleMatchType;

typedef struct {
    RuleMatchType match_type;
    char match_value[128];

    int has_workspace;
    int workspace;          /* 0-based internal index */

    int has_mode;
    ClientMode mode;        /* CLIENT_TILED / CLIENT_FLOATING */

    int has_sticky;
    int sticky;

    int has_layer;
    int layer;              /* 0=normal, 1=above, -1=below */

    int has_border;
    int border;             /* 0=borderless, 1=normal */

    int has_fullscreen;
    int fullscreen;

    int has_center;
    int center;

    int has_focus;
    int focus;              /* 0=do not steal focus */

    int has_size;
    int width;
    int height;
} WindowRule;

typedef struct {
    WindowRule rules[MAX_WINDOW_RULES];
    int count;
} WindowRuleList;

// Create ~/.config/muzuwm/{settings.conf,shortcuts.conf,rules.conf} with defaults if missing
int config_resolve_muzu_dir(const char *xdg_config_home, const char *home,
                            char *out, size_t len);
void config_rules_ensure_files(void);

/* Values managed by the Settings app in ~/.config/muzuwm/settings.conf. */
int config_get_setting(const char *key, char *out, size_t out_len);
int config_get_workspace_count(void);
int config_is_alttab_enabled(void);
int config_is_focus_follows_mouse_enabled(void);
int config_is_desktop_menu_enabled(void);
int config_is_ssd_enabled(void);
int config_get_min_window_width(void);
int config_get_min_window_height(void);
int config_get_window_gap(void);
ClientMode config_get_new_window_behavior(void);
int config_parse_hex_color(const char *hex, unsigned short *r16, unsigned short *g16, unsigned short *b16);
void config_get_theme_mode(char *out, size_t out_len);
void config_get_ob_theme(char *out, size_t out_len);
void config_get_title_layout(char *out, size_t out_len);
void config_get_keyboard_layouts(char *out, size_t out_len);
int config_normalize_layout_switch_option(const char *raw, char *out, size_t out_len);
void config_get_layout_switch_option(char *out, size_t out_len);

// Launch a shell command asynchronously in a detached session
void config_spawn_command(const char *cmd);

void shortcuts_init_defaults(ShortcutConfig *sc);
void shortcuts_load_file(ShortcutConfig *sc, const char *path);
void shortcuts_load(ShortcutConfig *sc);
void shortcuts_grab_keys(Display *dpy, Window root, const ShortcutConfig *sc);
const ShortcutBinding *shortcuts_match_event(const ShortcutConfig *sc, unsigned int state, KeySym sym);
const MouseBinding *shortcuts_match_mouse(const ShortcutConfig *sc, unsigned int state, unsigned int button);
int shortcuts_parse_action_name(const char *action, ShortcutActionType *type,
                                int *target_ws, char *cmd, size_t cmd_len);

void config_rules_load_window_rules_file(WindowRuleList *out, const char *path);
void config_rules_load_window_rules(WindowRuleList *out);
int config_rules_match_client(const WindowRuleList *list, const char *res_class,
                              const char *res_name, const char *title,
                              WindowRule *out_merged);
int config_rules_match_client_ex(const WindowRuleList *list, const char *res_class,
                                 const char *res_name, const char *title,
                                 const char *role, WindowRule *out_merged);

#endif /* MUZU_CONFIG_RULES_H */
