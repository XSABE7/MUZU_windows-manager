// this for MUZU made in 2027-01-02 by peachyx86SABE7, Fix and verify by Antigravity and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_ANIM_CONFIG_H
#define MUZU_ANIM_CONFIG_H

#include <stddef.h>

#define ANIM_MAX_CURVES 16
#define ANIM_MAX_RULES  16
#define ANIM_NAME_MAX   32

typedef enum {
    ANIM_PRESET_HYPRLAND = 0,
    ANIM_PRESET_SUBTLE   = 1,
    ANIM_PRESET_SNAPPY   = 2,
    ANIM_PRESET_OFF      = 3
} AnimPreset;

typedef enum {
    ANIM_LEAF_WINDOWS_IN = 0,
    ANIM_LEAF_WINDOWS_OUT,
    ANIM_LEAF_WINDOWS_MOVE,
    ANIM_LEAF_WORKSPACES,
    ANIM_LEAF_MINIMIZE,
    ANIM_LEAF_SHADE,
    ANIM_LEAF_FADE,
    ANIM_LEAF_COUNT
} AnimLeaf;

typedef struct {
    char name[ANIM_NAME_MAX];
    double x1, y1, x2, y2;
} AnimCurve;

typedef struct {
    AnimLeaf leaf;
    int enabled;          /* 0 or 1 */
    int duration_ms;      /* 0..2000 */
    char curve[ANIM_NAME_MAX];
    char style[ANIM_NAME_MAX];
} AnimRule;

typedef struct {
    int enabled;          /* enable_animations: 0 or 1 */
    AnimPreset preset;    /* animation_preset */
    AnimCurve curves[ANIM_MAX_CURVES];
    int curve_count;
    AnimRule rules[ANIM_LEAF_COUNT];
} AnimConfig;

void anim_config_init_preset(AnimConfig *cfg, AnimPreset preset);
int  anim_config_parse_preset(const char *val, AnimPreset *out);
int  anim_config_load_from_file(const char *settings_path, AnimConfig *out);
int  anim_config_render_picom(const AnimConfig *cfg, char *out, size_t out_cap);
/* Return 1 if written, 0 if skipped (user picom.conf exists or unchanged), -1 on error. */
int  anim_config_sync_picom_dir(const char *config_dir);
int  anim_config_sync_picom(void);

#endif /* MUZU_ANIM_CONFIG_H */
