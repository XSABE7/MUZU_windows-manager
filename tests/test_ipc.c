// this for MUZU made in 2026-12-29 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include "ipc.h"
#include "config_rules.h"

static void test_socket_path(void) {
    char out[IPC_MAX_PATH_LEN];

    /* Explicit absolute MUZUWM_SOCKET */
    assert(ipc_build_socket_path("/tmp/custom-muzu.sock", "/run/user/1000", ":0", 1000,
                                 out, sizeof(out)) == 1);
    assert(strcmp(out, "/tmp/custom-muzu.sock") == 0);

    /* Reject relative, newline, control char, and overlong MUZUWM_SOCKET */
    assert(ipc_build_socket_path("relative.sock", "/run/user/1000", ":0", 1000,
                                 out, sizeof(out)) == 0);
    assert(ipc_build_socket_path("/tmp/bad\n.sock", "/run/user/1000", ":0", 1000,
                                 out, sizeof(out)) == 0);
    assert(ipc_build_socket_path("/tmp/bad\x01.sock", "/run/user/1000", ":0", 1000,
                                 out, sizeof(out)) == 0);
    char huge[IPC_MAX_PATH_LEN + 32];
    memset(huge, 'a', sizeof(huge) - 1);
    huge[0] = '/';
    huge[sizeof(huge) - 1] = '\0';
    assert(ipc_build_socket_path(huge, "/run/user/1000", ":0", 1000,
                                 out, sizeof(out)) == 0);

    /* Fallback to XDG_RUNTIME_DIR */
    assert(ipc_build_socket_path(NULL, "/run/user/1000", ":0.0", 1000,
                                 out, sizeof(out)) == 1);
    assert(strcmp(out, "/run/user/1000/muzuwm-:0.0.sock") == 0);

    /* Fallback to XDG_RUNTIME_DIR with trailing slash */
    assert(ipc_build_socket_path("", "/run/user/1000/", ":1", 1000,
                                 out, sizeof(out)) == 1);
    assert(strcmp(out, "/run/user/1000/muzuwm-:1.sock") == 0);

    /* Fallback to /tmp when XDG_RUNTIME_DIR is absent or relative */
    assert(ipc_build_socket_path(NULL, NULL, ":2", 1042, out, sizeof(out)) == 1);
    assert(strcmp(out, "/tmp/muzuwm-1042-:2.sock") == 0);
    assert(ipc_build_socket_path(NULL, "relative/dir", ":2", 1042, out, sizeof(out)) == 1);
    assert(strcmp(out, "/tmp/muzuwm-1042-:2.sock") == 0);

    /* Sanitize unsafe display chars (no '/' allowed in basename) */
    assert(ipc_build_socket_path(NULL, "/run/user/1000", ":0/../../x", 1000,
                                 out, sizeof(out)) == 1);
    const char *base = strrchr(out, '/');
    assert(base != NULL);
    assert(strncmp(base, "/muzuwm-", 8) == 0);
    assert(strchr(base + 1, '/') == NULL);

    /* NULL / empty display falls back cleanly to "0" */
    assert(ipc_build_socket_path(NULL, "/run/user/1000", NULL, 1000,
                                 out, sizeof(out)) == 1);
    assert(strcmp(out, "/run/user/1000/muzuwm-0.sock") == 0);
    assert(ipc_build_socket_path(NULL, NULL, "", 1000, out, sizeof(out)) == 1);
    assert(strcmp(out, "/tmp/muzuwm-1000-0.sock") == 0);

    /* Tiny output buffer rejected safely */
    char tiny[8];
    assert(ipc_build_socket_path("/tmp/custom.sock", NULL, ":0", 1000,
                                 tiny, sizeof(tiny)) == 0);
    assert(tiny[0] == '\0');
}

