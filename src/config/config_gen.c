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
#include "config_templates.h"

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
