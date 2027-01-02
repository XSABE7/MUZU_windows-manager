#ifndef MUZU_SESSION_H
#define MUZU_SESSION_H

#include <signal.h>
#include <X11/Xlib.h>

#define SESSION_MAX_CLIENT_ID 128

typedef struct {
    void *conn;
    int fd;
    char client_id[SESSION_MAX_CLIENT_ID + 1];
    char argv0[256];
    int connected;
    int save_pending;
    volatile sig_atomic_t *running_flag;
} SessionState;

int session_validate_client_id(const char *id);
int session_init(SessionState *ss, const char *requested_id, const char *argv0,
                 volatile sig_atomic_t *running_flag);
void session_publish_client_id(Display *dpy, Window root, Window check_win,
                               Atom sm_client_id_atom, const SessionState *ss);
int session_process_events(SessionState *ss);
void session_shutdown(SessionState *ss);

#endif /* MUZU_SESSION_H */
