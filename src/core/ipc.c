// this for MUZU made in 2026-12-29 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "ipc.h"
#include "wm_state.h"

#ifndef MUZUWM_VERSION
#define MUZUWM_VERSION "unknown"
#endif

static int has_control_char(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (ch < 0x20 || ch == 0x7f) return 1;
    }
    return 0;
}

static int is_safe_display_char(unsigned char ch) {
    return (ch >= 'A' && ch <= 'Z') ||
           (ch >= 'a' && ch <= 'z') ||
           (ch >= '0' && ch <= '9') ||
           ch == '.' || ch == '_' || ch == ':' || ch == '-';
}

static void sanitize_display(const char *display, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    const char *src = (display && display[0] != '\0') ? display : "0";
    size_t i = 0;
    while (src[i] != '\0' && i + 1 < out_size) {
        unsigned char ch = (unsigned char)src[i];
        out[i] = is_safe_display_char(ch) ? (char)ch : '_';
        i++;
    }
    if (i == 0 && out_size >= 2) {
        out[0] = '0';
        i = 1;
    }
    out[i] = '\0';
}

int ipc_build_socket_path(const char *env_socket, const char *xdg_runtime,
                          const char *display, unsigned long uid,
                          char *out, size_t out_size) {
    if (!out || out_size == 0) return 0;
    out[0] = '\0';

    size_t limit = (out_size < IPC_MAX_PATH_LEN) ? out_size : IPC_MAX_PATH_LEN;
    if (limit <= 2) return 0;

    if (env_socket && env_socket[0] != '\0') {
        size_t len = strnlen(env_socket, limit);
        if (len >= limit || env_socket[0] != '/' || has_control_char(env_socket, len)) {
            return 0;
        }
        memcpy(out, env_socket, len + 1);
        return 1;
    }

    char san_disp[48];
    sanitize_display(display, san_disp, sizeof(san_disp));

    if (xdg_runtime && xdg_runtime[0] == '/') {
        size_t xlen = strnlen(xdg_runtime, limit);
        if (xlen < limit && !has_control_char(xdg_runtime, xlen)) {
            while (xlen > 1 && xdg_runtime[xlen - 1] == '/') {
                xlen--;
            }
            const char *sep = (xlen == 1 && xdg_runtime[0] == '/') ? "" : "/";
            int n = snprintf(out, limit, "%.*s%smuzuwm-%s.sock",
                             (int)xlen, xdg_runtime, sep, san_disp);
            if (n > 0 && (size_t)n < limit) {
                return 1;
            }
            out[0] = '\0';
        }
    }

    int n = snprintf(out, limit, "/tmp/muzuwm-%lu-%s.sock", uid, san_disp);
    if (n > 0 && (size_t)n < limit) {
        return 1;
    }
    out[0] = '\0';
    return 0;
}

int ipc_json_escape(const char *src, char *out, size_t out_size) {
    static const char hex[] = "0123456789abcdef";
    if (!out || out_size == 0) return 0;
    if (!src) {
        out[0] = '\0';
        return 1;
    }

    size_t pos = 0;
    for (const unsigned char *p = (const unsigned char *)src; *p != '\0'; p++) {
        unsigned char ch = *p;
        char esc[7];
        size_t elen = 0;
        switch (ch) {
            case '"':  esc[0] = '\\'; esc[1] = '"';  elen = 2; break;
            case '\\': esc[0] = '\\'; esc[1] = '\\'; elen = 2; break;
            case '\b': esc[0] = '\\'; esc[1] = 'b';  elen = 2; break;
            case '\f': esc[0] = '\\'; esc[1] = 'f';  elen = 2; break;
            case '\n': esc[0] = '\\'; esc[1] = 'n';  elen = 2; break;
            case '\r': esc[0] = '\\'; esc[1] = 'r';  elen = 2; break;
            case '\t': esc[0] = '\\'; esc[1] = 't';  elen = 2; break;
            default:
                if (ch < 0x20) {
                    esc[0] = '\\';
                    esc[1] = 'u';
                    esc[2] = '0';
                    esc[3] = '0';
                    esc[4] = hex[(ch >> 4) & 0x0f];
                    esc[5] = hex[ch & 0x0f];
                    elen = 6;
                } else {
                    esc[0] = (char)ch;
                    elen = 1;
                }
                break;
        }
        if (pos + elen >= out_size) {
            out[pos] = '\0';
            return 0;
        }
        memcpy(out + pos, esc, elen);
        pos += elen;
    }
    out[pos] = '\0';
    return 1;
}

int ipc_buf_init(IpcBuf *b, size_t init_cap) {
    if (!b) return 0;
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
    b->overflow = 0;

    if (init_cap == 0) init_cap = 256;
    if (init_cap > IPC_MAX_RESP_LEN) init_cap = IPC_MAX_RESP_LEN;

    char *p = malloc(init_cap);
    if (!p) {
        b->overflow = 1;
        return 0;
    }
    p[0] = '\0';
    b->data = p;
    b->cap = init_cap;
    return 1;
}

void ipc_buf_free(IpcBuf *b) {
    if (!b) return;
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
    b->overflow = 0;
}

