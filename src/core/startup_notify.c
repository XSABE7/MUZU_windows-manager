// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _POSIX_C_SOURCE 200809L
#include <limits.h>
#include <string.h>
#include <time.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include "startup_notify.h"
#include "wm_state.h"

static unsigned long long sn_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL +
           (unsigned long long)(ts.tv_nsec / 1000000L);
}

static int sn_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int sn_id_needs_quoting(const char *id) {
    for (const char *p = id; *p; p++) {
        if (sn_is_space(*p) || *p == '"' || *p == '\\' || *p == '=') {
            return 1;
        }
    }
    return 0;
}

static void sn_clear_slot(SnChunkSlot *slot) {
    slot->sender = None;
    slot->buf[0] = '\0';
    slot->len = 0;
    slot->active = 0;
}

static void sn_clear_entry(SnEntry *entry) {
    entry->id[0] = '\0';
    entry->silent = 0;
    entry->deadline_ms = 0ULL;
    entry->active = 0;
}

void sn_state_reset(SnState *sn) {
    if (!sn) return;
    memset(sn, 0, sizeof(*sn));
    sn->watch_cursor = None;
    sn->cursor_active = 0;
}

int sn_parse_message(const char *msg, SnParsedMsg *out) {
    if (!msg || !out) return 0;
    memset(out, 0, sizeof(*out));

    const char *p = msg;
    if (strncmp(p, "new:", 4) == 0) {
        out->action = SN_ACT_NEW;
        p += 4;
    } else if (strncmp(p, "change:", 7) == 0) {
        out->action = SN_ACT_CHANGE;
        p += 7;
    } else if (strncmp(p, "remove:", 7) == 0) {
        out->action = SN_ACT_REMOVE;
        p += 7;
    } else {
        return 0;
    }

    int has_id = 0;
    while (*p != '\0') {
        while (sn_is_space(*p)) p++;
        if (*p == '\0') break;

        const char *key_start = p;
        while (*p != '\0' && *p != '=' && !sn_is_space(*p)) p++;
        size_t key_len = (size_t)(p - key_start);

        if (*p != '=' || key_len == 0) {
            while (*p != '\0' && !sn_is_space(*p)) p++;
            continue;
        }
        p++; /* skip '=' */

        int is_id = (key_len == 2 && key_start[0] == 'I' && key_start[1] == 'D');
        int is_silent = (key_len == 6 && strncmp(key_start, "SILENT", 6) == 0);

        char silent_buf[8];
        size_t val_len = 0;
        int overflow = 0;

        int quoted = 0;
        if (*p == '"') {
            quoted = 1;
            p++;
        }

        while (*p != '\0') {
            if (quoted) {
                if (*p == '"') {
                    p++;
                    break;
                }
            } else {
                if (sn_is_space(*p)) break;
            }

            char ch = *p++;
            if (ch == '\\' && *p != '\0') {
                ch = *p++;
            }

            if (is_id) {
                if (val_len + 1 >= STARTUP_MAX_ID_LEN) {
                    overflow = 1;
                    break;
                }
                out->id[val_len++] = ch;
            } else if (is_silent) {
                if (val_len + 1 < sizeof(silent_buf)) {
                    silent_buf[val_len] = ch;
                }
                val_len++;
            }
        }

        if (is_id) {
            if (overflow) {
                memset(out, 0, sizeof(*out));
                return 0;
            }
            out->id[val_len] = '\0';
            has_id = 1;
        } else if (is_silent) {
            if (val_len == 1 && (silent_buf[0] == '0' || silent_buf[0] == '1')) {
                out->has_silent = 1;
                out->silent = (silent_buf[0] == '1') ? 1 : 0;
            }
        }
    }

    if (!has_id || out->id[0] == '\0') {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

int sn_feed_chunk(SnState *sn, Window sender, const char data[20], int is_begin,
                  char *out_msg, size_t out_size) {
    if (!sn || !data) return 0;

    SnChunkSlot *slot = NULL;
    if (is_begin) {
        for (int i = 0; i < STARTUP_MAX_SLOTS; i++) {
            if (sn->slots[i].active && sn->slots[i].sender == sender) {
                slot = &sn->slots[i];
                break;
            }
        }
        if (!slot) {
            for (int i = 0; i < STARTUP_MAX_SLOTS; i++) {
                if (!sn->slots[i].active) {
                    slot = &sn->slots[i];
                    break;
                }
            }
        }
        if (!slot) {
            slot = &sn->slots[0];
        }
        sn_clear_slot(slot);
        slot->sender = sender;
        slot->active = 1;
    } else {
        for (int i = 0; i < STARTUP_MAX_SLOTS; i++) {
            if (sn->slots[i].active && sn->slots[i].sender == sender) {
                slot = &sn->slots[i];
                break;
            }
        }
        if (!slot) {
            return 0;
        }
    }

    for (size_t i = 0; i < 20; i++) {
        char ch = data[i];
        if (ch == '\0') {
            slot->buf[slot->len] = '\0';
            int ok = 0;
            if (out_msg && out_size > 0) {
                size_t copy_len = slot->len;
                if (copy_len >= out_size) {
                    copy_len = out_size - 1;
                }
                if (copy_len > 0) {
                    memcpy(out_msg, slot->buf, copy_len);
                }
                out_msg[copy_len] = '\0';
                ok = 1;
            }
            sn_clear_slot(slot);
            return ok;
        }
        if (slot->len + 1 >= STARTUP_MAX_MSG_LEN) {
            sn_clear_slot(slot);
            return 0;
        }
        slot->buf[slot->len++] = ch;
    }
    return 0;
}

void sn_apply_message(SnState *sn, const SnParsedMsg *msg, unsigned long long now_ms) {
    if (!sn || !msg || msg->id[0] == '\0') return;

    unsigned long long deadline = (now_ms > ULLONG_MAX - STARTUP_TIMEOUT_MS)
        ? ULLONG_MAX
        : (now_ms + STARTUP_TIMEOUT_MS);

    SnEntry *existing = NULL;
    for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
        if (sn->entries[i].active && strcmp(sn->entries[i].id, msg->id) == 0) {
            existing = &sn->entries[i];
            break;
        }
    }

    switch (msg->action) {
        case SN_ACT_NEW: {
            int silent = msg->has_silent ? (msg->silent ? 1 : 0) : 0;
            if (existing) {
                existing->silent = silent;
                existing->deadline_ms = deadline;
                return;
            }
            SnEntry *target = NULL;
            for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
                if (!sn->entries[i].active) {
                    target = &sn->entries[i];
                    break;
                }
            }
            if (!target) {
                /* Evict oldest entry (smallest deadline_ms) */
                target = &sn->entries[0];
                for (int i = 1; i < STARTUP_MAX_PENDING; i++) {
                    if (sn->entries[i].deadline_ms < target->deadline_ms) {
                        target = &sn->entries[i];
                    }
                }
            }
            size_t id_len = strlen(msg->id);
            if (id_len >= STARTUP_MAX_ID_LEN) {
                id_len = STARTUP_MAX_ID_LEN - 1;
            }
            memcpy(target->id, msg->id, id_len);
            target->id[id_len] = '\0';
            target->silent = silent;
            target->deadline_ms = deadline;
            target->active = 1;
            break;
        }
        case SN_ACT_CHANGE:
            if (existing) {
                existing->deadline_ms = deadline;
                if (msg->has_silent) {
                    existing->silent = msg->silent ? 1 : 0;
                }
            }
            break;
        case SN_ACT_REMOVE:
            if (existing) {
                sn_clear_entry(existing);
            }
            break;
        case SN_ACT_NONE:
        default:
            break;
    }
}

