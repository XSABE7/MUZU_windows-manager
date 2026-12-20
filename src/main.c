// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
#include "wm_state.h"
#include "atoms.h"
#include "actions.h"
#include "events.h"
#include "workspace.h"
#include "wm_sync.h"

static volatile sig_atomic_t running = 1;
static volatile sig_atomic_t wm_conflict_detected = 0;
static int sig_pipe[2] = { -1, -1 };

static void sig_handler(int sig) {
    (void)sig;
    running = 0;
    if (sig_pipe[1] >= 0) {
        int saved = errno;
        ssize_t r = write(sig_pipe[1], "x", 1);
        (void)r;
        errno = saved;
    }
}

static void sigchld_handler(int sig) {
    (void)sig;
    int saved = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
    errno = saved;
}

static int startup_xerror_handler(Display *d, XErrorEvent *ee) {
    (void)d;
    if (ee && ee->error_code == BadAccess) {
        wm_conflict_detected = 1;
    }
    return 0;
}

static int x_error_handler(Display *d, XErrorEvent *ee) {
    (void)d; (void)ee;
    return 0;
}

static void grab_super_action_keys(WmState *st) {
    const KeySym action_keys[] = {
        XK_1, XK_2, XK_3, XK_4, XK_5, XK_6, XK_7, XK_8, XK_9, XK_0,
        XK_x, XK_X, XK_m, XK_M, XK_z, XK_Z
    };
    const unsigned int num_locks[4] = { 0, LockMask, Mod2Mask, LockMask | Mod2Mask };
    for (size_t k = 0; k < sizeof(action_keys) / sizeof(action_keys[0]); k++) {
        KeyCode kc = XKeysymToKeycode(st->dpy, action_keys[k]);
        if (kc != 0) {
            for (int l = 0; l < 4; l++) {
                XGrabKey(st->dpy, kc, Mod4Mask | num_locks[l], st->root, True,
                         GrabModeAsync, GrabModeAsync);
            }
        }
    }
}

static void publish_wm_identity(WmState *st) {
    Atom supported[WM_SUPPORTED_ATOM_COUNT];
    int nsup = wm_atoms_get_supported_list(&st->atoms, supported, WM_SUPPORTED_ATOM_COUNT);
    XChangeProperty(st->dpy, st->root, st->atoms.net_supported, XA_ATOM, 32,
                    PropModeReplace, (unsigned char *)supported, nsup);

    st->wm_check_win = XCreateSimpleWindow(st->dpy, st->root, -1, -1, 1, 1, 0, 0, 0);
    XChangeProperty(st->dpy, st->wm_check_win, st->atoms.net_supporting_wm_check,
                    XA_WINDOW, 32, PropModeReplace, (unsigned char *)&st->wm_check_win, 1);
    XChangeProperty(st->dpy, st->wm_check_win, st->atoms.net_wm_name, st->atoms.utf8_string,
                    8, PropModeReplace, (unsigned char *)"MUZUwm", 6);
    XChangeProperty(st->dpy, st->root, st->atoms.net_supporting_wm_check,
                    XA_WINDOW, 32, PropModeReplace, (unsigned char *)&st->wm_check_win, 1);
    XChangeProperty(st->dpy, st->root, st->atoms.net_wm_name, st->atoms.utf8_string,
                    8, PropModeReplace, (unsigned char *)"MUZUwm", 6);
}

static void discover_existing_windows(WmState *st) {
    Window root_ret, parent_ret, *children = NULL;
    unsigned int nchildren = 0;
    if (!XQueryTree(st->dpy, st->root, &root_ret, &parent_ret, &children, &nchildren) || !children) {
        return;
    }
    for (unsigned int i = 0; i < nchildren; i++) {
        if (children[i] == st->wm_check_win || children[i] == st->desktop_menu.win ||
            children[i] == st->snap_preview.win ||
            (st->alttab.win != None && children[i] == st->alttab.win)) {
            continue;
        }
        StrutPartial sp;
        if (strut_read_window_property(st->dpy, children[i], &sp)) {
            strut_list_add_or_update(&st->strut_list, children[i], &sp);
            XSelectInput(st->dpy, children[i], PropertyChangeMask | StructureNotifyMask);
        } else {
            XWindowAttributes wa;
            if (XGetWindowAttributes(st->dpy, children[i], &wa) &&
                wa.map_state == IsViewable && !wa.override_redirect) {
                wm_client_manage(st, children[i]);
            }
        }
    }
    XFree(children);
    wm_refresh_struts_and_workarea(st);
    wm_reflow_all(st);
}