static int ipc_buf_reserve(IpcBuf *b, size_t add_len) {
    if (!b || !b->data || b->overflow) return 0;
    if (add_len >= IPC_MAX_RESP_LEN || b->len >= IPC_MAX_RESP_LEN - add_len) {
        b->overflow = 1;
        return 0;
    }
    size_t needed = b->len + add_len + 1;
    if (needed <= b->cap) return 1;

    size_t new_cap = b->cap;
    while (new_cap < needed) {
        if (new_cap >= IPC_MAX_RESP_LEN / 2) {
            new_cap = IPC_MAX_RESP_LEN;
            break;
        }
        new_cap *= 2;
    }
    if (new_cap < needed) {
        b->overflow = 1;
        return 0;
    }
    char *np = realloc(b->data, new_cap);
    if (!np) {
        b->overflow = 1;
        return 0;
    }
    b->data = np;
    b->cap = new_cap;
    return 1;
}

int ipc_buf_append(IpcBuf *b, const char *s) {
    if (!b || !b->data || b->overflow) return 0;
    if (!s) return 1;
    size_t slen = strlen(s);
    if (slen == 0) return 1;
    if (!ipc_buf_reserve(b, slen)) return 0;
    memcpy(b->data + b->len, s, slen + 1);
    b->len += slen;
    return 1;
}

int ipc_buf_appendf(IpcBuf *b, const char *fmt, ...) {
    if (!b || !b->data || b->overflow || !fmt) return 0;

    va_list ap;
    va_start(ap, fmt);
    va_list ap_copy;
    va_copy(ap_copy, ap);
    int needed = vsnprintf(NULL, 0, fmt, ap_copy);
    va_end(ap_copy);

    if (needed < 0) {
        va_end(ap);
        b->overflow = 1;
        return 0;
    }
    if (!ipc_buf_reserve(b, (size_t)needed)) {
        va_end(ap);
        return 0;
    }
    int written = vsnprintf(b->data + b->len, b->cap - b->len, fmt, ap);
    va_end(ap);
    if (written < 0 || (size_t)written != (size_t)needed) {
        b->data[b->len] = '\0';
        b->overflow = 1;
        return 0;
    }
    b->len += (size_t)written;
    return 1;
}

