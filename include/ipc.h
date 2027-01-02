// this for MUZU made in 2026-12-29 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_IPC_H
#define MUZU_IPC_H

#include <stddef.h>
#include "config_rules.h"

#define IPC_MAX_REQ_LEN 512
#define IPC_MAX_RESP_LEN 65536
#define IPC_MAX_ACCEPTS_PER_TICK 8
#define IPC_CLIENT_TIMEOUT_MS 25
#define IPC_MAX_PATH_LEN 108
#define IPC_MAX_SUBSCRIBERS 8

#define IPC_EV_FOCUS     (1U << 0)
#define IPC_EV_WORKSPACE (1U << 1)
#define IPC_EV_WINDOW    (1U << 2)
#define IPC_EV_TITLE     (1U << 3)
#define IPC_EV_MONITOR   (1U << 4)
#define IPC_EV_SHUTDOWN  (1U << 5)
#define IPC_EV_ALL       (IPC_EV_FOCUS | IPC_EV_WORKSPACE | IPC_EV_WINDOW | \
                          IPC_EV_TITLE | IPC_EV_MONITOR | IPC_EV_SHUTDOWN)

struct WmState;

typedef struct {
    int fd;
    unsigned int mask;
} IpcSubscriber;

typedef struct {
    int fd;
    char path[IPC_MAX_PATH_LEN];
    int owns_path;
    IpcSubscriber subscribers[IPC_MAX_SUBSCRIBERS];
    int current_cfd;
    int keep_current_fd;
    int current_sub_slot;
} IpcServer;

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    int overflow;
} IpcBuf;

typedef enum {
    IPC_REQ_INVALID = 0,
    IPC_REQ_VERSION,
    IPC_REQ_STATE,
    IPC_REQ_WORKSPACES,
    IPC_REQ_MONITORS,
    IPC_REQ_CLIENTS,
    IPC_REQ_RELOAD,
    IPC_REQ_FOCUS,
    IPC_REQ_PING,
    IPC_REQ_CMD,
    IPC_REQ_GET_TREE,
    IPC_REQ_SUBSCRIBE,
    IPC_REQ_RESTART
} IpcReqKind;

typedef struct {
    IpcReqKind kind;
    unsigned long window_id;
    unsigned int event_mask;
    char arg[256];
} IpcRequest;

typedef void (*IpcRequestHandler)(void *userdata, const char *req_line, IpcBuf *resp);

/* Pure API (unit-testable without WmState/Display) */
int ipc_build_socket_path(const char *env_socket, const char *xdg_runtime,
                          const char *display, unsigned long uid,
                          char *out, size_t out_size);
int ipc_json_escape(const char *src, char *out, size_t out_size);
int ipc_buf_init(IpcBuf *b, size_t init_cap);
void ipc_buf_free(IpcBuf *b);
int ipc_buf_append(IpcBuf *b, const char *s);
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 2, 3)))
#endif
int ipc_buf_appendf(IpcBuf *b, const char *fmt, ...);
int ipc_parse_request(const char *line, IpcRequest *out);
int ipc_parse_event_mask(const char *csv, unsigned int *out_mask);
int ipc_is_action_allowed(ShortcutActionType type);
int ipc_action_requires_focus(ShortcutActionType type);

/* Socket lifecycle API */
void ipc_server_init(IpcServer *srv);
int ipc_server_open(IpcServer *srv, const char *path);
void ipc_server_close(IpcServer *srv);
int ipc_accept_and_serve(IpcServer *srv, IpcRequestHandler handler, void *userdata);
int ipc_subscribe_fd(IpcServer *srv, int fd, unsigned int mask);
void ipc_server_drop_subscriber(IpcServer *srv, int slot);
void ipc_server_broadcast(IpcServer *srv, unsigned int mask,
                          const char *event_name, const char *json_payload);

/* WM integration API */
void ipc_format_state_json(const struct WmState *st, IpcBuf *out);
void ipc_format_workspaces_json(const struct WmState *st, IpcBuf *out);
void ipc_format_monitors_json(const struct WmState *st, IpcBuf *out);
void ipc_format_clients_json(const struct WmState *st, IpcBuf *out);
void ipc_format_tree_json(const struct WmState *st, IpcBuf *out);
void ipc_broadcast_event(struct WmState *st, unsigned int mask,
                         const char *event_name, const char *json_payload);
void ipc_handle_pending(struct WmState *st);

#endif /* MUZU_IPC_H */
