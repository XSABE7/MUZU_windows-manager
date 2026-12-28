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
#include <pwd.h>
#include <time.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
#ifdef HAVE_GTK3
#include <gtk/gtk.h>
#endif
#include "wm_state.h"
#include "atoms.h"
#include "actions.h"
#include "events.h"
#include "workspace.h"
#include "wm_sync.h"
#include "shape.h"
#include "config_gen.h"
#include "theme.h"

#ifndef MUZUWM_VERSION
#define MUZUWM_VERSION "unknown"
#endif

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

static unsigned long long main_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL +
           (unsigned long long)(ts.tv_nsec / 1000000L);
}

static void shutdown_wm(WmState *st) {
    wm_cancel_active_drag(st);
    if (st->desktop_menu.is_visible && !st->desktop_menu.gtk_menu) {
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
        Client *c = st->clients;
        int should_remap = (!c->is_minimized && !c->ws_hidden);
        wm_client_teardown_ex(st, c->win, should_remap);
    }
    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
            bsp_tree_free(&st->bsp_trees[m][i]);
        }
    }
    while (st->strut_list) {
        strut_list_remove(&st->strut_list, st->strut_list->win);
    }
    if (st->wm_check_win != None) {
        XDestroyWindow(st->dpy, st->wm_check_win);
        st->wm_check_win = None;
    }
    sn_cleanup(st->dpy, st->root, &st->sn);
    XSync(st->dpy, True);
    XCloseDisplay(st->dpy);
    cairo_debug_reset_static_data();
}