static int parse_window_id(const char *s, unsigned long *out_id) {
    if (!s || !out_id || s[0] == '\0') return 0;
    int base = 10;
    const char *digits = s;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16;
        digits = s + 2;
        if (digits[0] == '\0') return 0;
    }
    for (const char *p = digits; *p != '\0'; p++) {
        unsigned char ch = (unsigned char)*p;
        int ok = (ch >= '0' && ch <= '9') ||
                 (base == 16 && ((ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F')));
        if (!ok) return 0;
    }
    errno = 0;
    char *end = NULL;
    unsigned long val = strtoul(s, &end, base);
    if (errno == ERANGE || !end || *end != '\0' || val == 0) {
        return 0;
    }
    *out_id = val;
    return 1;
}

int ipc_parse_request(const char *line, IpcRequest *out) {
    if (!line || !out) return 0;
    memset(out, 0, sizeof(*out));

    size_t raw_len = strnlen(line, IPC_MAX_REQ_LEN);
    if (raw_len >= IPC_MAX_REQ_LEN) return 0;

    char buf[IPC_MAX_REQ_LEN];
    memcpy(buf, line, raw_len);
    buf[raw_len] = '\0';

    /* Strip at most a single trailing LF/CR sequence */
    size_t end = raw_len;
    if (end > 0 && buf[end - 1] == '\n') end--;
    if (end > 0 && buf[end - 1] == '\r') end--;
    buf[end] = '\0';

    /* Reject any embedded control chars (including mid-line CR/LF) */
    for (size_t i = 0; i < end; i++) {
        unsigned char ch = (unsigned char)buf[i];
        if ((ch < 0x20 && ch != '\t') || ch == 0x7f) {
            return 0;
        }
    }

    char *p = buf;
    while (*p == ' ' || *p == '\t') p++;
    size_t len = strlen(p);
    while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t')) {
        p[--len] = '\0';
    }
    if (len == 0) return 0;

    char *verb = p;
    while (*p != '\0' && *p != ' ' && *p != '\t') p++;
    char *arg = p;
    if (*p != '\0') {
        *p = '\0';
        arg = p + 1;
        while (*arg == ' ' || *arg == '\t') arg++;
    }

    if (strcmp(verb, "version") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_VERSION;
        return 1;
    }
    if (strcmp(verb, "state") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_STATE;
        return 1;
    }
    if (strcmp(verb, "workspaces") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_WORKSPACES;
        return 1;
    }
    if (strcmp(verb, "monitors") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_MONITORS;
        return 1;
    }
    if (strcmp(verb, "clients") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_CLIENTS;
        return 1;
    }
    if (strcmp(verb, "reload") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_RELOAD;
        return 1;
    }
    if (strcmp(verb, "get_tree") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_GET_TREE;
        return 1;
    }
    if (strcmp(verb, "restart") == 0) {
        if (arg[0] != '\0') return 0;
        out->kind = IPC_REQ_RESTART;
        return 1;
    }
    if (strcmp(verb, "subscribe") == 0) {
        unsigned int mask = 0;
        if (!ipc_parse_event_mask(arg, &mask)) return 0;
        out->kind = IPC_REQ_SUBSCRIBE;
        out->event_mask = mask;
        return 1;
    }
    if (strcmp(verb, "focus") == 0) {
        unsigned long wid = 0;
        if (!parse_window_id(arg, &wid)) return 0;
        out->kind = IPC_REQ_FOCUS;
        out->window_id = wid;
        return 1;
    }
    if (strcmp(verb, "ping") == 0) {
        unsigned long wid = 0;
        if (!parse_window_id(arg, &wid)) return 0;
        out->kind = IPC_REQ_PING;
        out->window_id = wid;
        return 1;
    }
    if (strcmp(verb, "cmd") == 0) {
        size_t alen = strlen(arg);
        if (alen == 0 || alen >= sizeof(out->arg)) return 0;
        out->kind = IPC_REQ_CMD;
        memcpy(out->arg, arg, alen + 1);
        return 1;
    }
    return 0;
}

int ipc_parse_event_mask(const char *csv, unsigned int *out_mask) {
    if (!csv || !out_mask || csv[0] == '\0') return 0;
    unsigned int mask = 0;
    const char *p = csv;
    while (*p != '\0') {
        while (*p == ' ' || *p == '\t') p++;
        const char *start = p;
        while (*p != '\0' && *p != ',') p++;
        const char *end = p;
        while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
        size_t len = (size_t)(end - start);
        if (len == 0) return 0;
        if (len == 3 && strncmp(start, "all", 3) == 0) {
            mask |= IPC_EV_ALL;
        } else if (len == 5 && strncmp(start, "focus", 5) == 0) {
            mask |= IPC_EV_FOCUS;
        } else if (len == 9 && strncmp(start, "workspace", 9) == 0) {
            mask |= IPC_EV_WORKSPACE;
        } else if (len == 6 && strncmp(start, "window", 6) == 0) {
            mask |= IPC_EV_WINDOW;
        } else if (len == 5 && strncmp(start, "title", 5) == 0) {
            mask |= IPC_EV_TITLE;
        } else if (len == 7 && strncmp(start, "monitor", 7) == 0) {
            mask |= IPC_EV_MONITOR;
        } else if (len == 8 && strncmp(start, "shutdown", 8) == 0) {
            mask |= IPC_EV_SHUTDOWN;
        } else {
            return 0;
        }
        if (*p == ',') {
            p++;
            if (*p == '\0') return 0;
        }
    }
    if (mask == 0) return 0;
    *out_mask = mask;
    return 1;
}

int ipc_is_action_allowed(ShortcutActionType type) {
    switch (type) {
        case SHORTCUT_ACT_TILE_LEFT:
        case SHORTCUT_ACT_TILE_RIGHT:
        case SHORTCUT_ACT_MAXIMIZE:
        case SHORTCUT_ACT_FULLSCREEN:
        case SHORTCUT_ACT_FLOAT:
        case SHORTCUT_ACT_CLOSE:
        case SHORTCUT_ACT_MINIMIZE:
        case SHORTCUT_ACT_LAUNCHER:
        case SHORTCUT_ACT_LAYOUT_NEXT:
        case SHORTCUT_ACT_WS_SWITCH:
        case SHORTCUT_ACT_WS_MOVE:
        case SHORTCUT_ACT_WS_NEXT:
        case SHORTCUT_ACT_WS_PREV:
        case SHORTCUT_ACT_SLOT_RECALL:
        case SHORTCUT_ACT_MON_FOCUS_NEXT:
        case SHORTCUT_ACT_MON_FOCUS_PREV:
        case SHORTCUT_ACT_MON_MOVE_NEXT:
        case SHORTCUT_ACT_MON_MOVE_PREV:
        case SHORTCUT_ACT_FOCUS_WEST:
        case SHORTCUT_ACT_FOCUS_EAST:
        case SHORTCUT_ACT_FOCUS_NORTH:
        case SHORTCUT_ACT_FOCUS_SOUTH:
        case SHORTCUT_ACT_SWAP_WEST:
        case SHORTCUT_ACT_SWAP_EAST:
        case SHORTCUT_ACT_SWAP_NORTH:
        case SHORTCUT_ACT_SWAP_SOUTH:
        case SHORTCUT_ACT_ROTATE_CW:
        case SHORTCUT_ACT_ROTATE_CCW:
        case SHORTCUT_ACT_FLIP_H:
        case SHORTCUT_ACT_FLIP_V:
        case SHORTCUT_ACT_BALANCE:
        case SHORTCUT_ACT_EQUALIZE:
        case SHORTCUT_ACT_LOGOUT:
            return 1;
        case SHORTCUT_ACT_NONE:
        case SHORTCUT_ACT_EXEC:
        case SHORTCUT_ACT_ALTTAB_NEXT:
        case SHORTCUT_ACT_ALTTAB_SAME_APP:
        case SHORTCUT_ACT_MOVE_WINDOW:
        case SHORTCUT_ACT_RESIZE_WINDOW:
        default:
            return 0;
    }
}

int ipc_action_requires_focus(ShortcutActionType type) {
    switch (type) {
        case SHORTCUT_ACT_TILE_LEFT:
        case SHORTCUT_ACT_TILE_RIGHT:
        case SHORTCUT_ACT_MAXIMIZE:
        case SHORTCUT_ACT_FULLSCREEN:
        case SHORTCUT_ACT_FLOAT:
        case SHORTCUT_ACT_CLOSE:
        case SHORTCUT_ACT_MINIMIZE:
        case SHORTCUT_ACT_WS_MOVE:
        case SHORTCUT_ACT_MON_MOVE_NEXT:
        case SHORTCUT_ACT_MON_MOVE_PREV:
        case SHORTCUT_ACT_FOCUS_WEST:
        case SHORTCUT_ACT_FOCUS_EAST:
        case SHORTCUT_ACT_FOCUS_NORTH:
        case SHORTCUT_ACT_FOCUS_SOUTH:
        case SHORTCUT_ACT_SWAP_WEST:
        case SHORTCUT_ACT_SWAP_EAST:
        case SHORTCUT_ACT_SWAP_NORTH:
        case SHORTCUT_ACT_SWAP_SOUTH:
        case SHORTCUT_ACT_ROTATE_CW:
        case SHORTCUT_ACT_ROTATE_CCW:
        case SHORTCUT_ACT_FLIP_H:
        case SHORTCUT_ACT_FLIP_V:
        case SHORTCUT_ACT_BALANCE:
        case SHORTCUT_ACT_EQUALIZE:
            return 1;
        default:
            return 0;
    }
}

static unsigned long long ipc_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL +
           (unsigned long long)(ts.tv_nsec / 1000000L);
}