static void shutdown_wm(WmState *st) {
    wm_cancel_active_drag(st);
    if (st->desktop_menu.is_visible) {
        XUngrabPointer(st->dpy, CurrentTime);
    }
    if (st->alttab.is_visible) {
        XUngrabKeyboard(st->dpy, CurrentTime);
    }

    Window alttab_win = st->alttab.win;
    alttab_cleanup(&st->alttab);
    if (alttab_win != None) {
        XDestroyWindow(st->dpy, alttab_win);
    }

    menu_cleanup(&st->desktop_menu);
    if (st->desktop_menu.win != None) {
        XDestroyWindow(st->dpy, st->desktop_menu.win);
        st->desktop_menu.win = None;
    }

    snap_preview_destroy(st->dpy, &st->snap_preview);

    while (st->clients) {
        wm_client_teardown(st, st->clients->win);
    }
    for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
        bsp_tree_free(&st->bsp_trees[i]);
    }
    while (st->strut_list) {
        strut_list_remove(&st->strut_list, st->strut_list->win);
    }
    if (st->wm_check_win != None) {
        XDestroyWindow(st->dpy, st->wm_check_win);
        st->wm_check_win = None;
    }
    XSync(st->dpy, True);
    XCloseDisplay(st->dpy);
    cairo_debug_reset_static_data();
}