int sn_expire(SnState *sn, unsigned long long now_ms) {
    if (!sn) return 0;
    int expired = 0;
    for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
        if (sn->entries[i].active && now_ms >= sn->entries[i].deadline_ms) {
            sn_clear_entry(&sn->entries[i]);
            expired++;
        }
    }
    return expired;
}

int sn_has_visible_pending(const SnState *sn) {
    if (!sn) return 0;
    for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
        if (sn->entries[i].active && !sn->entries[i].silent) {
            return 1;
        }
    }
    return 0;
}

int sn_next_timeout_ms(const SnState *sn, unsigned long long now_ms) {
    if (!sn) return -1;
    int found = 0;
    unsigned long long min_diff = 0ULL;
    for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
        if (!sn->entries[i].active) continue;
        if (sn->entries[i].deadline_ms <= now_ms) {
            return 0;
        }
        unsigned long long diff = sn->entries[i].deadline_ms - now_ms;
        if (!found || diff < min_diff) {
            min_diff = diff;
            found = 1;
        }
    }
    if (!found) return -1;
    if (min_diff > (unsigned long long)INT_MAX) return INT_MAX;
    return (int)min_diff;
}

int sn_format_remove_msg(const char *id, char *out, size_t out_size) {
    if (!out || out_size == 0) return -1;
    out[0] = '\0';
    if (!id || id[0] == '\0') return -1;

    static const char prefix[] = "remove: ID=";
    size_t pos = sizeof(prefix) - 1;
    if (pos >= out_size) return -1;
    memcpy(out, prefix, pos);

    int quote = sn_id_needs_quoting(id);
    if (quote) {
        if (pos + 1 >= out_size) {
            out[0] = '\0';
            return -1;
        }
        out[pos++] = '"';
    }

    for (const char *p = id; *p != '\0'; p++) {
        if (quote && (*p == '\\' || *p == '"')) {
            if (pos + 2 >= out_size) {
                out[0] = '\0';
                return -1;
            }
            out[pos++] = '\\';
            out[pos++] = *p;
        } else {
            if (pos + 1 >= out_size) {
                out[0] = '\0';
                return -1;
            }
            out[pos++] = *p;
        }
    }

    if (quote) {
        if (pos + 1 >= out_size) {
            out[0] = '\0';
            return -1;
        }
        out[pos++] = '"';
    }

    out[pos] = '\0';
    return (pos > (size_t)INT_MAX) ? -1 : (int)pos;
}