static int make_nonblock_cloexec(int fd) {
    int fdf = fcntl(fd, F_GETFD);
    if (fdf < 0 || fcntl(fd, F_SETFD, fdf | FD_CLOEXEC) != 0) return -1;
    int fl = fcntl(fd, F_GETFL);
    if (fl < 0 || fcntl(fd, F_SETFL, fl | O_NONBLOCK) != 0) return -1;
    return 0;
}

static int open_unix_socket_nb(void) {
    int fd;
#ifdef SOCK_CLOEXEC
    fd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd >= 0) return fd;
    if (errno != EINVAL && errno != EPROTOTYPE) return -1;
#endif
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    if (make_nonblock_cloexec(fd) != 0) {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

static int accept_unix_nb(int listen_fd) {
    int cfd;
#if defined(SOCK_CLOEXEC) && defined(SOCK_NONBLOCK)
    cfd = accept4(listen_fd, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (cfd >= 0) return cfd;
    if (errno != ENOSYS && errno != EINVAL) return -1;
#endif
    cfd = accept(listen_fd, NULL, NULL);
    if (cfd < 0) return -1;
    if (make_nonblock_cloexec(cfd) != 0) {
        close(cfd);
        errno = EAGAIN;
        return -1;
    }
    return cfd;
}

void ipc_server_init(IpcServer *srv) {
    if (!srv) return;
    srv->fd = -1;
    srv->path[0] = '\0';
    srv->owns_path = 0;
    srv->current_cfd = -1;
    srv->keep_current_fd = 0;
    srv->current_sub_slot = -1;
    for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
        srv->subscribers[i].fd = -1;
        srv->subscribers[i].mask = 0;
    }
}

int ipc_server_open(IpcServer *srv, const char *path) {
    if (!srv || !path || path[0] != '/') {
        errno = EINVAL;
        return -1;
    }

    struct sockaddr_un addr;
    size_t max_len = (sizeof(addr.sun_path) < IPC_MAX_PATH_LEN)
                         ? sizeof(addr.sun_path)
                         : IPC_MAX_PATH_LEN;
    size_t plen = strnlen(path, max_len);
    if (plen == 0 || plen >= max_len || has_control_char(path, plen)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, path, plen + 1);

    struct stat st;
    if (lstat(path, &st) == 0) {
        if (S_ISLNK(st.st_mode)) {
            errno = ELOOP;
            return -1;
        }
        if (!S_ISSOCK(st.st_mode)) {
            errno = EEXIST;
            return -1;
        }
        if (st.st_uid != geteuid()) {
            errno = EACCES;
            return -1;
        }

        int probe = open_unix_socket_nb();
        if (probe < 0) return -1;
        int cr = connect(probe, (struct sockaddr *)&addr, sizeof(addr));
        int cerr = errno;
        close(probe);
        if (cr == 0 || cerr != ECONNREFUSED) {
            errno = (cr == 0) ? EADDRINUSE : cerr;
            return -1;
        }

        /* Re-verify right before unlinking stale socket */
        struct stat st2;
        if (lstat(path, &st2) != 0 || S_ISLNK(st2.st_mode) ||
            !S_ISSOCK(st2.st_mode) || st2.st_uid != geteuid() ||
            st2.st_dev != st.st_dev || st2.st_ino != st.st_ino) {
            errno = EEXIST;
            return -1;
        }
        if (unlink(path) != 0) return -1;
    } else if (errno != ENOENT) {
        return -1;
    }

    int fd = open_unix_socket_nb();
    if (fd < 0) return -1;

    mode_t old_umask = umask(0077);
    int br = bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    int berr = errno;
    umask(old_umask);
    if (br != 0) {
        close(fd);
        errno = berr;
        return -1;
    }

    if (chmod(path, 0600) != 0) {
        int cerr = errno;
        close(fd);
        unlink(path);
        errno = cerr;
        return -1;
    }

    if (listen(fd, 16) != 0) {
        int lerr = errno;
        close(fd);
        unlink(path);
        errno = lerr;
        return -1;
    }

    if (srv->fd >= 0) {
        ipc_server_close(srv);
    }
    srv->fd = fd;
    memcpy(srv->path, path, plen + 1);
    srv->owns_path = 1;
    return 0;
}

void ipc_server_close(IpcServer *srv) {
    if (!srv) return;
    for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
        if (srv->subscribers[i].fd >= 0) {
            close(srv->subscribers[i].fd);
            srv->subscribers[i].fd = -1;
            srv->subscribers[i].mask = 0;
        }
    }
    if (srv->fd >= 0) {
        close(srv->fd);
        srv->fd = -1;
    }
    if (srv->owns_path && srv->path[0] != '\0') {
        unlink(srv->path);
    }
    srv->path[0] = '\0';
    srv->owns_path = 0;
}

