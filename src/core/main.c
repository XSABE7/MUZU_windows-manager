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
#include <sys/socket.h>
#include <sys/stat.h>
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
#include "ewmh.h"
#include "frame.h"
#include "shape.h"
#include "config_gen.h"
#include "theme.h"
#include "ping.h"
#include "wm_selection.h"
#include "session.h"
#include "xi2.h"
#include "ipc.h"

#ifndef MUZUWM_VERSION
#define MUZUWM_VERSION "unknown"
#endif

static volatile sig_atomic_t running = 1;
static volatile sig_atomic_t wm_conflict_detected = 0;
static int g_debug_enabled = 0;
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
    if (!ee) return 0;
    int benign = (ee->error_code == BadWindow || ee->error_code == BadDrawable ||
                  ee->error_code == BadMatch);
    if (!benign || g_debug_enabled) {
        char buf[128];
        buf[0] = '\0';
        if (d) {
            XGetErrorText(d, ee->error_code, buf, (int)sizeof(buf));
        }
        fprintf(stderr, "muzuwm: X error%s: req=%d.%d err=%d (%s) res=0x%lx\n",
                benign ? " [debug]" : "",
                (int)ee->request_code, (int)ee->minor_code,
                (int)ee->error_code, buf, (unsigned long)ee->resourceid);
    }
    return 0;
}

static void publish_wm_identity(WmState *st) {
    Atom supported[WM_SUPPORTED_ATOM_COUNT];
    int nsup = wm_atoms_get_supported_list(&st->atoms, supported, WM_SUPPORTED_ATOM_COUNT);
    XChangeProperty(st->dpy, st->root, st->atoms.net_supported, XA_ATOM, 32,
                    PropModeReplace, (unsigned char *)supported, nsup);

    if (st->wm_check_win == None) {
        st->wm_check_win = XCreateSimpleWindow(st->dpy, st->root, -1, -1, 1, 1, 0, 0, 0);
    }
    XChangeProperty(st->dpy, st->wm_check_win, st->atoms.net_supporting_wm_check,
                    XA_WINDOW, 32, PropModeReplace, (unsigned char *)&st->wm_check_win, 1);
    XChangeProperty(st->dpy, st->wm_check_win, st->atoms.net_wm_name, st->atoms.utf8_string,
                    8, PropModeReplace, (unsigned char *)"MUZUwm", 6);
    XChangeProperty(st->dpy, st->root, st->atoms.net_supporting_wm_check,
                    XA_WINDOW, 32, PropModeReplace, (unsigned char *)&st->wm_check_win, 1);
    XChangeProperty(st->dpy, st->root, st->atoms.net_wm_name, st->atoms.utf8_string,
                    8, PropModeReplace, (unsigned char *)"MUZUwm", 6);
    if (st->atoms.net_showing_desktop != None) {
        unsigned long sd = 0;
        XChangeProperty(st->dpy, st->root, st->atoms.net_showing_desktop, XA_CARDINAL, 32,
                        PropModeReplace, (unsigned char *)&sd, 1);
    }
}

static int window_has_manageable_wm_state(Display *dpy, Window win, Atom wm_state_atom) {
    if (!dpy || win == None || wm_state_atom == None) return 0;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    int ok = 0;
    if (XGetWindowProperty(dpy, win, wm_state_atom, 0, 2, False, wm_state_atom,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) == Success && prop) {
        if (actual_type == wm_state_atom && actual_format == 32 && nitems >= 1) {
            long state_val = ((const long *)prop)[0];
            if (state_val == NormalState || state_val == IconicState) {
                ok = 1;
            }
        }
        XFree(prop);
    }
    return ok;
}