void sn_init(Display *dpy, SnState *sn) {
    if (!sn) return;
    sn_state_reset(sn);
    if (dpy) {
        sn->watch_cursor = XCreateFontCursor(dpy, XC_watch);
    }
}

void sn_cleanup(Display *dpy, Window root, SnState *sn) {
    if (!sn) return;
    if (dpy && root != None && sn->cursor_active) {
        XUndefineCursor(dpy, root);
    }
    if (dpy && sn->watch_cursor != None) {
        XFreeCursor(dpy, sn->watch_cursor);
    }
    sn_state_reset(sn);
}

void sn_update_root_cursor(Display *dpy, Window root, SnState *sn) {
    if (!dpy || root == None || !sn) return;
    int want = sn_has_visible_pending(sn);
    if (want && !sn->cursor_active) {
        if (sn->watch_cursor != None) {
            XDefineCursor(dpy, root, sn->watch_cursor);
            sn->cursor_active = 1;
        }
    } else if (!want && sn->cursor_active) {
        XUndefineCursor(dpy, root);
        sn->cursor_active = 0;
    }
}

void sn_handle_client_message(struct WmState *st, const XClientMessageEvent *cm) {
    if (!st || !cm || cm->format != 8) return;

    int is_begin = (cm->message_type == st->atoms.net_startup_info_begin);
    int is_cont = (cm->message_type == st->atoms.net_startup_info);
    if (!is_begin && !is_cont) return;

    char msg[STARTUP_MAX_MSG_LEN];
    if (sn_feed_chunk(&st->sn, cm->window, cm->data.b, is_begin, msg, sizeof(msg))) {
        SnParsedMsg parsed;
        if (sn_parse_message(msg, &parsed)) {
            sn_apply_message(&st->sn, &parsed, sn_monotonic_ms());
            sn_update_root_cursor(st->dpy, st->root, &st->sn);
        }
    }
}