int main(void) {
    if (pipe2(sig_pipe, O_NONBLOCK | O_CLOEXEC) != 0) {
        sig_pipe[0] = sig_pipe[1] = -1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // Do NOT set SA_RESTART so poll() wakes on termination signals
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);

    struct sigaction sa_chld;
    memset(&sa_chld, 0, sizeof(sa_chld));
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa_chld, NULL);

    signal(SIGPIPE, SIG_IGN);

    WmState *st = calloc(1, sizeof(*st));
    if (!st) {
        fprintf(stderr, "muzuwm: out of memory\n");
        if (sig_pipe[0] >= 0) close(sig_pipe[0]);
        if (sig_pipe[1] >= 0) close(sig_pipe[1]);
        return 1;
    }
    st->num_workspaces = DEFAULT_WORKSPACE_COUNT;
    st->focus_follows_mouse_enabled = 1;
    st->desktop_menu_enabled = 1;
    st->current_border_width = 2;
    st->new_window_behavior = CLIENT_FLOATING;
    for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
        bsp_tree_init(&st->bsp_trees[i], BSP_SCHEME_LONGEST_SIDE);
    }
    st->last_x_time = CurrentTime;

    st->dpy = XOpenDisplay(NULL);
    if (!st->dpy) {
        fprintf(stderr, "muzuwm: cannot open display\n");
        free(st);
        if (sig_pipe[0] >= 0) close(sig_pipe[0]);
        if (sig_pipe[1] >= 0) close(sig_pipe[1]);
        return 1;
    }
    int x11_fd = ConnectionNumber(st->dpy);
    int fd_flags = fcntl(x11_fd, F_GETFD);
    if (fd_flags >= 0) {
        fcntl(x11_fd, F_SETFD, fd_flags | FD_CLOEXEC);
    }

    st->screen = DefaultScreen(st->dpy);
    st->root = RootWindow(st->dpy, st->screen);
    st->total_screen_w = DisplayWidth(st->dpy, st->screen);
    st->total_screen_h = DisplayHeight(st->dpy, st->screen);

    wm_conflict_detected = 0;
    XSetErrorHandler(startup_xerror_handler);
    XSelectInput(st->dpy, st->root, ROOT_EVENT_MASK);
    XSync(st->dpy, False);
    if (wm_conflict_detected) {
        fprintf(stderr, "muzuwm: another window manager is already running\n");
        XCloseDisplay(st->dpy);
        free(st);
        if (sig_pipe[0] >= 0) close(sig_pipe[0]);
        if (sig_pipe[1] >= 0) close(sig_pipe[1]);
        return 1;
    }

    int rr_error_base = 0;
    st->has_xrandr = XRRQueryExtension(st->dpy, &st->rr_event_base, &rr_error_base);
    if (st->has_xrandr) {
        XRRSelectInput(st->dpy, st->root, RRScreenChangeNotifyMask);
    }
    st->monitor_count = monitors_query_xrandr(st->dpy, st->root, st->monitors, MAX_MONITORS);

    XSetErrorHandler(x_error_handler);

    st->has_xsync = wm_sync_init(st->dpy, &st->xsync_event_base, &st->xsync_error_base);

    wm_atoms_init(st->dpy, &st->atoms);
    publish_wm_identity(st);

    st->cfg.mon_x = st->monitors[0].x;
    st->cfg.mon_y = st->monitors[0].y;
    st->cfg.screen_width = st->monitors[0].width > 0 ? st->monitors[0].width : st->total_screen_w;
    st->cfg.screen_height = st->monitors[0].height > 0 ? st->monitors[0].height : st->total_screen_h;
    st->cfg.master_count = 1;
    st->cfg.current_workspace = 0;

    snap_preview_init(st->dpy, st->root, &st->snap_preview);
    menu_init(st->dpy, &st->desktop_menu, NULL, wm_desktop_menu_callback, st);
    menu_add_item(&st->desktop_menu, "Terminal", DESKTOP_ACTION_TERMINAL);
    menu_add_item(&st->desktop_menu, "Internet", DESKTOP_ACTION_INTERNET);
    menu_add_separator(&st->desktop_menu);
    menu_add_item(&st->desktop_menu, "Settings", DESKTOP_ACTION_SETTINGS);
    menu_add_separator(&st->desktop_menu);
    menu_add_item(&st->desktop_menu, "Log Out", DESKTOP_ACTION_LOGOUT);
    alttab_init(st->dpy, &st->alttab, NULL);

    config_rules_ensure_files();
    st->cfg.master_count = config_get_master_count();
    st->new_window_behavior = config_get_new_window_behavior();
    wm_load_appearance_settings(st);
    wm_apply_global_keyboard_layout(st, 1);
    st->num_workspaces = config_get_workspace_count();
    workspace_publish_ewmh(st->dpy, st->root, st->num_workspaces, st->cfg.current_workspace);
    st->alttab_enabled = config_is_alttab_enabled();
    shortcuts_load(&st->sc);
    config_rules_load_window_rules(&st->rules);
    shortcuts_grab_keys(st->dpy, st->root, &st->sc);
    wm_grab_alttab_keys(st, st->alttab_enabled);
    grab_super_action_keys(st);

    wm_refresh_struts_and_workarea(st);
    discover_existing_windows(st);

    XEvent ev;
    while (running && !st->should_quit) {
        while (running && !st->should_quit && XPending(st->dpy) > 0) {
            XNextEvent(st->dpy, &ev);
            wm_handle_event(st, &ev);
        }
        if (!running || st->should_quit) break;
        wm_flush_pending_reloads(st);
        XFlush(st->dpy);
        int timeout_ms = wm_next_reload_timeout_ms(st);
        int wr = 0;
        if (timeout_ms < 0) {
            wr = wm_wait_x11_or_signal(x11_fd, sig_pipe[0]);
        } else {
            struct pollfd pfds[2];
            nfds_t nfds = 1;
            pfds[0].fd = x11_fd;
            pfds[0].events = POLLIN;
            pfds[0].revents = 0;
            if (sig_pipe[0] >= 0) {
                pfds[1].fd = sig_pipe[0];
                pfds[1].events = POLLIN;
                pfds[1].revents = 0;
                nfds = 2;
            }
            int pr = poll(pfds, nfds, timeout_ms);
            if (pr < 0) {
                wr = (errno == EINTR) ? 1 : -1;
            } else if (pr > 0 && nfds == 2 && (pfds[1].revents & POLLIN)) {
                wr = 1;
            }
        }
        if (wr < 0) break;
        if (wr > 0 && sig_pipe[0] >= 0) {
            char drain[32];
            while (read(sig_pipe[0], drain, sizeof(drain)) > 0) {}
        }
    }

    shutdown_wm(st);
    free(st);
    if (sig_pipe[0] >= 0) close(sig_pipe[0]);
    if (sig_pipe[1] >= 0) close(sig_pipe[1]);
    return 0;
}