static void discover_existing_windows(WmState *st, int adopt_unmapped) {
    Window root_ret, parent_ret, *children = NULL;
    unsigned int nchildren = 0;
    if (!XQueryTree(st->dpy, st->root, &root_ret, &parent_ret, &children, &nchildren) || !children) {
        return;
    }
    Atom wm_state_atom = adopt_unmapped ? XInternAtom(st->dpy, "WM_STATE", False) : None;
    for (unsigned int i = 0; i < nchildren; i++) {
        if (children[i] == st->wm_check_win || children[i] == st->desktop_menu.win ||
            children[i] == st->window_menu.win ||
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
            if (XGetWindowAttributes(st->dpy, children[i], &wa) && !wa.override_redirect &&
                (wa.map_state == IsViewable ||
                 (adopt_unmapped && window_has_manageable_wm_state(st->dpy, children[i], wm_state_atom)))) {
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
    if ((st->desktop_menu.is_visible && !st->desktop_menu.gtk_menu) ||
        (st->window_menu.is_visible && !st->window_menu.gtk_menu)) {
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

    menu_cleanup(&st->window_menu);
    if (st->window_menu.win != None) {
        XDestroyWindow(st->dpy, st->window_menu.win);
        st->window_menu.win = None;
    }

    snap_preview_destroy(st->dpy, &st->snap_preview);

    while (st->clients) {
        Client *c = st->clients;
        int should_remap = (!c->is_minimized && !c->ws_hidden);
        if (c->hidden_by_show_desktop) {
            c->hidden_by_show_desktop = 0;
            ewmh_sync_client_state_all(st->dpy, c);
        }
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
    /* Close and unlink IPC socket BEFORE destroying wm_check_win so a replacing WM
     * never races with our unlink on the shared DISPLAY-derived socket path. */
    ipc_server_close(&st->ipc);
    /* Release SubstructureRedirectMask before destroying wm_check_win so any
     * replacing WM observing DestroyNotify can immediately acquire root redirection. */
    XSelectInput(st->dpy, st->root, 0);
    XSync(st->dpy, False);
    if (st->wm_check_win != None) {
        XDestroyWindow(st->dpy, st->wm_check_win);
        st->wm_check_win = None;
    }
    sn_cleanup(st->dpy, st->root, &st->sn);
    session_shutdown(&st->session);
    XSync(st->dpy, True);
    XCloseDisplay(st->dpy);
#ifndef HAVE_PANGO
    cairo_debug_reset_static_data();
#endif
}

static void write_restart_state_err(const char *msg, const char *path) {
    if (msg && path) {
        fprintf(stderr, "muzuwm: restart state error (%s): %s\n", path, msg);
    }
}

static int save_restart_state(const WmState *st, char *out_path, size_t out_size) {
    if (!st || !out_path || out_size < 32) return 0;
    const char *xdg = getenv("XDG_RUNTIME_DIR");
    const char *base = (xdg && xdg[0] == '/') ? xdg : "/tmp";
    size_t blen = strlen(base);
    while (blen > 1 && base[blen - 1] == '/') blen--;
    int n = snprintf(out_path, out_size, "%.*s/muzuwm-restart-XXXXXX", (int)blen, base);
    if (n <= 0 || (size_t)n >= out_size) return 0;

    int fd = mkostemp(out_path, O_CLOEXEC);
    if (fd < 0) return 0;
    if (fchmod(fd, 0600) != 0) {
        close(fd);
        unlink(out_path);
        return 0;
    }
    FILE *f = fdopen(fd, "w");
    if (!f) {
        close(fd);
        unlink(out_path);
        return 0;
    }
    fprintf(f, "MUZUWM_RESTART_V2\n");
    fprintf(f, "WS %d\n", st->cfg.current_workspace);
    for (const Client *c = st->clients; c; c = c->next) {
        fprintf(f, "C 0x%lx %d %d %u %u %u %u %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d %llu\n",
                (unsigned long)c->win,
                c->workspace,
                (c->mode == CLIENT_TILED) ? 1 : 0,
                c->is_sticky ? 1U : 0U,
                c->is_above ? 1U : 0U,
                c->is_below ? 1U : 0U,
                c->is_shaded ? 1U : 0U,
                c->is_minimized ? 1U : 0U,
                c->is_maximized ? 1U : 0U,
                c->is_fullscreen ? 1U : 0U,
                c->x, c->y, c->width, c->height,
                c->saved_x, c->saved_y, c->saved_width, c->saved_height,
                c->saved_fs_x, c->saved_fs_y, c->saved_fs_w, c->saved_fs_h,
                c->focus_seq);
    }
    if (ferror(f) || fclose(f) != 0) {
        unlink(out_path);
        return 0;
    }
    return 1;
}

static int clamp_restart_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void load_and_apply_restart_state(WmState *st, const char *path) {
    if (!st || !path || path[0] != '/') return;
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return;
    struct stat sb;
    if (fstat(fd, &sb) != 0 || !S_ISREG(sb.st_mode) ||
        sb.st_uid != geteuid() || (sb.st_mode & 0077) != 0) {
        close(fd);
        write_restart_state_err("invalid file permissions or type", path);
        return;
    }
    struct stat lsb;
    if (lstat(path, &lsb) == 0 && lsb.st_dev == sb.st_dev && lsb.st_ino == sb.st_ino) {
        unlink(path);
    }
    FILE *f = fdopen(fd, "r");
    if (!f) {
        close(fd);
        return;
    }

    char line[512];
    if (!fgets(line, sizeof(line), f) || strncmp(line, "MUZUWM_RESTART_V2", 17) != 0) {
        fclose(f);
        return;
    }

    int saved_ws = -1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "WS ", 3) == 0) {
            int ws = atoi(line + 3);
            if (ws >= 0 && ws < st->num_workspaces) {
                saved_ws = ws;
            }
        } else if (strncmp(line, "C ", 2) == 0) {
            unsigned long wid = 0;
            int ws = 0, tiled = 0;
            unsigned int sticky = 0, above = 0, below = 0, shaded = 0;
            unsigned int minimized = 0, maximized = 0, fullscreen = 0;
            int x = 0, y = 0, w = 0, h = 0, sx = 0, sy = 0, sw = 0, sh = 0;
            int fsx = 0, fsy = 0, fsw = 0, fsh = 0;
            unsigned long long fseq = 0;
            if (sscanf(line + 2,
                       "0x%lx %d %d %u %u %u %u %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d %llu",
                       &wid, &ws, &tiled, &sticky, &above, &below, &shaded,
                       &minimized, &maximized, &fullscreen,
                       &x, &y, &w, &h, &sx, &sy, &sw, &sh,
                       &fsx, &fsy, &fsw, &fsh, &fseq) != 23) {
                continue;
            }
            Client *c = client_find(st->clients, (Window)wid);
            if (!c) continue;
            ws = clamp_restart_int(ws, 0, st->num_workspaces - 1);
            c->workspace = ws;
            c->is_sticky = sticky ? 1U : 0U;
            c->mode = tiled ? CLIENT_TILED : CLIENT_FLOATING;
            ewmh_apply_layer_state(c, above != 0, below != 0);
            if (fseq > st->focus_seq_counter) st->focus_seq_counter = fseq;
            c->focus_seq = fseq;
            c->x = clamp_restart_int(x, -32768, 32768);
            c->y = clamp_restart_int(y, -32768, 32768);
            c->width = clamp_restart_int(w, 10, 16384);
            c->height = clamp_restart_int(h, 10, 16384);
            c->saved_x = clamp_restart_int(sx, -32768, 32768);
            c->saved_y = clamp_restart_int(sy, -32768, 32768);
            c->saved_width = clamp_restart_int(sw, 0, 16384);
            c->saved_height = clamp_restart_int(sh, 0, 16384);
            c->saved_fs_x = clamp_restart_int(fsx, -32768, 32768);
            c->saved_fs_y = clamp_restart_int(fsy, -32768, 32768);
            c->saved_fs_w = clamp_restart_int(fsw, 0, 16384);
            c->saved_fs_h = clamp_restart_int(fsh, 0, 16384);
            c->is_fullscreen = fullscreen ? 1U : 0U;
            c->is_maximized = (!fullscreen && maximized) ? 1U : 0U;
            c->is_shaded = (!fullscreen && !maximized && shaded) ? 1U : 0U;
            c->is_minimized = minimized ? 1U : 0U;
            workspace_set_client_sticky(st->dpy, c->win, c->is_sticky, c->workspace);
            ewmh_set_wm_state(st->dpy, c->win, c->is_minimized ? IconicState : NormalState);
            ewmh_sync_client_state_all(st->dpy, c);
        }
    }
    fclose(f);

    if (saved_ws >= 0) {
        st->cfg.current_workspace = saved_ws;
        workspace_publish_ewmh(st->dpy, st->root, st->num_workspaces, st->cfg.current_workspace);
    }

    /* Rebuild BSP trees and visibility cleanly from restored state */
    for (int m = 0; m < MAX_MONITORS; m++) {
        for (int ws = 0; ws < MAX_WORKSPACE_COUNT; ws++) {
            bsp_tree_free(&st->bsp_trees[m][ws]);
            bsp_tree_init(&st->bsp_trees[m][ws], BSP_SCHEME_LONGEST_SIDE);
        }
    }
    for (Client *c = st->clients; c; c = c->next) {
        int should_hide_ws = (!c->is_sticky && c->workspace != st->cfg.current_workspace);
        c->ws_hidden = should_hide_ws ? 1U : 0U;
        if (c->is_fullscreen) {
            if (c->frame != None) {
                wm_client_destroy_deco_frame(st, c, 0);
            }
            LayoutConfig mon_cfg;
            wm_monitor_layout_for_client(st, c, &mon_cfg);
            XMoveResizeWindow(st->dpy, client_outer_win(c),
                              c->x, c->y, (unsigned int)c->width, (unsigned int)c->height);
        } else {
            wm_sync_client_deco_frame(st, c, 0);
        }
        if (c->mode == CLIENT_TILED && !c->is_minimized && !c->is_fullscreen && !c->is_maximized) {
            int mon_idx = wm_client_monitor_idx(st, c);
            if (c->is_sticky) {
                int ws_limit = (st->num_workspaces < MAX_WORKSPACE_COUNT) ? st->num_workspaces : MAX_WORKSPACE_COUNT;
                for (int ws = 0; ws < ws_limit; ws++) {
                    bsp_tree_insert(&st->bsp_trees[mon_idx][ws], c->win, None, BSP_PRESEL_NONE, 0.5);
                }
            } else {
                bsp_tree_insert(&st->bsp_trees[mon_idx][c->workspace], c->win, None, BSP_PRESEL_NONE, 0.5);
            }
        }
        Window outer = client_outer_win(c);
        if (c->is_minimized || c->ws_hidden) {
            if (outer != None) {
                if (c->frame == None) c->ignore_unmap++;
                XUnmapWindow(st->dpy, outer);
            }
        } else if (outer != None) {
            if (c->frame != None) XMapWindow(st->dpy, c->win);
            XMapWindow(st->dpy, outer);
        }
        wm_client_sync_geometry(st, c);
        ewmh_sync_client_state_all(st->dpy, c);
    }

    Client *mru = client_pick_mru_focus(st->clients, st->cfg.current_workspace, NULL);
    wm_set_focused_client_at(st, mru, CurrentTime);
    wm_reflow_all(st);
    wm_restack_layers(st);
}

static void ipc_dispatch_request(void *userdata, const char *line, IpcBuf *resp) {
    WmState *st = (WmState *)userdata;
    IpcRequest req;
    if (!st || !ipc_parse_request(line, &req)) {
        ipc_buf_append(resp, "{\"ok\":false,\"error\":\"invalid_request\"}\n");
        return;
    }

    switch (req.kind) {
        case IPC_REQ_VERSION: {
            char esc_ver[128];
            ipc_json_escape(MUZUWM_VERSION, esc_ver, sizeof(esc_ver));
            ipc_buf_appendf(resp, "{\"ok\":true,\"version\":\"%s\"}\n", esc_ver);
            break;
        }
        case IPC_REQ_STATE:
            ipc_format_state_json(st, resp);
            break;
        case IPC_REQ_WORKSPACES:
            ipc_format_workspaces_json(st, resp);
            break;
        case IPC_REQ_MONITORS:
            ipc_format_monitors_json(st, resp);
            break;
        case IPC_REQ_CLIENTS:
            ipc_format_clients_json(st, resp);
            break;
        case IPC_REQ_GET_TREE:
            ipc_format_tree_json(st, resp);
            break;
        case IPC_REQ_SUBSCRIBE:
            if (st->ipc.current_cfd < 0 ||
                !ipc_subscribe_fd(&st->ipc, st->ipc.current_cfd, req.event_mask)) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"max_subscribers\"}\n");
                return;
            }
            st->ipc.keep_current_fd = 1;
            ipc_buf_appendf(resp, "{\"ok\":true,\"subscribed\":true,\"mask\":%u}\n",
                            req.event_mask);
            break;
        case IPC_REQ_RESTART:
            if (st->should_restart) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"already_restarting\"}\n");
                return;
            }
            if (!save_restart_state(st, st->restart_state_path, sizeof(st->restart_state_path))) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"restart_state_failed\"}\n");
                return;
            }
            st->should_restart = 1U;
            st->should_quit = 1U;
            ipc_buf_append(resp, "{\"ok\":true,\"restarting\":true}\n");
            break;
        case IPC_REQ_RELOAD:
            st->pending_settings_reload = 1;
            ipc_buf_append(resp, "{\"ok\":true,\"reloading\":true}\n");
            break;
        case IPC_REQ_FOCUS: {
            Client *c = client_find_by_any(st->clients, (Window)req.window_id);
            if (!c) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"client_not_found\"}\n");
                return;
            }
            wm_activate_client(st, c);
            XFlush(st->dpy);
            ipc_buf_appendf(resp, "{\"ok\":true,\"window\":\"0x%lx\"}\n", (unsigned long)c->win);
            break;
        }
        case IPC_REQ_PING: {
            Client *c = client_find_by_any(st->clients, (Window)req.window_id);
            if (!c) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"client_not_found\"}\n");
                return;
            }
            if (!c->supports_ping) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"ping_unsupported\"}\n");
                return;
            }
            unsigned long long now_ms = main_monotonic_ms();
            int sent = wm_ping_send(st, c, now_ms);
            XFlush(st->dpy);
            ipc_buf_appendf(resp, "{\"ok\":%s,\"window\":\"0x%lx\",\"serial\":%lu}\n",
                            sent ? "true" : "false", (unsigned long)c->win, c->ping_serial);
            break;
        }
        case IPC_REQ_CMD: {
            ShortcutActionType type = SHORTCUT_ACT_NONE;
            int target_ws = 0;
            char exec_cmd[MAX_EXEC_CMD];
            if (!shortcuts_parse_action_name(req.arg, &type, &target_ws,
                                             exec_cmd, sizeof(exec_cmd))) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"unknown_action\"}\n");
                return;
            }
            if (!ipc_is_action_allowed(type)) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"action_not_allowed\"}\n");
                return;
            }
            if ((type == SHORTCUT_ACT_WS_SWITCH || type == SHORTCUT_ACT_WS_MOVE) &&
                (target_ws < 0 || target_ws >= st->num_workspaces)) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"workspace_out_of_range\"}\n");
                return;
            }
            Client *focused = wm_find_focused_client(st);
            if (ipc_action_requires_focus(type) && !focused) {
                ipc_buf_append(resp, "{\"ok\":false,\"error\":\"no_focused_client\"}\n");
                return;
            }
            char esc_cmd[sizeof(req.arg) * 6 + 1];
            ipc_json_escape(req.arg, esc_cmd, sizeof(esc_cmd));
            /* Format response before dispatch so logout replies before loop exit */
            ipc_buf_appendf(resp, "{\"ok\":true,\"command\":\"%s\"}\n", esc_cmd);
            ev_dispatch_shortcut_action(st, type, target_ws, exec_cmd, focused, 0);
            XFlush(st->dpy);
            break;
        }
        case IPC_REQ_INVALID:
        default:
            ipc_buf_append(resp, "{\"ok\":false,\"error\":\"invalid_request\"}\n");
            break;
    }
}