int ipc_subscribe_fd(IpcServer *srv, int fd, unsigned int mask) {
    if (!srv || fd < 0 || mask == 0) return 0;
    for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
        if (srv->subscribers[i].fd < 0) {
            srv->subscribers[i].fd = fd;
            srv->subscribers[i].mask = mask;
            srv->current_sub_slot = i;
            return 1;
        }
    }
    return 0;
}

void ipc_server_drop_subscriber(IpcServer *srv, int slot) {
    if (!srv || slot < 0 || slot >= IPC_MAX_SUBSCRIBERS) return;
    if (srv->subscribers[slot].fd >= 0) {
        close(srv->subscribers[slot].fd);
    }
    srv->subscribers[slot].fd = -1;
    srv->subscribers[slot].mask = 0;
}

void ipc_server_broadcast(IpcServer *srv, unsigned int mask,
                          const char *event_name, const char *json_payload) {
    if (!srv || mask == 0 || !event_name || !json_payload) return;
    int any = 0;
    for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
        if (srv->subscribers[i].fd >= 0 && (srv->subscribers[i].mask & mask) != 0) {
            any = 1;
            break;
        }
    }
    if (!any) return;

    IpcBuf msg;
    if (!ipc_buf_init(&msg, 256)) return;
    char esc_ev[64];
    ipc_json_escape(event_name, esc_ev, sizeof(esc_ev));
    ipc_buf_appendf(&msg, "{\"event\":\"%s\",\"data\":%s}\n", esc_ev, json_payload);
    if (!msg.overflow && msg.data && msg.len > 0) {
        for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
            int sfd = srv->subscribers[i].fd;
            if (sfd < 0 || (srv->subscribers[i].mask & mask) == 0) continue;
            ssize_t n = send(sfd, msg.data, msg.len, MSG_NOSIGNAL | MSG_DONTWAIT);
            if (n < 0 || (size_t)n != msg.len) {
                ipc_server_drop_subscriber(srv, i);
            }
        }
    }
    ipc_buf_free(&msg);
}

