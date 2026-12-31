#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pwd.h>
#include <X11/Xatom.h>
#include "session.h"

#ifdef HAVE_SM
#include <X11/ICE/ICElib.h>
#include <X11/SM/SMlib.h>
#endif

int session_validate_client_id(const char *id) {
    if (!id || id[0] == '\0') return 0;
    size_t len = 0;
    for (const unsigned char *p = (const unsigned char *)id; *p != '\0'; p++) {
        if (*p < 0x21 || *p > 0x7E) return 0;
        len++;
        if (len > SESSION_MAX_CLIENT_ID) return 0;
    }
    return 1;
}

void session_publish_client_id(Display *dpy, Window root, Window check_win,
                               Atom sm_client_id_atom, const SessionState *ss) {
    if (!dpy || sm_client_id_atom == None || !ss || !ss->connected || ss->client_id[0] == '\0') return;
    int len = (int)strnlen(ss->client_id, SESSION_MAX_CLIENT_ID);
    if (check_win != None) {
        XChangeProperty(dpy, check_win, sm_client_id_atom, XA_STRING, 8,
                        PropModeReplace, (const unsigned char *)ss->client_id, len);
    }
    if (root != None) {
        XChangeProperty(dpy, root, sm_client_id_atom, XA_STRING, 8,
                        PropModeReplace, (const unsigned char *)ss->client_id, len);
    }
}

#ifdef HAVE_SM
static void sm_set_card8_prop(SmcConn conn, const char *name, const char *val) {
    if (!conn || !name || !val) return;
    SmPropValue prop_val;
    prop_val.length = (int)strlen(val);
    prop_val.value = (SmPointer)val;
    SmProp prop;
    prop.name = (char *)name;
    prop.type = (char *)SmARRAY8;
    prop.num_vals = 1;
    prop.vals = &prop_val;
    SmProp *list[1] = { &prop };
    SmcSetProperties(conn, 1, list);
}

static void sm_set_list_prop(SmcConn conn, const char *name, const char **vals, int count) {
    if (!conn || !name || !vals || count <= 0 || count > 8) return;
    SmPropValue pvals[8];
    for (int i = 0; i < count; i++) {
        pvals[i].length = (int)strlen(vals[i]);
        pvals[i].value = (SmPointer)vals[i];
    }
    SmProp prop;
    prop.name = (char *)name;
    prop.type = (char *)SmLISTofARRAY8;
    prop.num_vals = count;
    prop.vals = pvals;
    SmProp *list[1] = { &prop };
    SmcSetProperties(conn, 1, list);
}

static void sm_save_yourself_cb(SmcConn conn, SmPointer client_data,
                                int save_type, Bool shutdown,
                                int interact_style, Bool fast) {
    (void)save_type;
    (void)shutdown;
    (void)interact_style;
    (void)fast;
    SessionState *ss = (SessionState *)client_data;
    if (ss) {
        ss->save_pending = 1;
        const char *prog = (ss->argv0[0] != '\0') ? ss->argv0 : "muzuwm";
        sm_set_card8_prop(conn, SmProgram, prog);
        struct passwd *pw = getpwuid(getuid());
        if (pw && pw->pw_name) {
            sm_set_card8_prop(conn, SmUserID, pw->pw_name);
        }
        char pid_buf[32];
        snprintf(pid_buf, sizeof(pid_buf), "%ld", (long)getpid());
        sm_set_card8_prop(conn, SmProcessID, pid_buf);

        const char *clone_argv[1] = { prog };
        sm_set_list_prop(conn, SmCloneCommand, clone_argv, 1);

        if (ss->client_id[0] != '\0') {
            const char *restart_argv[3] = { prog, "--sm-client-id", ss->client_id };
            sm_set_list_prop(conn, SmRestartCommand, restart_argv, 3);
        } else {
            sm_set_list_prop(conn, SmRestartCommand, clone_argv, 1);
        }
        ss->save_pending = 0;
    }
    SmcSaveYourselfDone(conn, True);
}

static void sm_die_cb(SmcConn conn, SmPointer client_data) {
    (void)conn;
    SessionState *ss = (SessionState *)client_data;
    if (ss && ss->running_flag) {
        *ss->running_flag = 0;
    }
}

static void sm_save_complete_cb(SmcConn conn, SmPointer client_data) {
    (void)conn;
    SessionState *ss = (SessionState *)client_data;
    if (ss) ss->save_pending = 0;
}

static void sm_shutdown_cancelled_cb(SmcConn conn, SmPointer client_data) {
    (void)conn;
    SessionState *ss = (SessionState *)client_data;
    if (ss) ss->save_pending = 0;
}

