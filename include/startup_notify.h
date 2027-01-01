// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_STARTUP_NOTIFY_H
#define MUZU_STARTUP_NOTIFY_H

#include <stddef.h>
#include <X11/Xlib.h>

#define STARTUP_MAX_PENDING 32
#define STARTUP_MAX_SLOTS 16
#define STARTUP_MAX_MSG_LEN 2048
#define STARTUP_MAX_ID_LEN 256
#define STARTUP_TIMEOUT_MS 15000ULL

struct WmState;

typedef enum {
    SN_ACT_NONE = 0,
    SN_ACT_NEW,
    SN_ACT_CHANGE,
    SN_ACT_REMOVE
} SnAction;

typedef struct {
    SnAction action;
    char id[STARTUP_MAX_ID_LEN];
    int has_silent;
    int silent;
} SnParsedMsg;

typedef struct {
    Window sender;
    char buf[STARTUP_MAX_MSG_LEN];
    size_t len;
    int active;
} SnChunkSlot;

typedef struct {
    char id[STARTUP_MAX_ID_LEN];
    int silent;
    unsigned long long deadline_ms;
    int active;
} SnEntry;

typedef struct {
    SnEntry entries[STARTUP_MAX_PENDING];
    SnChunkSlot slots[STARTUP_MAX_SLOTS];
    Cursor watch_cursor;
    int cursor_active;
} SnState;

/* Pure API (no Display required) */
void sn_state_reset(SnState *sn);
int sn_parse_message(const char *msg, SnParsedMsg *out);
int sn_feed_chunk(SnState *sn, Window sender, const char data[20], int is_begin,
                  char *out_msg, size_t out_size);
void sn_apply_message(SnState *sn, const SnParsedMsg *msg, unsigned long long now_ms);
int sn_expire(SnState *sn, unsigned long long now_ms);
int sn_has_visible_pending(const SnState *sn);
int sn_next_timeout_ms(const SnState *sn, unsigned long long now_ms);
int sn_format_remove_msg(const char *id, char *out, size_t out_size);

/* X11 API */
void sn_init(Display *dpy, SnState *sn);
void sn_cleanup(Display *dpy, Window root, SnState *sn);
void sn_update_root_cursor(Display *dpy, Window root, SnState *sn);
void sn_handle_client_message(struct WmState *st, const XClientMessageEvent *cm);
void sn_complete_client_window(struct WmState *st, Window win);

#endif /* MUZU_STARTUP_NOTIFY_H */