static void test_json_escape(void) {
    char out[64];
    assert(ipc_json_escape("a\"b\\c\bd\fe\nf\rg\th\x01\x1f", out, sizeof(out)) == 1);
    assert(strcmp(out, "a\\\"b\\\\c\\bd\\fe\\nf\\rg\\th\\u0001\\u001f") == 0);

    /* Empty / NULL */
    assert(ipc_json_escape("", out, sizeof(out)) == 1);
    assert(strcmp(out, "") == 0);
    assert(ipc_json_escape(NULL, out, sizeof(out)) == 1);
    assert(strcmp(out, "") == 0);

    /* Truncation keeps out NUL-terminated and returns 0 */
    char small[6];
    assert(ipc_json_escape("ab\x01" "cd", small, sizeof(small)) == 0);
    assert(strcmp(small, "ab") == 0);
}

static void test_ipc_buf(void) {
    IpcBuf b;
    assert(ipc_buf_init(&b, 16) == 1);
    assert(b.len == 0 && b.overflow == 0);
    assert(ipc_buf_append(&b, "hello ") == 1);
    assert(ipc_buf_appendf(&b, "world %d %s", 42, "abcdefghijklmnop") == 1);
    assert(strcmp(b.data, "hello world 42 abcdefghijklmnop") == 0);
    assert(b.len == strlen(b.data));

    /* Grow up to near limit and overflow past IPC_MAX_RESP_LEN */
    char chunk[1025];
    memset(chunk, 'x', sizeof(chunk) - 1);
    chunk[sizeof(chunk) - 1] = '\0';
    int overflowed = 0;
    for (int i = 0; i < 80; i++) {
        if (!ipc_buf_append(&b, chunk)) {
            overflowed = 1;
            break;
        }
    }
    assert(overflowed == 1);
    assert(b.overflow == 1);
    assert(b.len < IPC_MAX_RESP_LEN);
    assert(b.data[b.len] == '\0');
    /* Further appends stay refused */
    assert(ipc_buf_append(&b, "z") == 0);
    assert(ipc_buf_appendf(&b, "%d", 1) == 0);
    ipc_buf_free(&b);
    assert(b.data == NULL && b.len == 0 && b.cap == 0);
}