int session_init(SessionState *ss, const char *requested_id, const char *argv0,
                 volatile sig_atomic_t *running_flag) {
    if (!ss) return -1;
    memset(ss, 0, sizeof(*ss));
    ss->fd = -1;
    ss->running_flag = running_flag;

    if (argv0 && argv0[0] != '\0') {
        snprintf(ss->argv0, sizeof(ss->argv0), "%s", argv0);
    } else {
        snprintf(ss->argv0, sizeof(ss->argv0), "muzuwm");
    }
    if (requested_id && session_validate_client_id(requested_id)) {
        snprintf(ss->client_id, sizeof(ss->client_id), "%s", requested_id);
    }

    const char *sm_env = getenv("SESSION_MANAGER");
    if (!sm_env || sm_env[0] == '\0') {
        return 0;
    }

    SmcCallbacks callbacks;
    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.save_yourself.callback = sm_save_yourself_cb;
    callbacks.save_yourself.client_data = (SmPointer)ss;
    callbacks.die.callback = sm_die_cb;
    callbacks.die.client_data = (SmPointer)ss;
    callbacks.save_complete.callback = sm_save_complete_cb;
    callbacks.save_complete.client_data = (SmPointer)ss;
    callbacks.shutdown_cancelled.callback = sm_shutdown_cancelled_cb;
    callbacks.shutdown_cancelled.client_data = (SmPointer)ss;

    char *assigned_id = NULL;
    char err_buf[256];
    err_buf[0] = '\0';
    SmcConn conn = SmcOpenConnection(NULL, ss, SmProtoMajor, SmProtoMinor,
                                     SmcSaveYourselfProcMask | SmcDieProcMask |
                                     SmcSaveCompleteProcMask | SmcShutdownCancelledProcMask,
                                     &callbacks,
                                     (ss->client_id[0] != '\0') ? ss->client_id : NULL,
                                     &assigned_id,
                                     (int)sizeof(err_buf), err_buf);
    if (!conn) {
        fprintf(stderr, "muzuwm: warning: failed to connect to session manager: %s\n",
                err_buf[0] ? err_buf : "unknown error");
        return 0;
    }
    if (assigned_id) {
        if (session_validate_client_id(assigned_id)) {
            snprintf(ss->client_id, sizeof(ss->client_id), "%s", assigned_id);
        }
        free(assigned_id);
    }
    IceConn ice = SmcGetIceConnection(conn);
    if (!ice) {
        SmcCloseConnection(conn, 0, NULL);
        return 0;
    }
    int ice_fd = IceConnectionNumber(ice);
    if (ice_fd < 0) {
        SmcCloseConnection(conn, 0, NULL);
        return 0;
    }
    ss->conn = (void *)conn;
    ss->fd = ice_fd;
    ss->connected = 1;
    return 1;
}

int session_process_events(SessionState *ss) {
    if (!ss || !ss->connected || !ss->conn) return 0;
    SmcConn conn = (SmcConn)ss->conn;
    IceConn ice = SmcGetIceConnection(conn);
    if (!ice) {
        session_shutdown(ss);
        return -1;
    }
    IceProcessMessagesStatus status = IceProcessMessages(ice, NULL, NULL);
    if (status != IceProcessMessagesSuccess) {
        session_shutdown(ss);
        return -1;
    }
    return 1;
}

void session_shutdown(SessionState *ss) {
    if (!ss) return;
    if (ss->conn) {
        SmcConn conn = (SmcConn)ss->conn;
        ss->conn = NULL;
        ss->fd = -1;
        ss->connected = 0;
        SmcCloseConnection(conn, 0, NULL);
    } else {
        ss->fd = -1;
        ss->connected = 0;
    }
}
#else
int session_init(SessionState *ss, const char *requested_id, const char *argv0,
                 volatile sig_atomic_t *running_flag) {
    if (!ss) return -1;
    memset(ss, 0, sizeof(*ss));
    ss->fd = -1;
    ss->running_flag = running_flag;
    if (argv0 && argv0[0] != '\0') {
        snprintf(ss->argv0, sizeof(ss->argv0), "%s", argv0);
    } else {
        snprintf(ss->argv0, sizeof(ss->argv0), "muzuwm");
    }
    if (requested_id && session_validate_client_id(requested_id)) {
        snprintf(ss->client_id, sizeof(ss->client_id), "%s", requested_id);
    }
    return 0;
}

int session_process_events(SessionState *ss) {
    (void)ss;
    return 0;
}

void session_shutdown(SessionState *ss) {
    if (!ss) return;
    ss->conn = NULL;
    ss->fd = -1;
    ss->connected = 0;
}
#endif
