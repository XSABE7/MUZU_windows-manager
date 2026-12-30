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

struct WmState;

typedef struct {
    int fd;
    char path[IPC_MAX_PATH_LEN];
    int owns_path;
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
    IPC_REQ_CMD
} IpcReqKind;

typedef struct {
    IpcReqKind kind;
    unsigned long window_id;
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
int ipc_is_action_allowed(ShortcutActionType type);
int ipc_action_requires_focus(ShortcutActionType type);

/* Socket lifecycle API */
void ipc_server_init(IpcServer *srv);
int ipc_server_open(IpcServer *srv, const char *path);
void ipc_server_close(IpcServer *srv);
int ipc_accept_and_serve(IpcServer *srv, IpcRequestHandler handler, void *userdata);

/* WM integration API */
void ipc_format_state_json(const struct WmState *st, IpcBuf *out);
void ipc_format_workspaces_json(const struct WmState *st, IpcBuf *out);
void ipc_format_monitors_json(const struct WmState *st, IpcBuf *out);
void ipc_format_clients_json(const struct WmState *st, IpcBuf *out);
void ipc_handle_pending(struct WmState *st);

#endif /* MUZU_IPC_H */