static int sn_read_startup_id_prop(Display *dpy, Window win, Atom atom_id,
                                   Atom atom_utf8, char *out, size_t out_size) {
    if (!dpy || win == None || atom_id == None || !out || out_size == 0) return 0;
    out[0] = '\0';

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0;
    unsigned long bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, win, atom_id, 0, (STARTUP_MAX_ID_LEN / 4) + 2,
                           False, AnyPropertyType, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) != Success || !prop) {
        return 0;
    }

    int ok = 0;
    if (actual_format == 8 &&
        (actual_type == atom_utf8 || actual_type == XA_STRING) &&
        nitems > 0 && bytes_after == 0) {
        size_t len = 0;
        while (len < nitems && prop[len] != '\0') {
            len++;
        }
        if (len > 0 && len < STARTUP_MAX_ID_LEN && len < out_size) {
            memcpy(out, prop, len);
            out[len] = '\0';
            ok = 1;
        }
    }
    XFree(prop);
    return ok;
}

static Window sn_read_client_leader(Display *dpy, Window win) {
    static Display *s_sn_dpy = NULL;
    static Atom s_leader_atom = None;
    if (s_sn_dpy != dpy) {
        s_sn_dpy = dpy;
        s_leader_atom = XInternAtom(dpy, "WM_CLIENT_LEADER", False);
    }
    Atom leader_atom = s_leader_atom;
    if (leader_atom == None) return None;

    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0;
    unsigned long bytes_after = 0;
    unsigned char *prop = NULL;
    if (XGetWindowProperty(dpy, win, leader_atom, 0, 1, False, XA_WINDOW,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) != Success || !prop) {
        return None;
    }

    Window leader = None;
    if (actual_type == XA_WINDOW && actual_format == 32 && nitems >= 1) {
        leader = (Window)((unsigned long *)prop)[0];
    }
    XFree(prop);
    return leader;
}

static void sn_broadcast_remove(Display *dpy, Window root,
                                Atom atom_begin, Atom atom_info,
                                const char *id) {
    if (!dpy || root == None || atom_begin == None || atom_info == None || !id) return;

    char msg[STARTUP_MAX_MSG_LEN];
    int len = sn_format_remove_msg(id, msg, sizeof(msg));
    if (len <= 0) return;

    size_t total = (size_t)len + 1; /* include terminating NUL */
    size_t off = 0;
    while (off < total) {
        XEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.xclient.type = ClientMessage;
        ev.xclient.display = dpy;
        ev.xclient.window = root;
        ev.xclient.message_type = (off == 0) ? atom_begin : atom_info;
        ev.xclient.format = 8;

        size_t chunk = total - off;
        if (chunk > 20) chunk = 20;
        memcpy(ev.xclient.data.b, msg + off, chunk);
        XSendEvent(dpy, root, False, PropertyChangeMask, &ev);
        off += chunk;
    }
}

void sn_complete_client_window(struct WmState *st, Window win) {
    if (!st || !st->dpy || win == None || st->atoms.net_startup_id == None) return;

    char id[STARTUP_MAX_ID_LEN];
    int found = sn_read_startup_id_prop(st->dpy, win, st->atoms.net_startup_id,
                                        st->atoms.utf8_string, id, sizeof(id));
    if (!found) {
        Window leader = sn_read_client_leader(st->dpy, win);
        if (leader != None && leader != win) {
            found = sn_read_startup_id_prop(st->dpy, leader, st->atoms.net_startup_id,
                                            st->atoms.utf8_string, id, sizeof(id));
        }
    }
    if (!found || id[0] == '\0') return;

    SnParsedMsg rm;
    memset(&rm, 0, sizeof(rm));
    rm.action = SN_ACT_REMOVE;
    size_t id_len = strlen(id);
    if (id_len >= STARTUP_MAX_ID_LEN) return;
    memcpy(rm.id, id, id_len + 1);

    sn_apply_message(&st->sn, &rm, sn_monotonic_ms());
    sn_update_root_cursor(st->dpy, st->root, &st->sn);
    sn_broadcast_remove(st->dpy, st->root, st->atoms.net_startup_info_begin,
                        st->atoms.net_startup_info, id);
}