static void test_parse_request(void) {
    IpcRequest req;

    assert(ipc_parse_request("version", &req) == 1);
    assert(req.kind == IPC_REQ_VERSION);
    assert(ipc_parse_request("  state \r\n", &req) == 1);
    assert(req.kind == IPC_REQ_STATE);
    assert(ipc_parse_request("workspaces\n", &req) == 1);
    assert(req.kind == IPC_REQ_WORKSPACES);
    assert(ipc_parse_request("monitors\r", &req) == 1);
    assert(req.kind == IPC_REQ_MONITORS);
    assert(ipc_parse_request("clients", &req) == 1);
    assert(req.kind == IPC_REQ_CLIENTS);
    assert(ipc_parse_request("reload", &req) == 1);
    assert(req.kind == IPC_REQ_RELOAD);
    assert(ipc_parse_request("get_tree", &req) == 1);
    assert(req.kind == IPC_REQ_GET_TREE);
    assert(ipc_parse_request("restart", &req) == 1);
    assert(req.kind == IPC_REQ_RESTART);
    assert(ipc_parse_request("subscribe focus,workspace", &req) == 1);
    assert(req.kind == IPC_REQ_SUBSCRIBE);
    assert(req.event_mask == (IPC_EV_FOCUS | IPC_EV_WORKSPACE));
    assert(ipc_parse_request("subscribe all", &req) == 1);
    assert(req.kind == IPC_REQ_SUBSCRIBE && req.event_mask == IPC_EV_ALL);
    assert(ipc_parse_request("subscribe", &req) == 0);
    assert(ipc_parse_request("subscribe bogus", &req) == 0);
    assert(ipc_parse_request("get_tree extra", &req) == 0);
    assert(ipc_parse_request("restart now", &req) == 0);

    unsigned int emask = 0;
    assert(ipc_parse_event_mask("window,title,monitor,shutdown", &emask) == 1);
    assert(emask == (IPC_EV_WINDOW | IPC_EV_TITLE | IPC_EV_MONITOR | IPC_EV_SHUTDOWN));
    assert(ipc_parse_event_mask("", &emask) == 0);
    assert(ipc_parse_event_mask("focus,", &emask) == 0);
    assert(ipc_parse_event_mask("focus,nope", &emask) == 0);

    assert(ipc_parse_request("focus 0x12ab", &req) == 1);
    assert(req.kind == IPC_REQ_FOCUS && req.window_id == 0x12abUL);
    assert(ipc_parse_request("  focus   42  \n", &req) == 1);
    assert(req.kind == IPC_REQ_FOCUS && req.window_id == 42UL);

    assert(ipc_parse_request("ping 0x12ab", &req) == 1);
    assert(req.kind == IPC_REQ_PING && req.window_id == 0x12abUL);
    assert(ipc_parse_request("ping 0", &req) == 0);
    assert(ipc_parse_request("ping", &req) == 0);

    assert(ipc_parse_request("cmd tile_left", &req) == 1);
    assert(req.kind == IPC_REQ_CMD && strcmp(req.arg, "tile_left") == 0);
    assert(ipc_parse_request("  cmd   workspace_2 \r\n", &req) == 1);
    assert(req.kind == IPC_REQ_CMD && strcmp(req.arg, "workspace_2") == 0);

    /* Reject invalid inputs */
    assert(ipc_parse_request("", &req) == 0);
    assert(ipc_parse_request("   \r\n", &req) == 0);
    assert(ipc_parse_request("unknown", &req) == 0);
    assert(ipc_parse_request("state extra", &req) == 0);
    assert(ipc_parse_request("version 1", &req) == 0);
    assert(ipc_parse_request("focus", &req) == 0);
    assert(ipc_parse_request("focus 0", &req) == 0);
    assert(ipc_parse_request("focus -1", &req) == 0);
    assert(ipc_parse_request("focus 12xyz", &req) == 0);
    assert(ipc_parse_request("focus 0x999999999999999999999999999999", &req) == 0);
    assert(ipc_parse_request("cmd", &req) == 0);
    assert(ipc_parse_request("cmd   \n", &req) == 0);
    assert(ipc_parse_request("cmd bad\x07" "act", &req) == 0);
    assert(ipc_parse_request("state\nversion", &req) == 0);

    /* Reject overlong (>= IPC_MAX_REQ_LEN) */
    char overlong[IPC_MAX_REQ_LEN + 16];
    memset(overlong, 'a', sizeof(overlong) - 1);
    overlong[0] = 'c';
    overlong[1] = 'm';
    overlong[2] = 'd';
    overlong[3] = ' ';
    overlong[sizeof(overlong) - 1] = '\0';
    assert(ipc_parse_request(overlong, &req) == 0);
}

static void test_action_policies(void) {
    /* Disallowed actions */
    assert(ipc_is_action_allowed(SHORTCUT_ACT_NONE) == 0);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_EXEC) == 0);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_MOVE_WINDOW) == 0);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_RESIZE_WINDOW) == 0);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_ALTTAB_NEXT) == 0);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_ALTTAB_SAME_APP) == 0);

    /* Allowed actions */
    assert(ipc_is_action_allowed(SHORTCUT_ACT_TILE_LEFT) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_TILE_RIGHT) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_WS_SWITCH) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_LAUNCHER) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_LOGOUT) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_BALANCE) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_EQUALIZE) == 1);
    assert(ipc_is_action_allowed(SHORTCUT_ACT_SLOT_RECALL) == 1);

    /* Focus requirement */
    assert(ipc_action_requires_focus(SHORTCUT_ACT_TILE_LEFT) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_TILE_RIGHT) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MAXIMIZE) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FULLSCREEN) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FLOAT) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_CLOSE) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MINIMIZE) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_WS_MOVE) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MON_MOVE_NEXT) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MON_MOVE_PREV) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FOCUS_WEST) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FOCUS_EAST) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FOCUS_NORTH) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FOCUS_SOUTH) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_SWAP_WEST) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_SWAP_EAST) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_SWAP_NORTH) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_SWAP_SOUTH) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_ROTATE_CW) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_ROTATE_CCW) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FLIP_H) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_FLIP_V) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_BALANCE) == 1);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_EQUALIZE) == 1);

    assert(ipc_action_requires_focus(SHORTCUT_ACT_WS_SWITCH) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_WS_NEXT) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_WS_PREV) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MON_FOCUS_NEXT) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_MON_FOCUS_PREV) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_LAUNCHER) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_LAYOUT_NEXT) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_LOGOUT) == 0);
    assert(ipc_action_requires_focus(SHORTCUT_ACT_SLOT_RECALL) == 0);
}

