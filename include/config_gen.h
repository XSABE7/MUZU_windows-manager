// this for MUZU made in 2026-12-21 by peachyx86SABE7, Fix and verify by Gemini and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_CONFIG_GEN_H
#define MUZU_CONFIG_GEN_H

typedef enum {
    CONFIG_GEN_NONE      = 0,
    CONFIG_GEN_SETTINGS  = 1 << 0,
    CONFIG_GEN_SHORTCUTS = 1 << 1,
    CONFIG_GEN_RULES     = 1 << 2,
    CONFIG_GEN_B4U       = 1 << 3,
    CONFIG_GEN_ALL       = 0x0F
} ConfigGenTarget;

/* Return the canonical default template for a single ConfigGenTarget, or NULL if invalid/combined. */
const char *config_gen_template(ConfigGenTarget single_target);

/* Parse a target name ("all", "settings", "shortcuts", "rules", "b4u").
 * Returns 1 on success, 0 if invalid or NULL. */
int config_gen_parse_target(const char *name, ConfigGenTarget *out);

/* Atomically write default config files into `dir` with mode 0600.
 * When `force == 0`, existing files are preserved.
 * Returns 0 on success, -1 on invalid arguments or I/O error. */
int config_gen_write_defaults(const char *dir, ConfigGenTarget targets, int force);

#endif