static int run_gen_config_cli(int argc, char **argv) {
    ConfigGenTarget target = CONFIG_GEN_ALL;
    int have_target = 0;
    int force = 0;
    const char *out_dir = NULL;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--gen-config") == 0) {
            continue;
        } else if (strcmp(arg, "--force") == 0) {
            force = 1;
        } else if (strcmp(arg, "--out-dir") == 0) {
            if (i + 1 >= argc || argv[i + 1][0] == '\0') {
                fprintf(stderr, "muzuwm: --out-dir requires a non-empty directory\n");
                return 2;
            }
            out_dir = argv[++i];
        } else if (strncmp(arg, "--out-dir=", 10) == 0) {
            if (arg[10] == '\0') {
                fprintf(stderr, "muzuwm: --out-dir requires a non-empty directory\n");
                return 2;
            }
            out_dir = arg + 10;
        } else if (arg[0] == '-') {
            fprintf(stderr, "muzuwm: unknown option '%s'\n", arg);
            return 2;
        } else {
            if (have_target || !config_gen_parse_target(arg, &target)) {
                fprintf(stderr, "muzuwm: invalid config target '%s'\n", arg);
                return 2;
            }
            have_target = 1;
        }
    }

    char default_dir[1024];
    if (!out_dir) {
        const char *home = getenv("HOME");
        if (!home || home[0] != '/') {
            struct passwd *pw = getpwuid(getuid());
            home = (pw && pw->pw_dir && pw->pw_dir[0] == '/') ? pw->pw_dir : NULL;
        }
        if (!home) {
            fprintf(stderr, "muzuwm: cannot determine home directory for --gen-config\n");
            return 1;
        }
        int n = snprintf(default_dir, sizeof(default_dir), "%s/.config/muzuwm", home);
        if (n <= 0 || (size_t)n >= sizeof(default_dir)) {
            fprintf(stderr, "muzuwm: config path too long\n");
            return 1;
        }
        out_dir = default_dir;
    }

    if (config_gen_write_defaults(out_dir, target, force) != 0) {
        fprintf(stderr, "muzuwm: failed to write default configs to '%s': %s\n",
                out_dir, strerror(errno));
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--gen-config") == 0) {
            return run_gen_config_cli(argc, argv);
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("MUZUwm %s\n", MUZUWM_VERSION);
            return 0;
        }
    }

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
    st->new_window_behavior = CLIENT_FLOATING;
    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int i = 0; i < MAX_WORKSPACE_COUNT; i++) {
            bsp_tree_init(&st->bsp_trees[m][i], BSP_SCHEME_LONGEST_SIDE);
        }
    }
    st->last_x_time = CurrentTime;
    st->running_flag = &running;
    st->sig_fd = sig_pipe[0];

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
    st->has_xshape = wm_shape_init(st->dpy, &st->xshape_event_base, &st->xshape_error_base);

    wm_atoms_init(st->dpy, &st->atoms);
    sn_init(st->dpy, &st->sn);
    publish_wm_identity(st);

    st->cfg.mon_x = st->monitors[0].x;
    st->cfg.mon_y = st->monitors[0].y;
    st->cfg.screen_width = st->monitors[0].width > 0 ? st->monitors[0].width : st->total_screen_w;
    st->cfg.screen_height = st->monitors[0].height > 0 ? st->monitors[0].height : st->total_screen_h;
    st->cfg.master_count = 1;
    st->cfg.current_workspace = 0;

    config_rules_ensure_files();
    char theme_mode[32];
    char theme_backend[32];
    config_get_theme_mode(theme_mode, sizeof(theme_mode));
    config_get_theme_backend(theme_backend, sizeof(theme_backend));
    theme_load(&st->theme, theme_mode, theme_backend);
    XSetErrorHandler(x_error_handler);
    beb4u_load(st->dpy, &st->beb4u);
    st->focus_follows_mouse_enabled = config_is_focus_follows_mouse_enabled();
    st->desktop_menu_enabled = config_is_desktop_menu_enabled();
    st->min_window_w = config_get_min_window_width();
    st->min_window_h = config_get_min_window_height();
    st->cfg.border_width = beb4u_effective_border_width(&st->beb4u, NULL);

    snap_preview_init(st->dpy, st->root, &st->snap_preview);
    snap_preview_apply_theme(st->dpy, &st->snap_preview, &st->theme);
    menu_init(st->dpy, &st->desktop_menu, &st->theme, wm_desktop_menu_callback, st);
    menu_add_item(&st->desktop_menu, "Terminal", DESKTOP_ACTION_TERMINAL);
    menu_add_item(&st->desktop_menu, "Internet", DESKTOP_ACTION_INTERNET);
    menu_add_separator(&st->desktop_menu);
    menu_add_item(&st->desktop_menu, "Settings", DESKTOP_ACTION_SETTINGS);
    menu_add_separator(&st->desktop_menu);
    menu_add_item(&st->desktop_menu, "Log Out", DESKTOP_ACTION_LOGOUT);
    alttab_init(st->dpy, &st->alttab, &st->theme);

    st->cfg.master_count = config_get_master_count();
    st->new_window_behavior = config_get_new_window_behavior();
    wm_apply_global_keyboard_layout(st, 1);
    st->num_workspaces = config_get_workspace_count();
    workspace_publish_ewmh(st->dpy, st->root, st->num_workspaces, st->cfg.current_workspace);
    st->alttab_enabled = config_is_alttab_enabled();
    shortcuts_load(&st->sc);
    config_rules_load_window_rules(&st->rules);
    shortcuts_grab_keys(st->dpy, st->root, &st->sc);
    wm_grab_alttab_keys(st, st->alttab_enabled);

    wm_refresh_struts_and_workarea(st);
    discover_existing_windows(st);

    XEvent ev;
    while (running && !st->should_quit) {
        while (running && !st->should_quit && XPending(st->dpy) > 0) {
            XNextEvent(st->dpy, &ev);
            wm_handle_event(st, &ev);
        }
#ifdef HAVE_GTK3
        if (st->theme.use_gtk3) {
            while (gtk_events_pending()) {
                gtk_main_iteration_do(FALSE);
            }
            if (!st->desktop_menu.is_visible && st->desktop_menu.gtk_menu != NULL) {
                menu_hide(st->dpy, &st->desktop_menu);
            }
        }
#endif
        if (!running || st->should_quit) break;
        wm_flush_pending_reloads(st);
        unsigned long long now_ms = main_monotonic_ms();
        sn_expire(&st->sn, now_ms);
        sn_update_root_cursor(st->dpy, st->root, &st->sn);
        XFlush(st->dpy);
        int timeout_ms = wm_next_reload_timeout_ms(st);
        int sn_timeout_ms = sn_next_timeout_ms(&st->sn, now_ms);
        if (sn_timeout_ms >= 0 && (timeout_ms < 0 || sn_timeout_ms < timeout_ms)) {
            timeout_ms = sn_timeout_ms;
        }
#ifdef HAVE_GTK3
        if (st->desktop_menu.is_visible && st->desktop_menu.gtk_menu != NULL &&
            (timeout_ms < 0 || timeout_ms > 16)) {
            timeout_ms = 16;
        }
#endif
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