void ipc_handle_pending(WmState *st) {
    if (!st || st->ipc.fd < 0) return;
    ipc_accept_and_serve(&st->ipc, ipc_dispatch_request, st);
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
        if (!config_resolve_muzu_dir(getenv("XDG_CONFIG_HOME"), home, default_dir, sizeof(default_dir))) {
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
    int replace_wm = 0;
    const char *sm_client_id = NULL;
    const char *restart_state_in = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--gen-config") == 0) {
            return run_gen_config_cli(argc, argv);
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("MUZUwm %s\n", MUZUWM_VERSION);
            return 0;
        }
        if (strcmp(argv[i], "--replace") == 0) {
            replace_wm = 1;
        } else if (strcmp(argv[i], "--debug") == 0) {
            g_debug_enabled = 1;
        } else if (strcmp(argv[i], "--restart-state") == 0) {
            if (i + 1 >= argc || argv[i + 1][0] != '/') {
                fprintf(stderr, "muzuwm: invalid --restart-state\n");
                return 2;
            }
            restart_state_in = argv[++i];
        } else if (strncmp(argv[i], "--restart-state=", 16) == 0) {
            if (argv[i][16] != '/') {
                fprintf(stderr, "muzuwm: invalid --restart-state\n");
                return 2;
            }
            restart_state_in = argv[i] + 16;
        } else if (strcmp(argv[i], "--sm-client-id") == 0) {
            if (i + 1 >= argc || !session_validate_client_id(argv[i + 1])) {
                fprintf(stderr, "muzuwm: invalid --sm-client-id\n");
                return 2;
            }
            sm_client_id = argv[++i];
        } else if (strncmp(argv[i], "--sm-client-id=", 15) == 0) {
            if (!session_validate_client_id(argv[i] + 15)) {
                fprintf(stderr, "muzuwm: invalid --sm-client-id\n");
                return 2;
            }
            sm_client_id = argv[i] + 15;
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
    st->last_user_time = CurrentTime;
    st->running_flag = &running;
    st->sig_fd = sig_pipe[0];
    st->replace_wm = replace_wm ? 1U : 0U;
    st->debug_enabled = g_debug_enabled ? 1U : 0U;
    ipc_server_init(&st->ipc);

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

    st->wm_check_win = XCreateSimpleWindow(st->dpy, st->root, -1, -1, 1, 1, 0, 0, 0);
    char wm_sn_name[32];
    Time wm_sn_ts = CurrentTime;
    if (wm_selection_format_atom_name(st->screen, wm_sn_name, sizeof(wm_sn_name))) {
        st->wm_sn_atom = XInternAtom(st->dpy, wm_sn_name, False);
        XSetErrorHandler(x_error_handler);
        if (wm_selection_acquire_ex(st->dpy, st->root, st->wm_check_win, st->wm_sn_atom,
                                    (int)st->replace_wm, WM_REPLACE_TIMEOUT_MS, &wm_sn_ts) != 0) {
            fprintf(stderr, "muzuwm: could not acquire %s selection (use --replace to replace existing WM)\n",
                    wm_sn_name);
            XDestroyWindow(st->dpy, st->wm_check_win);
            XCloseDisplay(st->dpy);
            free(st);
            if (sig_pipe[0] >= 0) close(sig_pipe[0]);
            if (sig_pipe[1] >= 0) close(sig_pipe[1]);
            return 1;
        }
    }

    wm_conflict_detected = 0;
    XSetErrorHandler(startup_xerror_handler);
    for (int attempt = 0; attempt < (st->replace_wm ? 50 : 1); attempt++) {
        wm_conflict_detected = 0;
        XSelectInput(st->dpy, st->root, ROOT_EVENT_MASK);
        XSync(st->dpy, False);
        if (!wm_conflict_detected) break;
        usleep(10000);
    }
    if (wm_conflict_detected) {
        fprintf(stderr, "muzuwm: another window manager is already running\n");
        XDestroyWindow(st->dpy, st->wm_check_win);
        XCloseDisplay(st->dpy);
        free(st);
        if (sig_pipe[0] >= 0) close(sig_pipe[0]);
        if (sig_pipe[1] >= 0) close(sig_pipe[1]);
        return 1;
    }
    if (st->wm_sn_atom != None) {
        wm_selection_broadcast_manager(st->dpy, st->root, st->wm_check_win, st->wm_sn_atom, wm_sn_ts);
    }

    int rr_error_base = 0;
    st->has_xrandr = XRRQueryExtension(st->dpy, &st->rr_event_base, &rr_error_base);
    if (st->has_xrandr) {
        XRRSelectInput(st->dpy, st->root,
                       RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask | RROutputChangeNotifyMask);
    }
    st->monitor_count = monitors_query_xrandr(st->dpy, st->root, st->monitors, MAX_MONITORS);

    XSetErrorHandler(x_error_handler);

    st->has_xsync = wm_sync_init(st->dpy, &st->xsync_event_base, &st->xsync_error_base);
    st->has_xshape = wm_shape_init(st->dpy, &st->xshape_event_base, &st->xshape_error_base);
    xi2_init(st->dpy, st->root, &st->xi2);

    wm_atoms_init(st->dpy, &st->atoms);
    sn_init(st->dpy, &st->sn);
    publish_wm_identity(st);
    session_init(&st->session, sm_client_id, (argc > 0) ? argv[0] : "muzuwm", &running);
    session_publish_client_id(st->dpy, st->root, st->wm_check_win,
                              st->atoms.sm_client_id, &st->session);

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
    st->window_gap = config_get_window_gap();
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
    menu_init(st->dpy, &st->window_menu, &st->theme, wm_window_menu_callback, st);
    menu_add_item(&st->window_menu, "Minimize", WIN_ACTION_MINIMIZE);
    menu_add_item(&st->window_menu, "Maximize", WIN_ACTION_MAXIMIZE);
    menu_add_item(&st->window_menu, "Shade", WIN_ACTION_SHADE);
    menu_add_item(&st->window_menu, "Always on Top", WIN_ACTION_ABOVE);
    menu_add_item(&st->window_menu, "Always on Bottom", WIN_ACTION_BELOW);
    menu_add_item(&st->window_menu, "Sticky", WIN_ACTION_STICKY);
    menu_add_separator(&st->window_menu);
    menu_add_item(&st->window_menu, "Close", WIN_ACTION_CLOSE);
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
    discover_existing_windows(st, restart_state_in != NULL);
    if (restart_state_in) {
        load_and_apply_restart_state(st, restart_state_in);
    }

    char ipc_path[IPC_MAX_PATH_LEN];
    if (ipc_build_socket_path(getenv("MUZUWM_SOCKET"), getenv("XDG_RUNTIME_DIR"),
                              getenv("DISPLAY"), (unsigned long)getuid(),
                              ipc_path, sizeof(ipc_path))) {
        if (ipc_server_open(&st->ipc, ipc_path) == 0) {
            setenv("MUZUWM_SOCKET", st->ipc.path, 1);
        } else {
            fprintf(stderr, "muzuwm: warning: failed to open IPC socket '%s': %s\n",
                    ipc_path, strerror(errno));
        }
    } else {
        fprintf(stderr, "muzuwm: warning: failed to determine valid IPC socket path\n");
    }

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
            if (!st->window_menu.is_visible && st->window_menu.gtk_menu != NULL) {
                menu_hide(st->dpy, &st->window_menu);
                st->window_menu_target = None;
            }
        }
#endif
        if (!running || st->should_quit) break;
        wm_flush_pending_reloads(st);
        unsigned long long now_ms = main_monotonic_ms();
        sn_expire(&st->sn, now_ms);
        sn_update_root_cursor(st->dpy, st->root, &st->sn);
        wm_ping_check_timeouts(st, now_ms);
        XFlush(st->dpy);
        int timeout_ms = wm_next_reload_timeout_ms(st);
        int sn_timeout_ms = sn_next_timeout_ms(&st->sn, now_ms);
        if (sn_timeout_ms >= 0 && (timeout_ms < 0 || sn_timeout_ms < timeout_ms)) {
            timeout_ms = sn_timeout_ms;
        }
        int ping_timeout_ms = wm_ping_next_timeout_ms(st, now_ms);
        if (ping_timeout_ms >= 0 && (timeout_ms < 0 || ping_timeout_ms < timeout_ms)) {
            timeout_ms = ping_timeout_ms;
        }
        if (XPending(st->dpy) > 0) {
            continue;
        }
#ifdef HAVE_GTK3
        if (((st->desktop_menu.is_visible && st->desktop_menu.gtk_menu != NULL) ||
             (st->window_menu.is_visible && st->window_menu.gtk_menu != NULL)) &&
            (timeout_ms < 0 || timeout_ms > 16)) {
            timeout_ms = 16;
        }
#endif
        struct pollfd pfds[4 + IPC_MAX_SUBSCRIBERS];
        int sub_slots[IPC_MAX_SUBSCRIBERS];
        int sub_pfds[IPC_MAX_SUBSCRIBERS];
        int sub_count = 0;
        nfds_t nfds = 0;
        int sig_idx = -1;
        int ipc_idx = -1;
        int sm_idx = -1;
        pfds[nfds].fd = x11_fd;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
        if (sig_pipe[0] >= 0) {
            sig_idx = (int)nfds;
            pfds[nfds].fd = sig_pipe[0];
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        if (st->ipc.fd >= 0) {
            ipc_idx = (int)nfds;
            pfds[nfds].fd = st->ipc.fd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        if (st->session.fd >= 0) {
            sm_idx = (int)nfds;
            pfds[nfds].fd = st->session.fd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        for (int i = 0; i < IPC_MAX_SUBSCRIBERS; i++) {
            if (st->ipc.subscribers[i].fd >= 0) {
                sub_slots[sub_count] = i;
                sub_pfds[sub_count] = (int)nfds;
                pfds[nfds].fd = st->ipc.subscribers[i].fd;
                pfds[nfds].events = POLLIN;
                pfds[nfds].revents = 0;
                nfds++;
                sub_count++;
            }
        }
        int pr = poll(pfds, nfds, timeout_ms);
        if (pr < 0) {
            if (errno != EINTR) break;
            continue;
        }
        if (pr > 0 && sig_idx >= 0 && (pfds[sig_idx].revents & POLLIN)) {
            char drain[32];
            while (read(sig_pipe[0], drain, sizeof(drain)) > 0) {}
        }
        if (pr > 0) {
            for (int i = 0; i < sub_count; i++) {
                short rev = pfds[sub_pfds[i]].revents;
                if (rev & (POLLHUP | POLLERR | POLLNVAL)) {
                    ipc_server_drop_subscriber(&st->ipc, sub_slots[i]);
                } else if (rev & POLLIN) {
                    char peek[16];
                    int sfd = st->ipc.subscribers[sub_slots[i]].fd;
                    ssize_t r = (sfd >= 0) ? recv(sfd, peek, sizeof(peek), MSG_DONTWAIT) : 0;
                    if (r >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
                        ipc_server_drop_subscriber(&st->ipc, sub_slots[i]);
                    }
                }
            }
        }
        if (running && !st->should_quit && pr > 0 && ipc_idx >= 0 &&
            (pfds[ipc_idx].revents & POLLIN)) {
            ipc_handle_pending(st);
        }
        if (running && !st->should_quit && pr > 0 && sm_idx >= 0 &&
            (pfds[sm_idx].revents & (POLLIN | POLLHUP | POLLERR))) {
            if (pfds[sm_idx].revents & (POLLHUP | POLLERR)) {
                session_shutdown(&st->session);
            } else {
                session_process_events(&st->session);
            }
        }
    }

    int do_restart = (int)(st->should_restart && running);
    char restart_path[sizeof(st->restart_state_path)];
    memcpy(restart_path, st->restart_state_path, sizeof(restart_path));
    char saved_sm_id[SESSION_MAX_CLIENT_ID];
    memcpy(saved_sm_id, st->session.client_id, sizeof(saved_sm_id));
    ipc_broadcast_event(st, IPC_EV_SHUTDOWN, "shutdown",
                        do_restart ? "{\"reason\":\"restart\"}" : "{\"reason\":\"exit\"}");
    /* Close IPC before shutdown_wm() so subscribers never receive spurious close/focus:null events. */
    ipc_server_close(&st->ipc);

    shutdown_wm(st);
    free(st);
    if (sig_pipe[0] >= 0) close(sig_pipe[0]);
    if (sig_pipe[1] >= 0) close(sig_pipe[1]);

    if (do_restart && restart_path[0] == '/') {
        char self_exe[1024];
        ssize_t slen = readlink("/proc/self/exe", self_exe, sizeof(self_exe) - 1);
        char *exe_path = (argc > 0 && argv[0]) ? argv[0] : (char *)"muzuwm";
        if (slen > 0) {
            self_exe[slen] = '\0';
            exe_path = self_exe;
        }
        char *exec_argv[8];
        int ei = 0;
        exec_argv[ei++] = exe_path;
        if (g_debug_enabled) {
            exec_argv[ei++] = (char *)"--debug";
        }
        if (saved_sm_id[0] != '\0') {
            exec_argv[ei++] = (char *)"--sm-client-id";
            exec_argv[ei++] = saved_sm_id;
        }
        exec_argv[ei++] = (char *)"--restart-state";
        exec_argv[ei++] = restart_path;
        exec_argv[ei] = NULL;
        execvp(exec_argv[0], exec_argv);
        fprintf(stderr, "muzuwm: restart execvp failed: %s\n", strerror(errno));
        unlink(restart_path);
        return 1;
    }
    if (!do_restart && restart_path[0] == '/') {
        unlink(restart_path);
    }
    return 0;
}