static void echo_handler(void *userdata, const char *req_line, IpcBuf *resp) {
    int *calls = (int *)userdata;
    (*calls)++;
    IpcRequest req;
    if (!ipc_parse_request(req_line, &req)) {
        ipc_buf_append(resp, "{\"ok\":false,\"error\":\"invalid_request\"}\n");
        return;
    }
    ipc_buf_appendf(resp, "{\"ok\":true,\"kind\":%d}\n", (int)req.kind);
}

static int connect_unix(const char *path) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", path);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void test_socket_lifecycle(void) {
    char tmp_dir[] = "/tmp/muzuwm_test_ipc_XXXXXX";
    assert(mkdtemp(tmp_dir) != NULL);

    char sock_path[IPC_MAX_PATH_LEN];
    char target_path[IPC_MAX_PATH_LEN];
    char link_path[IPC_MAX_PATH_LEN];
    assert(snprintf(sock_path, sizeof(sock_path), "%s/wm.sock", tmp_dir) < (int)sizeof(sock_path));
    assert(snprintf(target_path, sizeof(target_path), "%s/target", tmp_dir) < (int)sizeof(target_path));
    assert(snprintf(link_path, sizeof(link_path), "%s/link.sock", tmp_dir) < (int)sizeof(link_path));

    /* 1. Pre-existing symlink must be rejected and left untouched */
    assert(symlink(target_path, link_path) == 0);
    IpcServer srv;
    ipc_server_init(&srv);
    assert(ipc_server_open(&srv, link_path) != 0);
    assert(srv.fd == -1 && srv.owns_path == 0);
    struct stat st;
    assert(lstat(link_path, &st) == 0 && S_ISLNK(st.st_mode));
    unlink(link_path);

    /* 2. Stale socket file is cleaned up and replaced with mode 0600 */
    int stale_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    assert(stale_fd >= 0);
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", sock_path);
    assert(bind(stale_fd, (struct sockaddr *)&addr, sizeof(addr)) == 0);
    close(stale_fd); /* leaves stale socket file on disk */

    assert(ipc_server_open(&srv, sock_path) == 0);
    assert(srv.fd >= 0 && srv.owns_path == 1);
    assert(lstat(sock_path, &st) == 0 && S_ISSOCK(st.st_mode));
    assert((st.st_mode & 0777) == 0600);

    /* 3. Second server while first is live fails without unlinking first socket */
    IpcServer srv2;
    ipc_server_init(&srv2);
    assert(ipc_server_open(&srv2, sock_path) != 0);
    assert(srv2.fd == -1 && srv2.owns_path == 0);
    assert(lstat(sock_path, &st) == 0 && S_ISSOCK(st.st_mode));
    ipc_server_close(&srv2);
    assert(lstat(sock_path, &st) == 0 && S_ISSOCK(st.st_mode));
    /* Drain the empty liveness probe connection queued on srv */
    int probe_calls = 0;
    (void)ipc_accept_and_serve(&srv, echo_handler, &probe_calls);
    assert(probe_calls == 0);

    /* 4. Valid request round-trip */
    int calls = 0;
    int cfd = connect_unix(sock_path);
    assert(cfd >= 0);
    assert(write(cfd, "version\n", 8) == 8);
    assert(ipc_accept_and_serve(&srv, echo_handler, &calls) == 1);
    assert(calls == 1);
    char resp[256];
    ssize_t rn = read(cfd, resp, sizeof(resp) - 1);
    assert(rn > 0);
    resp[rn] = '\0';
    assert(strstr(resp, "\"ok\":true") != NULL);
    close(cfd);

    /* 5. Overlong (>512 bytes) request rejected cleanly */
    calls = 0;
    cfd = connect_unix(sock_path);
    assert(cfd >= 0);
    char big[IPC_MAX_REQ_LEN + 64];
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\n';
    assert(write(cfd, big, sizeof(big)) == (ssize_t)sizeof(big));
    assert(ipc_accept_and_serve(&srv, echo_handler, &calls) == 1);
    assert(calls == 0);
    rn = read(cfd, resp, sizeof(resp) - 1);
    assert(rn > 0);
    resp[rn] = '\0';
    assert(strstr(resp, "\"ok\":false") != NULL);
    assert(strstr(resp, "too_long") != NULL);
    close(cfd);

    /* 6. Embedded NUL byte rejected as invalid_request (no silent truncation) */
    static const char nul_req1[] = "version\0\x07\n";
    static const char nul_req2[] = "state\0garbage\n";
    const char *nul_reqs[2] = { nul_req1, nul_req2 };
    size_t nul_lens[2] = { sizeof(nul_req1) - 1, sizeof(nul_req2) - 1 };
    for (int i = 0; i < 2; i++) {
        calls = 0;
        cfd = connect_unix(sock_path);
        assert(cfd >= 0);
        assert(write(cfd, nul_reqs[i], nul_lens[i]) == (ssize_t)nul_lens[i]);
        assert(ipc_accept_and_serve(&srv, echo_handler, &calls) == 1);
        assert(calls == 0);
        rn = read(cfd, resp, sizeof(resp) - 1);
        assert(rn > 0);
        resp[rn] = '\0';
        assert(strstr(resp, "\"ok\":false") != NULL);
        assert(strstr(resp, "\"error\":\"invalid_request\"") != NULL);
        close(cfd);
    }

    /* 7. Idle client sending 0 bytes times out cleanly */
    calls = 0;
    cfd = connect_unix(sock_path);
    assert(cfd >= 0);
    assert(ipc_accept_and_serve(&srv, echo_handler, &calls) == 1);
    assert(calls == 0);
    close(cfd);

    /* 8. ipc_server_close removes socket only when owns_path == 1 */
    srv.owns_path = 0;
    ipc_server_close(&srv);
    assert(lstat(sock_path, &st) == 0 && S_ISSOCK(st.st_mode));

    /* Reopen and close with owns_path == 1 */
    assert(ipc_server_open(&srv, sock_path) == 0);
    assert(srv.owns_path == 1);
    ipc_server_close(&srv);
    assert(lstat(sock_path, &st) != 0 && errno == ENOENT);

    rmdir(tmp_dir);
}