static int ipc_write_all(int fd, const char *data, size_t len, unsigned long long deadline_ms) {
    size_t sent = 0;
    while (sent < len) {
        unsigned long long now = ipc_monotonic_ms();
        if (now >= deadline_ms) return -1;
        int rem_ms = (int)(deadline_ms - now);

        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLOUT;
        pfd.revents = 0;
        int pr = poll(&pfd, 1, rem_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (pr == 0) return -1;

        ssize_t n = send(fd, data + sent, len - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
            return -1;
        }
        if (n == 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

/* Returns: 1 = complete line in out, 0 = timeout/eof/error, -1 = too_long, -2 = invalid (embedded NUL) */
static int ipc_read_request_line(int fd, char *out, size_t out_size, unsigned long long deadline_ms) {
    if (!out || out_size < 2) return 0;
    size_t pos = 0;
    while (1) {
        unsigned long long now = ipc_monotonic_ms();
        if (now >= deadline_ms) return 0;
        int rem_ms = (int)(deadline_ms - now);

        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        int pr = poll(&pfd, 1, rem_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return 0;
        }
        if (pr == 0) return 0;

        char chunk[IPC_MAX_REQ_LEN];
        ssize_t n = recv(fd, chunk, sizeof(chunk), 0);
        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
            return 0;
        }
        if (n == 0) return 0;

        for (ssize_t i = 0; i < n; i++) {
            char ch = chunk[i];
            if (ch == '\0') {
                out[0] = '\0';
                return -2;
            }
            if (ch == '\n') {
                out[pos] = '\0';
                return 1;
            }
            if (pos + 1 >= out_size) {
                out[0] = '\0';
                return -1;
            }
            out[pos++] = ch;
        }
    }
}

int ipc_accept_and_serve(IpcServer *srv, IpcRequestHandler handler, void *userdata) {
    if (!srv || srv->fd < 0 || !handler) return 0;

    int handled = 0;
    int eintr_retries = 0;
    while (handled < IPC_MAX_ACCEPTS_PER_TICK) {
        int cfd = accept_unix_nb(srv->fd);
        if (cfd < 0) {
            if (errno == EINTR && eintr_retries++ < 4) continue;
            break;
        }
        eintr_retries = 0;
        handled++;

        struct ucred cred;
        socklen_t cred_len = sizeof(cred);
        if (getsockopt(cfd, SOL_SOCKET, SO_PEERCRED, &cred, &cred_len) != 0 ||
            cred_len != sizeof(cred) || cred.uid != geteuid()) {
            close(cfd);
            continue;
        }

        unsigned long long read_deadline = ipc_monotonic_ms() + IPC_CLIENT_TIMEOUT_MS;
        char req_line[IPC_MAX_REQ_LEN];
        int rr = ipc_read_request_line(cfd, req_line, sizeof(req_line), read_deadline);
        if (rr == -1) {
            static const char err_too_long[] = "{\"ok\":false,\"error\":\"request_too_long\"}\n";
            unsigned long long write_deadline = ipc_monotonic_ms() + IPC_CLIENT_TIMEOUT_MS;
            ipc_write_all(cfd, err_too_long, sizeof(err_too_long) - 1, write_deadline);
            close(cfd);
            continue;
        }
        if (rr == -2) {
            static const char err_invalid[] = "{\"ok\":false,\"error\":\"invalid_request\"}\n";
            unsigned long long write_deadline = ipc_monotonic_ms() + IPC_CLIENT_TIMEOUT_MS;
            ipc_write_all(cfd, err_invalid, sizeof(err_invalid) - 1, write_deadline);
            close(cfd);
            continue;
        }
        if (rr == 0) {
            close(cfd);
            continue;
        }

        IpcBuf resp;
        if (!ipc_buf_init(&resp, 512)) {
            static const char err_oom[] = "{\"ok\":false,\"error\":\"out_of_memory\"}\n";
            unsigned long long write_deadline = ipc_monotonic_ms() + IPC_CLIENT_TIMEOUT_MS;
            ipc_write_all(cfd, err_oom, sizeof(err_oom) - 1, write_deadline);
            close(cfd);
            continue;
        }

        srv->current_cfd = cfd;
        srv->keep_current_fd = 0;
        srv->current_sub_slot = -1;
        handler(userdata, req_line, &resp);

        int write_ok = 0;
        unsigned long long write_deadline = ipc_monotonic_ms() + IPC_CLIENT_TIMEOUT_MS;
        if (resp.overflow || !resp.data) {
            static const char err_big[] = "{\"ok\":false,\"error\":\"response_too_large\"}\n";
            ipc_write_all(cfd, err_big, sizeof(err_big) - 1, write_deadline);
        } else {
            if (resp.len == 0 || resp.data[resp.len - 1] != '\n') {
                if (!ipc_buf_append(&resp, "\n")) {
                    static const char err_big[] = "{\"ok\":false,\"error\":\"response_too_large\"}\n";
                    ipc_write_all(cfd, err_big, sizeof(err_big) - 1, write_deadline);
                    ipc_buf_free(&resp);
                    if (srv->keep_current_fd && srv->current_sub_slot >= 0) {
                        ipc_server_drop_subscriber(srv, srv->current_sub_slot);
                    } else {
                        close(cfd);
                    }
                    srv->current_cfd = -1;
                    srv->keep_current_fd = 0;
                    srv->current_sub_slot = -1;
                    continue;
                }
            }
            write_ok = (ipc_write_all(cfd, resp.data, resp.len, write_deadline) == 0);
        }

        ipc_buf_free(&resp);
        if (srv->keep_current_fd) {
            if (!write_ok && srv->current_sub_slot >= 0) {
                ipc_server_drop_subscriber(srv, srv->current_sub_slot);
            }
        } else {
            close(cfd);
        }
        srv->current_cfd = -1;
        srv->keep_current_fd = 0;
        srv->current_sub_slot = -1;
    }
    return handled;
}

static int ipc_rect_client_monitor_idx(const WmState *st, const Client *c) {
    if (!st || st->monitor_count <= 0 || !c) return 0;
    int best = 0;
    long long best_area = -1;
    int prim = 0;
    for (int i = 0; i < st->monitor_count; i++) {
        const Monitor *m = &st->monitors[i];
        if (m->primary) prim = i;
        int ix0 = (c->x > m->x) ? c->x : m->x;
        int iy0 = (c->y > m->y) ? c->y : m->y;
        int ix1 = (c->x + c->width < m->x + m->width) ? (c->x + c->width) : (m->x + m->width);
        int iy1 = (c->y + c->height < m->y + m->height) ? (c->y + c->height) : (m->y + m->height);
        if (ix1 > ix0 && iy1 > iy0) {
            long long area = (long long)(ix1 - ix0) * (long long)(iy1 - iy0);
            if (area > best_area) {
                best_area = area;
                best = i;
            }
        }
    }
    return (best_area > 0) ? best : prim;
}

void ipc_format_state_json(const WmState *st, IpcBuf *out) {
    if (!st || !out) return;
    int client_count = 0;
    unsigned long focused_win = 0;
    for (const Client *c = st->clients; c; c = c->next) {
        client_count++;
        if (focused_win == 0 && c->is_focused && !c->is_minimized &&
            (c->workspace == st->cfg.current_workspace || c->is_sticky)) {
            focused_win = (unsigned long)c->win;
        }
    }
    char esc_ver[128];
    ipc_json_escape(MUZUWM_VERSION, esc_ver, sizeof(esc_ver));
    const char *mode_str = (st->new_window_behavior == CLIENT_TILED) ? "tiled" : "floating";

    ipc_buf_appendf(out,
                    "{\"ok\":true,\"version\":\"%s\",\"workspace\":%d,"
                    "\"num_workspaces\":%d,\"monitor_count\":%d,\"mode\":\"%s\","
                    "\"client_count\":%d,\"focused_window\":",
                    esc_ver, st->cfg.current_workspace, st->num_workspaces,
                    st->monitor_count, mode_str, client_count);
    if (focused_win != 0) {
        ipc_buf_appendf(out, "\"0x%lx\"", focused_win);
    } else {
        ipc_buf_append(out, "null");
    }
    if (st->session.client_id[0] != '\0') {
        char esc_sm[SESSION_MAX_CLIENT_ID * 6 + 1];
        ipc_json_escape(st->session.client_id, esc_sm, sizeof(esc_sm));
        ipc_buf_appendf(out, ",\"sm_client_id\":\"%s\"", esc_sm);
    } else {
        ipc_buf_append(out, ",\"sm_client_id\":null");
    }
    ipc_buf_appendf(out,
                    ",\"xi2\":{\"enabled\":%s,\"major\":%d,\"minor\":%d,"
                    "\"devices\":%d,\"pointers\":%d,\"keyboards\":%d}}\n",
                    st->xi2.enabled ? "true" : "false",
                    st->xi2.major, st->xi2.minor,
                    st->xi2.device_count, st->xi2.pointer_count, st->xi2.keyboard_count);
}

void ipc_format_workspaces_json(const WmState *st, IpcBuf *out) {
    if (!st || !out) return;
    ipc_buf_appendf(out, "{\"ok\":true,\"current\":%d,\"count\":%d,\"workspaces\":[",
                    st->cfg.current_workspace, st->num_workspaces);
    for (int ws = 0; ws < st->num_workspaces; ws++) {
        int count = 0;
        for (const Client *c = st->clients; c; c = c->next) {
            if (c->is_sticky || c->workspace == ws) count++;
        }
        ipc_buf_appendf(out,
                        "%s{\"index\":%d,\"number\":%d,\"active\":%s,\"client_count\":%d}",
                        (ws > 0) ? "," : "", ws, ws + 1,
                        (ws == st->cfg.current_workspace) ? "true" : "false",
                        count);
    }
    ipc_buf_append(out, "]}\n");
}

void ipc_format_monitors_json(const WmState *st, IpcBuf *out) {
    if (!st || !out) return;
    ipc_buf_appendf(out, "{\"ok\":true,\"count\":%d,\"monitors\":[", st->monitor_count);
    for (int i = 0; i < st->monitor_count; i++) {
        const Monitor *m = &st->monitors[i];
        int wax = m->x + m->left_inset;
        int way = m->y + m->top_inset;
        int waw = m->width - m->left_inset - m->right_inset;
        int wah = m->height - m->top_inset - m->bottom_inset;
        if (waw < 0) waw = 0;
        if (wah < 0) wah = 0;
        ipc_buf_appendf(out,
                        "%s{\"index\":%d,\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d,"
                        "\"workarea\":{\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d},"
                        "\"primary\":%s}",
                        (i > 0) ? "," : "", i,
                        m->x, m->y, m->width, m->height,
                        wax, way, waw, wah,
                        m->primary ? "true" : "false");
    }
    ipc_buf_append(out, "]}\n");
}

void ipc_format_clients_json(const WmState *st, IpcBuf *out) {
    if (!st || !out) return;
    ipc_buf_append(out, "{\"ok\":true,\"clients\":[");
    int first = 1;
    for (const Client *c = st->clients; c; c = c->next) {
        char esc_title[sizeof(c->title) * 6 + 1];
        ipc_json_escape(c->title, esc_title, sizeof(esc_title));
        char esc_role[sizeof(c->role) * 6 + 1];
        ipc_json_escape(c->role, esc_role, sizeof(esc_role));
        int mon_idx = ipc_rect_client_monitor_idx(st, c);
        const char *mode_str = (c->mode == CLIENT_TILED) ? "tiled" : "floating";
        ipc_buf_appendf(out,
                        "%s{\"window\":\"0x%lx\",\"frame\":\"0x%lx\",\"title\":\"%s\","
                        "\"pid\":%lu,\"role\":\"%s\","
                        "\"workspace\":%d,\"monitor\":%d,"
                        "\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d,"
                        "\"mode\":\"%s\",\"focused\":%s,\"minimized\":%s,"
                        "\"maximized\":%s,\"fullscreen\":%s,\"sticky\":%s,\"hung\":%s}",
                        first ? "" : ",",
                        (unsigned long)c->win, (unsigned long)c->frame, esc_title,
                        c->pid, esc_role,
                        c->workspace, mon_idx,
                        c->x, c->y, c->width, c->height,
                        mode_str,
                        c->is_focused ? "true" : "false",
                        c->is_minimized ? "true" : "false",
                        c->is_maximized ? "true" : "false",
                        c->is_fullscreen ? "true" : "false",
                        c->is_sticky ? "true" : "false",
                        c->is_hung ? "true" : "false");
        first = 0;
        if (out->overflow) break;
    }
    ipc_buf_append(out, "]}\n");
}

static void ipc_format_bsp_node_json(const BspNode *node, BspRect rect,
                                     const Client *clients, IpcBuf *out) {
    if (!node || !out || out->overflow) return;
    if (!node->first_child && !node->second_child) {
        const Client *c = NULL;
        if (node->win != None) {
            for (const Client *cur = clients; cur; cur = cur->next) {
                if (cur->win == node->win) {
                    c = cur;
                    break;
                }
            }
        }
        char esc_title[sizeof(c->title) * 6 + 1];
        ipc_json_escape(c ? c->title : "", esc_title, sizeof(esc_title));
        ipc_buf_appendf(out,
                        "{\"type\":\"leaf\",\"window\":\"0x%lx\",\"title\":\"%s\","
                        "\"rect\":{\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d}}",
                        (unsigned long)node->win, esc_title,
                        rect.x, rect.y, rect.width, rect.height);
        return;
    }

    BspRect r1 = rect, r2 = rect;
    const char *split_name = (node->split_type == BSP_SPLIT_VERTICAL) ? "vertical" : "horizontal";
    if (node->split_type == BSP_SPLIT_VERTICAL) {
        int split = (int)(rect.width * node->split_ratio + 0.5);
        if (split < 0) split = 0;
        if (split > rect.width) split = rect.width;
        r1.width = split;
        r2.x = rect.x + split;
        r2.width = rect.width - split;
    } else {
        int split = (int)(rect.height * node->split_ratio + 0.5);
        if (split < 0) split = 0;
        if (split > rect.height) split = rect.height;
        r1.height = split;
        r2.y = rect.y + split;
        r2.height = rect.height - split;
    }

    ipc_buf_appendf(out,
                    "{\"type\":\"split\",\"split\":\"%s\",\"ratio\":%.3f,"
                    "\"rect\":{\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d},\"first\":",
                    split_name, node->split_ratio,
                    rect.x, rect.y, rect.width, rect.height);
    if (node->first_child) {
        ipc_format_bsp_node_json(node->first_child, r1, clients, out);
    } else {
        ipc_buf_append(out, "null");
    }
    ipc_buf_append(out, ",\"second\":");
    if (node->second_child) {
        ipc_format_bsp_node_json(node->second_child, r2, clients, out);
    } else {
        ipc_buf_append(out, "null");
    }
    ipc_buf_append(out, "}");
}

void ipc_format_tree_json(const WmState *st, IpcBuf *out) {
    if (!st || !out) return;
    int mcount = (st->monitor_count > 0) ? st->monitor_count : 1;
    if (mcount > MAX_MONITORS) mcount = MAX_MONITORS;
    int ws_count = (st->num_workspaces > 0) ? st->num_workspaces : 1;
    if (ws_count > MAX_WORKSPACE_COUNT) ws_count = MAX_WORKSPACE_COUNT;

    ipc_buf_append(out, "{\"ok\":true,\"monitors\":[");
    for (int m = 0; m < mcount; m++) {
        BspRect bounds;
        int mx = 0, my = 0, mw = st->total_screen_w, mh = st->total_screen_h, primary = 1;
        if (st->monitor_count > 0) {
            const Monitor *mon = &st->monitors[m];
            mx = mon->x;
            my = mon->y;
            mw = mon->width;
            mh = mon->height;
            primary = mon->primary ? 1 : 0;
            bounds.x = mon->x + mon->left_inset;
            bounds.y = mon->y + mon->top_inset;
            bounds.width = mon->width - mon->left_inset - mon->right_inset;
            bounds.height = mon->height - mon->top_inset - mon->bottom_inset;
        } else {
            bounds.x = st->cfg.mon_x + st->cfg.left_inset;
            bounds.y = st->cfg.mon_y + st->cfg.top_inset;
            bounds.width = st->cfg.screen_width - st->cfg.left_inset - st->cfg.right_inset;
            bounds.height = st->cfg.screen_height - st->cfg.top_inset - st->cfg.bottom_inset;
        }
        if (bounds.width < 0) bounds.width = 0;
        if (bounds.height < 0) bounds.height = 0;

        ipc_buf_appendf(out,
                        "%s{\"index\":%d,\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d,"
                        "\"primary\":%s,\"workspaces\":[",
                        (m > 0) ? "," : "", m, mx, my, mw, mh,
                        primary ? "true" : "false");
        for (int ws = 0; ws < ws_count; ws++) {
            ipc_buf_appendf(out, "%s{\"index\":%d,\"active\":%s,\"bsp\":",
                            (ws > 0) ? "," : "", ws,
                            (ws == st->cfg.current_workspace) ? "true" : "false");
            if (st->bsp_trees[m][ws].root) {
                ipc_format_bsp_node_json(st->bsp_trees[m][ws].root, bounds, st->clients, out);
            } else {
                ipc_buf_append(out, "null");
            }
            ipc_buf_append(out, ",\"floating\":[");
            int first_fl = 1;
            for (const Client *c = st->clients; c; c = c->next) {
                if (c->mode == CLIENT_TILED && !c->is_maximized) continue;
                if (!c->is_sticky && c->workspace != ws) continue;
                if (ipc_rect_client_monitor_idx(st, c) != m) continue;
                char esc_title[sizeof(c->title) * 6 + 1];
                ipc_json_escape(c->title, esc_title, sizeof(esc_title));
                ipc_buf_appendf(out,
                                "%s{\"window\":\"0x%lx\",\"title\":\"%s\","
                                "\"rect\":{\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d}}",
                                first_fl ? "" : ",",
                                (unsigned long)c->win, esc_title,
                                c->x, c->y, c->width, c->height);
                first_fl = 0;
                if (out->overflow) break;
            }
            ipc_buf_append(out, "]}");
            if (out->overflow) break;
        }
        ipc_buf_append(out, "]}");
        if (out->overflow) break;
    }
    ipc_buf_append(out, "]}\n");
}

void ipc_broadcast_event(WmState *st, unsigned int mask,
                         const char *event_name, const char *json_payload) {
    if (!st) return;
    ipc_server_broadcast(&st->ipc, mask, event_name, json_payload);
}