static void test_subscribe_broadcast(void) {
    int sp1[2], sp2[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, sp1) == 0);
    assert(socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, sp2) == 0);

    IpcServer srv;
    ipc_server_init(&srv);
    assert(ipc_subscribe_fd(&srv, sp1[0], IPC_EV_FOCUS) == 1);
    assert(ipc_subscribe_fd(&srv, sp2[0], IPC_EV_WORKSPACE) == 1);

    ipc_server_broadcast(&srv, IPC_EV_FOCUS, "focus", "{\"window\":\"0x1\"}");
    char buf[256];
    ssize_t n1 = read(sp1[1], buf, sizeof(buf) - 1);
    assert(n1 > 0);
    buf[n1] = '\0';
    assert(strstr(buf, "\"event\":\"focus\"") != NULL);
    assert(strstr(buf, "\"window\":\"0x1\"") != NULL);
    assert(read(sp2[1], buf, sizeof(buf) - 1) == -1 && (errno == EAGAIN || errno == EWOULDBLOCK));

    /* Closing peer causes automatic drop on next broadcast */
    close(sp2[1]);
    ipc_server_broadcast(&srv, IPC_EV_WORKSPACE, "workspace", "{\"current\":1}");
    assert(srv.subscribers[1].fd == -1);

    close(sp1[1]);
    ipc_server_close(&srv);
    assert(srv.subscribers[0].fd == -1);
}

int main(void) {
    test_socket_path();
    test_json_escape();
    test_ipc_buf();
    test_parse_request();
    test_action_policies();
    test_socket_lifecycle();
    test_subscribe_broadcast();
    printf("test_ipc: PASS\n");
    return 0;
}
