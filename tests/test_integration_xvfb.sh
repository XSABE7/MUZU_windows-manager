#!/usr/bin/env bash
# this for MUZU made in 2026-11-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -euo pipefail

if ! command -v Xvfb >/dev/null 2>&1; then
    echo "SKIP: Xvfb not installed"
    exit 0
fi

TMP_DIR=$(mktemp -d)
REPO_ROOT=$(pwd)
WM1_SOCK="$TMP_DIR/muzuwm-wm1.sock"
WM2_SOCK="$TMP_DIR/muzuwm-wm2.sock"
XVFB_PID=""
WM1_PID=""
WM2_PID=""
IPC_HOLDER_PID=""

cleanup() {
    set +e
    [ -n "$IPC_HOLDER_PID" ] && kill -9 "$IPC_HOLDER_PID" 2>/dev/null || true
    [ -n "$WM2_PID" ] && kill -9 "$WM2_PID" 2>/dev/null || true
    [ -n "$WM1_PID" ] && kill -9 "$WM1_PID" 2>/dev/null || true
    if [ -n "$XVFB_PID" ]; then
        kill -TERM "$XVFB_PID" 2>/dev/null || true
        wait "$XVFB_PID" 2>/dev/null || true
    fi
    rm -rf "$TMP_DIR"
}
trap cleanup EXIT INT TERM

MUZUWM_VERSION=$(tr -d '\r\n' < VERSION)
CFLAGS=$(pkg-config --cflags x11 xext xcursor xrandr fontconfig)
LIBS="$(pkg-config --libs x11 xext xcursor xrandr fontconfig gdk-pixbuf-2.0) -lm"
if pkg-config --exists xinerama; then
    CFLAGS="$CFLAGS -DHAVE_XINERAMA=1 $(pkg-config --cflags xinerama)"
    LIBS="$LIBS $(pkg-config --libs xinerama)"
fi
if pkg-config --exists sm ice; then
    CFLAGS="$CFLAGS -DHAVE_SM=1 $(pkg-config --cflags sm ice)"
    LIBS="$LIBS $(pkg-config --libs sm ice)"
fi
if pkg-config --exists xi; then
    CFLAGS="$CFLAGS -DHAVE_XI2=1 $(pkg-config --cflags xi)"
    LIBS="$LIBS $(pkg-config --libs xi)"
fi
SRCS="src/core/wm.c src/core/atoms.c src/core/ipc.c src/core/wm_sync.c src/core/startup_notify.c src/core/ping.c src/core/wm_selection.c src/core/colormap.c src/core/session.c src/core/xi2.c src/core/i18n.c src/core/main.c src/eventcore/events.c src/eventcore/events_keys.c src/eventcore/events_pointer.c src/eventcore/events_property.c src/eventcore/events_ewmh.c src/actions/actions.c src/actions/actions_layout.c src/actions/actions_stack.c src/actions/actions_client.c src/client/client_props.c src/client/ewmh.c src/client/frame.c src/client/framerender.c src/client/moveresize.c src/layout/bsp.c src/layout/monitors.c src/layout/workspace.c src/layout/struts.c src/ui/theme.c src/ui/menu.c src/ui/alttab.c src/ui/prompt.c src/ui/snap_preview.c src/config/config_rules.c src/config/config_gen.c src/config/anim_config.c"
OB_SRCS="src/obrender/color.c src/obrender/gradient.c src/obrender/render.c src/obrender/font.c src/obrender/mask.c src/obrender/image.c src/obrender/button.c src/obrender/instance.c src/obrender/theme.c"
OB_CFLAGS="-Wall -std=gnu11 -O1 -g -fsanitize=address,undefined -Wno-pedantic -Wno-unused-parameter -Wno-sign-compare -Wno-cast-function-type -Wno-deprecated-declarations -Iinclude -Isrc -Isrc/obrender $(pkg-config --cflags x11 glib-2.0 gdk-pixbuf-2.0 pangoxft xft)"
OB_OBJS=""
for _f in $OB_SRCS; do
    _o="$TMP_DIR/$(basename "${_f%.c}").o"
    gcc $OB_CFLAGS -DDEFAULT_THEME='"Clearlooks-3.4"' -DMUZUWM_THEMES_DIR="\"$REPO_ROOT/themes\"" -c "$_f" -o "$_o"
    OB_OBJS="$OB_OBJS $_o"
done

echo "Building ASan+UBSan muzuwm in $TMP_DIR..."
make src/config/config_templates.h
OB_PKG_CFLAGS="$(pkg-config --cflags glib-2.0 pangoxft xft)"
OB_PKG_LIBS="$(pkg-config --libs glib-2.0 pangoxft xft)"
gcc -Wall -Wextra -pedantic -std=c11 -O1 -g -fsanitize=address,undefined -Iinclude -Isrc \
    -DMUZUWM_VERSION="\"$MUZUWM_VERSION\"" \
    -DMUZUWM_THEMES_DIR="\"$REPO_ROOT/themes\"" \
    -DENABLE_NLS=1 -DMUZUWM_LOCALE_DIR="\"$REPO_ROOT/po\"" \
    $CFLAGS $OB_PKG_CFLAGS $SRCS $OB_OBJS -o "$TMP_DIR/muzuwm" -fsanitize=address,undefined $LIBS $OB_PKG_LIBS

cat > "$TMP_DIR/x11_driver.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/shape.h>

static int g_x_errors = 0;

static int test_x_error_handler(Display *dpy, XErrorEvent *ev) {
    (void)dpy;
    (void)ev;
    g_x_errors++;
    return 0;
}

static int prop_has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 128, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *atoms = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (atoms[i] == target) {
                    found = 1;
                    break;
                }
            }
        }
        XFree(data);
    }
    return found;
}

static void send_startup_notify_chunks(Display *dpy, Window root, Window sender,
                                       Atom a_begin, Atom a_info, const char *msg) {
    size_t total = strlen(msg) + 1;
    size_t off = 0;
    while (off < total) {
        XEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.xclient.type = ClientMessage;
        ev.xclient.display = dpy;
        ev.xclient.window = sender;
        ev.xclient.message_type = (off == 0) ? a_begin : a_info;
        ev.xclient.format = 8;
        size_t chunk = total - off;
        if (chunk > 20) chunk = 20;
        memcpy(ev.xclient.data.b, msg + off, chunk);
        XSendEvent(dpy, root, False, PropertyChangeMask, &ev);
        off += chunk;
    }
    XSync(dpy, False);
}

static int query_bounding_shaped(Display *dpy, Window w, int *out_shaped,
                                 unsigned int *out_w, unsigned int *out_h) {
    int bs = 0, xb = 0, yb = 0, cs = 0, xc = 0, yc = 0;
    unsigned int wb = 0, hb = 0, wc = 0, hc = 0;
    if (!XShapeQueryExtents(dpy, w, &bs, &xb, &yb, &wb, &hb,
                            &cs, &xc, &yc, &wc, &hc)) {
        return 0;
    }
    if (out_shaped) *out_shaped = bs;
    if (out_w) *out_w = wb;
    if (out_h) *out_h = hb;
    return 1;
}

static int get_cardinal(Display *dpy, Window w, Atom prop, unsigned long *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_CARDINAL && fmt == 32 && n >= 1);
        if (ok) *out = ((unsigned long *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static int get_window_prop(Display *dpy, Window w, Atom prop, Window *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_WINDOW && fmt == 32 && n >= 1);
        if (ok) *out = ((Window *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static int client_list_contains(Display *dpy, Window root, Atom net_client_list, Window target, unsigned long *out_count) {
    Atom type;
    int fmt;
    unsigned long n = 0, after;
    unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, root, net_client_list, 0, 1024, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_WINDOW && fmt == 32) {
            Window *wins = (Window *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (wins[i] == target) found = 1;
            }
        }
        XFree(data);
    }
    if (out_count) *out_count = n;
    return found;
}

static int get_workarea(Display *dpy, Window root, Atom net_workarea, unsigned long *x, unsigned long *y, unsigned long *w, unsigned long *h) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, root, net_workarea, 0, 64, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_CARDINAL && fmt == 32 && n >= 4);
        if (ok) {
            unsigned long *v = (unsigned long *)data;
            *x = v[0]; *y = v[1]; *w = v[2]; *h = v[3];
        }
        XFree(data);
        return ok;
    }
    return 0;
}

static void send_root_client_msg(Display *dpy, Window root, Window win, Atom type, long d0, long d1, long d2) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.xclient.window = win;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = d0;
    ev.xclient.data.l[1] = d1;
    ev.xclient.data.l[2] = d2;
    ev.xclient.data.l[3] = 1;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
}

static int has_visible_window_with_type(Display *dpy, Window root, Atom a_win_type, Atom a_target_type) {
    Window rr = None, pr = None, *children = NULL;
    unsigned int n = 0;
    int found = 0;
    if (!XQueryTree(dpy, root, &rr, &pr, &children, &n) || !children) return 0;
    for (unsigned int i = 0; i < n; i++) {
        XWindowAttributes wa;
        if (!XGetWindowAttributes(dpy, children[i], &wa) || wa.map_state != IsViewable) continue;
        Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
        if (XGetWindowProperty(dpy, children[i], a_win_type, 0, 8, False, XA_ATOM,
                               &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
            if (rt == XA_ATOM && rf == 32) {
                Atom *atoms = (Atom *)rdata;
                for (unsigned long j = 0; j < rn; j++) {
                    if (atoms[j] == a_target_type) found = 1;
                }
            }
            XFree(rdata);
        }
        if (found) break;
    }
    XFree(children);
    return found;
}

static void send_key_on_root(Display *dpy, Window root, unsigned int state, KeySym sym, unsigned long time_ms) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = KeyPress;
    ev.xkey.display = dpy;
    ev.xkey.window = root;
    ev.xkey.root = root;
    ev.xkey.subwindow = None;
    ev.xkey.time = time_ms;
    ev.xkey.state = state;
    ev.xkey.keycode = XKeysymToKeycode(dpy, sym);
    ev.xkey.same_screen = True;
    XSendEvent(dpy, root, False, KeyPressMask, &ev);
    XSync(dpy, False);
}

static void write_text_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    assert(f != NULL);
    fputs(content, f);
    fclose(f);
}

static void trigger_reload(Display *dpy, Window root, Atom a_reload, unsigned long seq) {
    usleep(120000);
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&seq, 1);
    XSync(dpy, False);
}

static int get_parent_and_extents_top(Display *dpy, Window w, Atom a_frame_extents,
                                       Window *out_parent, unsigned long *out_top) {
    Window rr = None, pr = None, *ch = NULL;
    unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return 0;
    if (ch) XFree(ch);
    if (out_parent) *out_parent = pr;
    Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
    unsigned long top = 0;
    if (XGetWindowProperty(dpy, w, a_frame_extents, 0, 4, False, XA_CARDINAL,
                           &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
        if (rt == XA_CARDINAL && rf == 32 && rn >= 3) {
            top = ((unsigned long *)rdata)[2];
        }
        XFree(rdata);
    }
    if (out_top) *out_top = top;
    return 1;
}

static int get_outer_attrs(Display *dpy, Window root, Window w, XWindowAttributes *out_wa) {
    Window rr = None, pr = None, *ch = NULL;
    unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return 0;
    if (ch) { XFree(ch); ch = NULL; }
    Window target = w;
    if (pr != None && pr != root) {
        Window rr2 = None, gp = None;
        if (XQueryTree(dpy, pr, &rr2, &gp, &ch, &nc)) {
            if (ch) XFree(ch);
            if (gp != None && gp != root) target = gp;
        }
    }
    return XGetWindowAttributes(dpy, target, out_wa);
}

static int get_frame_extents_all(Display *dpy, Window w, Atom a_fe,
                                 int *l, int *r, int *t, int *b) {
    Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
    if (XGetWindowProperty(dpy, w, a_fe, 0, 4, False, XA_CARDINAL,
                           &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
        int ok = (rt == XA_CARDINAL && rf == 32 && rn == 4);
        if (ok) {
            unsigned long *v = (unsigned long *)rdata;
            if (l) *l = (int)v[0];
            if (r) *r = (int)v[1];
            if (t) *t = (int)v[2];
            if (b) *b = (int)v[3];
        }
        XFree(rdata);
        return ok;
    }
    return 0;
}

#define WAIT_UNTIL(cond) do { \
    int _tries = 0; \
    while (!(cond) && _tries < 100) { usleep(20000); XSync(dpy, False); _tries++; } \
    assert(cond); \
} while (0)

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    Atom a_wm_check = XInternAtom(dpy, "_NET_SUPPORTING_WM_CHECK", False);
    Atom a_wm_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom a_utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    Atom a_num_desk = XInternAtom(dpy, "_NET_NUMBER_OF_DESKTOPS", False);
    Atom a_cur_desk = XInternAtom(dpy, "_NET_CURRENT_DESKTOP", False);
    Atom a_workarea = XInternAtom(dpy, "_NET_WORKAREA", False);
    Atom a_client_list = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom a_wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_wm_state_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
    Atom a_win_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom a_type_dock = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK", False);
    Atom a_type_popup = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_POPUP_MENU", False);
    Atom a_strut_partial = XInternAtom(dpy, "_NET_WM_STRUT_PARTIAL", False);
    Atom a_reload = XInternAtom(dpy, "_MUZU_RELOAD_SETTINGS", False);

    // 1. EWMH root publication
    Window check_win = None;
    WAIT_UNTIL(get_window_prop(dpy, root, a_wm_check, &check_win) && check_win != None);

    Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
    assert(XGetWindowProperty(dpy, root, a_wm_name, 0, 64, False, a_utf8, &rt, &rf, &rn, &ra, &rdata) == Success && rdata);
    assert(strncmp((char *)rdata, "MUZUwm", 6) == 0);
    XFree(rdata);

    unsigned long ndesk = 0, curdesk = 99;
    assert(get_cardinal(dpy, root, a_num_desk, &ndesk) && ndesk == 4);
    assert(get_cardinal(dpy, root, a_cur_desk, &curdesk) && curdesk == 0);

    unsigned long wx = 99, wy = 99, ww = 0, wh = 0;
    assert(get_workarea(dpy, root, a_workarea, &wx, &wy, &ww, &wh));
    assert(wx == 0 && wy == 0 && ww == 1280 && wh == 720);
    printf("PASS: EWMH root atoms verified\n");

    // 2. Normal window + transient dialog + focus clear on close
    Window w1 = XCreateSimpleWindow(dpy, root, 10, 10, 400, 300, 0, 0, 0);
    XMapWindow(dpy, w1);
    XSync(dpy, False);

    unsigned long cl_count = 0;
    Window active = None;
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, w1, &cl_count));
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == w1);

    Window dlg = XCreateSimpleWindow(dpy, root, 0, 0, 250, 150, 0, 0, 0);
    XSetTransientForHint(dpy, dlg, w1);
    XMapWindow(dpy, dlg);
    XSync(dpy, False);
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, dlg, &cl_count) && cl_count == 2);

    XDestroyWindow(dpy, dlg);
    XDestroyWindow(dpy, w1);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == None);
    printf("PASS: Window + transient lifecycle and _NET_ACTIVE_WINDOW clear\n");

    // 3. Fullscreen ClientMessage + ConfigureRequest protection
    Window w2 = XCreateSimpleWindow(dpy, root, 40, 40, 400, 300, 0, 0, 0);
    XMapWindow(dpy, w2);
    XSync(dpy, False);
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, w2, &cl_count));

    send_root_client_msg(dpy, root, w2, a_wm_state, 1 /* ADD */, (long)a_wm_state_fs, 0);
    XWindowAttributes wa;
    WAIT_UNTIL(XGetWindowAttributes(dpy, w2, &wa) && wa.width == 1280 && wa.height == 720);

    XMoveResizeWindow(dpy, w2, 100, 100, 220, 180);
    XSync(dpy, False);
    usleep(100000);
    XSync(dpy, False);
    assert(XGetWindowAttributes(dpy, w2, &wa));
    assert(wa.x == 0 && wa.y == 0 && wa.width == 1280 && wa.height == 720);
    XDestroyWindow(dpy, w2);
    XSync(dpy, False);
    printf("PASS: Fullscreen ClientMessage and ConfigureRequest guard\n");

    // 4. Workspace switching + out-of-range ClientMessage rejection (99 and -1/0xFFFFFFFF)
    send_root_client_msg(dpy, root, root, a_cur_desk, 2L, 0, 0);
    WAIT_UNTIL(get_cardinal(dpy, root, a_cur_desk, &curdesk) && curdesk == 2);
    send_root_client_msg(dpy, root, root, a_cur_desk, 99L, 0, 0);
    send_root_client_msg(dpy, root, root, a_cur_desk, -1L, 0, 0);
    usleep(80000);
    XSync(dpy, False);
    assert(get_cardinal(dpy, root, a_cur_desk, &curdesk) && curdesk == 2);
    send_root_client_msg(dpy, root, root, a_cur_desk, 0L, 0, 0);
    WAIT_UNTIL(get_cardinal(dpy, root, a_cur_desk, &curdesk) && curdesk == 0);
    printf("PASS: Workspace switching and out-of-range payload rejection\n");

    // 5. _NET_WM_STRUT_PARTIAL dock shrinks and restores _NET_WORKAREA
    Window dock = XCreateSimpleWindow(dpy, root, 0, 0, 1280, 40, 0, 0, 0);
    XChangeProperty(dpy, dock, a_win_type, XA_ATOM, 32, PropModeReplace, (unsigned char *)&a_type_dock, 1);
    unsigned long strut[12] = {0, 0, 40, 0, 0, 0, 0, 0, 0, 1279, 0, 0};
    XChangeProperty(dpy, dock, a_strut_partial, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 12);
    XMapWindow(dpy, dock);
    XSync(dpy, False);
    WAIT_UNTIL(get_workarea(dpy, root, a_workarea, &wx, &wy, &ww, &wh) && wy == 40 && wh == 680);

    XUnmapWindow(dpy, dock);
    XSync(dpy, False);
    WAIT_UNTIL(get_workarea(dpy, root, a_workarea, &wx, &wy, &ww, &wh) && wy == 0 && wh == 720);
    XDestroyWindow(dpy, dock);
    printf("PASS: Struts shrink and restore _NET_WORKAREA\n");

    // 6. Reparented SSD default (obrender), theme_mode light/dark, EnterNotify, reload, and desktop menu disable
    Atom a_frame_extents = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Window fa = XCreateSimpleWindow(dpy, root, 40, 40, 300, 200, 0, 0, 0);
    XMapWindow(dpy, fa);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fa);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 0);
    Window fa_parent = None;
    unsigned long fe_top = 0;
    WAIT_UNTIL(get_parent_and_extents_top(dpy, fa, a_frame_extents, &fa_parent, &fe_top) &&
               fa_parent != root && fe_top > 0);

    Window fb = XCreateSimpleWindow(dpy, root, 420, 40, 300, 200, 0, 0, 0);
    XMapWindow(dpy, fb);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fb);

    // Warp pointer into fa -> EnterNotify moves focus to fa
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 120, 120);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fa);

    const char *home_dir = getenv("HOME");
    assert(home_dir != NULL);
    char cfg_path[512];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.config/muzuwm/settings.conf", home_dir);

    // Fullscreen collapses chrome to [0,0,0,0] and fills 1280x720; exit restores chrome
    send_root_client_msg(dpy, root, fa, a_wm_state, 1 /* ADD */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 0 && wa.width == 1280 && wa.height == 720);
    WAIT_UNTIL(get_parent_and_extents_top(dpy, fa, a_frame_extents, &fa_parent, &fe_top) && fe_top == 0);
    send_root_client_msg(dpy, root, fa, a_wm_state, 0 /* REMOVE */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(get_outer_attrs(dpy, root, fa, &wa) && wa.border_width == 0 && wa.width < 1200);
    WAIT_UNTIL(get_parent_and_extents_top(dpy, fa, a_frame_extents, &fa_parent, &fe_top) && fe_top > 0);

    // Live reload settings.conf enable_desktop_menu=0, theme_mode=light (stale theme_backend ignored)
    write_text_file(cfg_path,
                    "enable_desktop_menu = 0\n"
                    "focus_follows_mouse = 1\n"
                    "theme_mode = light\n"
                    "theme_backend = cairo\n");
    trigger_reload(dpy, root, a_reload, 2);
    usleep(80000);
    assert(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 0);

    // Root right-click must NOT open popup when enable_desktop_menu=0
    XEvent bev;
    memset(&bev, 0, sizeof(bev));
    bev.type = ButtonPress;
    bev.xbutton.display = dpy;
    bev.xbutton.window = root;
    bev.xbutton.root = root;
    bev.xbutton.button = Button3;
    bev.xbutton.x = 900;
    bev.xbutton.y = 500;
    bev.xbutton.x_root = 900;
    bev.xbutton.y_root = 500;
    bev.xbutton.same_screen = True;
    XSendEvent(dpy, root, False, ButtonPressMask, &bev);
    XSync(dpy, False);
    usleep(80000);
    assert(has_visible_window_with_type(dpy, root, a_win_type, a_type_popup) == 0);

    // Ctrl+Alt+Delete is NOT intercepted by MUZUwm (no pointer warp, no popup/fallback window)
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 120, 120);
    XSync(dpy, False);
    send_key_on_root(dpy, root, ControlMask | Mod1Mask, XK_Delete, 10000UL);
    usleep(80000);
    XSync(dpy, False);
    assert(has_visible_window_with_type(dpy, root, a_win_type, a_type_popup) == 0);
    Window qrr = None, qcr = None;
    int qrx = 0, qry = 0, qwx = 0, qwy = 0;
    unsigned int qmask = 0;
    assert(XQueryPointer(dpy, root, &qrr, &qcr, &qrx, &qry, &qwx, &qwy, &qmask));
    assert(qrx == 120 && qry == 120);

    // Maximized window outer frame fills workarea (1280x720) with 0px border
    Atom a_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom a_max_v = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    send_root_client_msg(dpy, root, fa, a_wm_state, 1 /* ADD */, (long)a_max_h, (long)a_max_v);
    WAIT_UNTIL(get_outer_attrs(dpy, root, fa, &wa) && wa.border_width == 0 && wa.width == 1280 && wa.height == 720);

    send_root_client_msg(dpy, root, fa, a_wm_state, 0 /* REMOVE */, (long)a_max_h, (long)a_max_v);
    WAIT_UNTIL(get_outer_attrs(dpy, root, fa, &wa) && wa.width < 1200);

    // Live reload theme_mode = dark / light keeps window reparented with fe_top > 0
    write_text_file(cfg_path,
                    "enable_desktop_menu = 0\n"
                    "focus_follows_mouse = 1\n"
                    "theme_mode = dark\n");
    trigger_reload(dpy, root, a_reload, 4);
    WAIT_UNTIL(get_parent_and_extents_top(dpy, fa, a_frame_extents, &fa_parent, &fe_top) &&
               fa_parent != root && fe_top > 0);
    write_text_file(cfg_path,
                    "enable_desktop_menu = 0\n"
                    "focus_follows_mouse = 1\n"
                    "theme_mode = light\n");
    trigger_reload(dpy, root, a_reload, 5);
    WAIT_UNTIL(get_parent_and_extents_top(dpy, fa, a_frame_extents, &fa_parent, &fe_top) &&
               fa_parent != root && fe_top > 0);
    send_root_client_msg(dpy, root, fa, a_active, 2, 0, 0);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fa);

    // 7. SSD protocols: _NET_FRAME_EXTENTS, _NET_WM_ALLOWED_ACTIONS, _NET_WM_STATE_FOCUSED, and WM_CHANGE_STATE (IconicState -> NormalState)
    Atom a_allowed = XInternAtom(dpy, "_NET_WM_ALLOWED_ACTIONS", False);
    Atom a_wm_change_state = XInternAtom(dpy, "WM_CHANGE_STATE", False);
    Atom a_wm_state_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
    Atom a_wm_state_focused = XInternAtom(dpy, "_NET_WM_STATE_FOCUSED", False);
    int fel = 0, fer = 0, fet = 0, feb = 0;
    assert(get_frame_extents_all(dpy, fa, a_frame_extents, &fel, &fer, &fet, &feb));
    assert(fet > 0 && fel >= 0 && fer >= 0 && feb >= 0);
    rdata = NULL;
    assert(XGetWindowProperty(dpy, fa, a_allowed, 0, 16, False, XA_ATOM, &rt, &rf, &rn, &ra, &rdata) == Success && rdata);
    assert(rt == XA_ATOM && rf == 32 && rn >= 4);
    XFree(rdata);
    rdata = NULL;
    assert(XGetWindowProperty(dpy, fa, a_wm_state, 0, 8, False, XA_ATOM, &rt, &rf, &rn, &ra, &rdata) == Success && rdata);
    int has_focused_atom = 0;
    for (unsigned long i = 0; i < rn; i++) {
        if (((Atom *)rdata)[i] == a_wm_state_focused) has_focused_atom = 1;
    }
    assert(has_focused_atom == 1);
    XFree(rdata);

    send_root_client_msg(dpy, root, fa, a_wm_change_state, IconicState, 0, 0);
    WAIT_UNTIL(get_outer_attrs(dpy, root, fa, &wa) && wa.map_state == IsUnmapped);
    rdata = NULL;
    assert(XGetWindowProperty(dpy, fa, a_wm_state, 0, 8, False, XA_ATOM, &rt, &rf, &rn, &ra, &rdata) == Success && rdata);
    int has_hidden_atom = 0;
    for (unsigned long i = 0; i < rn; i++) {
        if (((Atom *)rdata)[i] == a_wm_state_hidden) has_hidden_atom = 1;
    }
    assert(has_hidden_atom == 1);
    XFree(rdata);

    send_root_client_msg(dpy, root, fa, a_wm_change_state, NormalState, 0, 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.map_state == IsViewable);

    // 8. ICCCM WM_TAKE_FOCUS delivery for Globally Active clients (InputHint=False + WM_TAKE_FOCUS)
    Atom a_wm_protocols = XInternAtom(dpy, "WM_PROTOCOLS", False);
    Atom a_wm_take_focus = XInternAtom(dpy, "WM_TAKE_FOCUS", False);
    Window tf_win = XCreateSimpleWindow(dpy, root, 100, 100, 300, 200, 0, 0, 0);
    XWMHints tf_hints;
    memset(&tf_hints, 0, sizeof(tf_hints));
    tf_hints.flags = InputHint;
    tf_hints.input = False;
    XSetWMHints(dpy, tf_win, &tf_hints);
    XSetWMProtocols(dpy, tf_win, &a_wm_take_focus, 1);
    XMapWindow(dpy, tf_win);
    XSync(dpy, False);
    int got_take_focus = 0;
    for (int t = 0; t < 100 && !got_take_focus; t++) {
        while (XPending(dpy) > 0) {
            XEvent tev;
            XNextEvent(dpy, &tev);
            if (tev.type == ClientMessage &&
                tev.xclient.window == tf_win &&
                tev.xclient.message_type == a_wm_protocols &&
                (Atom)tev.xclient.data.l[0] == a_wm_take_focus) {
                got_take_focus = 1;
            }
        }
        if (!got_take_focus) { usleep(20000); XSync(dpy, False); }
    }
    assert(got_take_focus == 1);
    XDestroyWindow(dpy, tf_win);

    // 9. Global keyboard group persists across window focus changes (never per-app)
    XkbLockGroup(dpy, XkbUseCoreKbd, 1);
    XSync(dpy, False);
    XSetInputFocus(dpy, fb, RevertToPointerRoot, CurrentTime);
    XSync(dpy, False);
    usleep(60000);
    XSetInputFocus(dpy, fa, RevertToPointerRoot, CurrentTime);
    XSync(dpy, False);
    usleep(60000);
    XkbStateRec xkb_st;
    assert(XkbGetState(dpy, XkbUseCoreKbd, &xkb_st) == Success);
    assert(xkb_st.locked_group == 1);
    XkbLockGroup(dpy, XkbUseCoreKbd, 0);
    XSync(dpy, False);

    XDestroyWindow(dpy, fb);
    XDestroyWindow(dpy, fa);
    printf("PASS: Focus borders, EnterNotify, WM_TAKE_FOCUS, global XKB group, live reload, CSD protocols, and non-intercepted Ctrl+Alt+Delete verified\n");

    // 10. _NET_SUPPORTED advertises startup-notification atoms
    Atom a_supported = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_sn_id = XInternAtom(dpy, "_NET_STARTUP_ID", False);
    Atom a_sn_begin = XInternAtom(dpy, "_NET_STARTUP_INFO_BEGIN", False);
    Atom a_sn_info = XInternAtom(dpy, "_NET_STARTUP_INFO", False);
    assert(prop_has_atom(dpy, root, a_supported, a_sn_id));
    assert(prop_has_atom(dpy, root, a_supported, a_sn_begin));
    assert(prop_has_atom(dpy, root, a_supported, a_sn_info));
    printf("PASS: _NET_SUPPORTED contains _NET_STARTUP_ID, _NET_STARTUP_INFO_BEGIN, and _NET_STARTUP_INFO\n");

    // 11. Multi-chunk _NET_STARTUP_INFO_BEGIN/_NET_STARTUP_INFO -> map with _NET_STARTUP_ID -> remove: broadcast
    XSelectInput(dpy, root, PropertyChangeMask);
    XSync(dpy, False);
    while (XPending(dpy) > 0) {
        XEvent drain;
        XNextEvent(dpy, &drain);
    }

    Window sn_sender = XCreateSimpleWindow(dpy, root, 0, 0, 10, 10, 0, 0, 0);
    send_startup_notify_chunks(dpy, root, sn_sender, a_sn_begin, a_sn_info,
                               "new: ID=test-sn-1 NAME=demo");
    usleep(40000);
    XSync(dpy, False);

    Window sn_win = XCreateSimpleWindow(dpy, root, 50, 50, 260, 180, 0, 0, 0);
    const char *sn_id_val = "test-sn-1";
    XChangeProperty(dpy, sn_win, a_sn_id, a_utf8, 8, PropModeReplace,
                    (const unsigned char *)sn_id_val, (int)strlen(sn_id_val));
    XMapWindow(dpy, sn_win);
    XSync(dpy, False);

    int got_sn_remove = 0;
    int sn_accum_active = 0;
    char sn_msg_buf[128];
    size_t sn_msg_len = 0;
    memset(sn_msg_buf, 0, sizeof(sn_msg_buf));
    for (int t = 0; t < 100 && !got_sn_remove; t++) {
        while (XPending(dpy) > 0) {
            XEvent sev;
            XNextEvent(dpy, &sev);
            if (sev.type != ClientMessage || sev.xclient.format != 8) continue;
            if (sev.xclient.message_type == a_sn_begin) {
                sn_accum_active = 1;
                sn_msg_len = 0;
                sn_msg_buf[0] = '\0';
            } else if (sev.xclient.message_type != a_sn_info || !sn_accum_active) {
                continue;
            }
            for (int i = 0; i < 20; i++) {
                char ch = sev.xclient.data.b[i];
                if (ch == '\0') {
                    sn_msg_buf[sn_msg_len] = '\0';
                    if (strncmp(sn_msg_buf, "remove:", 7) == 0 &&
                        strcmp(sn_msg_buf, "remove: ID=test-sn-1") == 0) {
                        got_sn_remove = 1;
                    }
                    sn_accum_active = 0;
                    sn_msg_len = 0;
                    break;
                }
                if (sn_msg_len + 1 < sizeof(sn_msg_buf)) {
                    sn_msg_buf[sn_msg_len++] = ch;
                } else {
                    sn_accum_active = 0;
                    sn_msg_len = 0;
                    break;
                }
            }
            if (got_sn_remove) break;
        }
        if (!got_sn_remove) {
            usleep(20000);
            XSync(dpy, False);
        }
    }
    assert(got_sn_remove == 1);
    XSelectInput(dpy, root, 0);
    XDestroyWindow(dpy, sn_win);
    XDestroyWindow(dpy, sn_sender);
    XSync(dpy, False);
    printf("PASS: Multi-chunk startup-notification new: + window map emits remove: broadcast\n");

    // 12. Shaped window (XShapeCombineRectangles) unreparented with zero X errors
    int shape_ev_base = 0, shape_err_base = 0;
    assert(XShapeQueryExtension(dpy, &shape_ev_base, &shape_err_base));
    XErrorHandler prev_err_handler = XSetErrorHandler(test_x_error_handler);
    g_x_errors = 0;

    Window sh_win = XCreateSimpleWindow(dpy, root, 80, 80, 240, 180, 0, 0, 0);
    XRectangle sh_rects[2] = {
        { 0, 0, 120, 90 },
        { 120, 90, 120, 90 }
    };
    XShapeCombineRectangles(dpy, sh_win, ShapeBounding, 0, 0, sh_rects, 2, ShapeSet, Unsorted);
    XMapWindow(dpy, sh_win);
    XSync(dpy, False);

    Window sh_parent = None;
    unsigned long sh_fe_top = 0;
    WAIT_UNTIL(get_parent_and_extents_top(dpy, sh_win, a_frame_extents, &sh_parent, &sh_fe_top) &&
               sh_parent == root && sh_fe_top == 0);

    int cli_shaped = 0;
    unsigned int cli_bw = 0, cli_bh = 0;
    WAIT_UNTIL(query_bounding_shaped(dpy, sh_win, &cli_shaped, &cli_bw, &cli_bh) &&
               cli_shaped == 1 && cli_bw > 0 && cli_bh > 0);

    XDestroyWindow(dpy, sh_win);
    XSync(dpy, False);
    assert(g_x_errors == 0);
    XSetErrorHandler(prev_err_handler);
    printf("PASS: Shaped window unreparented with zero X errors\n");

    XCloseDisplay(dpy);
    return 0;
}
EOF

gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/x11_driver.c" -o "$TMP_DIR/x11_driver" -lX11 -lXext

export HOME="$TMP_DIR/home"
unset XDG_CONFIG_HOME
mkdir -p "$HOME/.config/muzuwm"
cat > "$HOME/.config/muzuwm/rules.conf" << 'RULES_EOF'
class:RuleStartupApp = mode=float, size=512x384
RULES_EOF

Xvfb -displayfd 3 -screen 0 1280x720x24 3>"$TMP_DIR/disp.txt" >/dev/null 2>&1 &
XVFB_PID=$!
for _ in $(seq 1 40); do
    if [ -s "$TMP_DIR/disp.txt" ]; then break; fi
    sleep 0.05
done
DISP_NUM=$(tr -d '[:space:]' < "$TMP_DIR/disp.txt")
[ -n "$DISP_NUM" ] || { echo "FAIL: Xvfb failed to report displayfd"; exit 1; }
DISP=":${DISP_NUM}"

export DISPLAY="$DISP"
printf 'leak:_XEnq\nleak:libcairo.so\nleak:libfontconfig.so\nleak:libGLX_mesa.so\n' > "$TMP_DIR/lsan.supp"
export LSAN_OPTIONS="suppressions=$TMP_DIR/lsan.supp"

# 1. Start primary WM
MUZUWM_SOCKET="$WM1_SOCK" "$TMP_DIR/muzuwm" >"$TMP_DIR/wm1.out" 2>"$TMP_DIR/wm1.err" &
WM1_PID=$!
sleep 0.5
kill -0 "$WM1_PID" 2>/dev/null || { echo "FAIL: WM1 exited prematurely"; cat "$TMP_DIR/wm1.err"; exit 1; }

# 2. Verify zero zombie child processes under WM1
sleep 0.1
ZOMBIES=$(ps -eo ppid=,stat= | awk -v p="$WM1_PID" '$1 == p && $2 ~ /Z/ { count++ } END { print count+0 }')
if [ "$ZOMBIES" -ne 0 ]; then
    echo "FAIL: Found $ZOMBIES zombie child process(es) under WM1"
    exit 1
fi
echo "PASS: WM1 running with zero zombie child processes"

# 3. Duplicate WM conflict must fail fast
set +e
MUZUWM_SOCKET="$WM2_SOCK" timeout -k 1 2 "$TMP_DIR/muzuwm" >"$TMP_DIR/wm2.out" 2>"$TMP_DIR/wm2.err"
WM2_RC=$?
set -e
if [ "$WM2_RC" -eq 0 ] || [ "$WM2_RC" -eq 124 ] || [ "$WM2_RC" -eq 137 ]; then
    echo "FAIL: Duplicate WM did not fail fast on BadAccess (rc=$WM2_RC)"
    cat "$TMP_DIR/wm2.err"
    exit 1
fi
if [ -e "$WM2_SOCK" ]; then
    echo "FAIL: Duplicate WM left socket file behind: $WM2_SOCK"
    exit 1
fi
echo "PASS: Duplicate WM failed fast (rc=$WM2_RC) with no leftover socket"

# 4. Run real X11 client scenarios
"$TMP_DIR/x11_driver"

# 4a. Verify FLDE EWMH gaps (_NET_CLIENT_LIST_STACKING, ABOVE/BELOW, STICKY, DEMANDS_ATTENTION/Urgency, SKIP_*)
cat > "$TMP_DIR/ewmh_flde_check.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static int prop_has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 64, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *atoms = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (atoms[i] == target) { found = 1; break; }
            }
        }
        XFree(data);
    }
    return found;
}

static int get_card(Display *dpy, Window w, Atom prop, unsigned long *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_CARDINAL && fmt == 32 && n >= 1);
        if (ok) *out = ((unsigned long *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static int stacking_index(Display *dpy, Window root, Atom a_stack, Window target) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    int idx = -1;
    if (XGetWindowProperty(dpy, root, a_stack, 0, 64, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_WINDOW && fmt == 32) {
            Window *wins = (Window *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (wins[i] == target) { idx = (int)i; break; }
            }
        }
        XFree(data);
    }
    return idx;
}

static void send_cm(Display *dpy, Window root, Window w, Atom type, long l0, long l1, long l2) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.window = w;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = l0;
    ev.xclient.data.l[1] = l1;
    ev.xclient.data.l[2] = l2;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
}

static void wait_sync(Display *dpy) {
    XSync(dpy, False);
    usleep(60000);
    XSync(dpy, False);
}

static Window find_outer(Display *dpy, Window root, Window w) {
    Window rr = None, p = None, *ch = NULL;
    unsigned int nc = 0;
    Window outer = w;
    if (XQueryTree(dpy, w, &rr, &p, &ch, &nc)) {
        if (ch) { XFree(ch); ch = NULL; }
        if (p && p != root) {
            Window gp = None;
            if (XQueryTree(dpy, p, &rr, &gp, &ch, &nc)) {
                if (ch) { XFree(ch); ch = NULL; }
                outer = (gp && gp != root) ? gp : p;
            }
        }
    }
    return outer;
}

static int prop_eq_str(Display *dpy, Window w, Atom prop, const char *expected) {
    Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
    int ok = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d) == Success && d) {
        ok = (t == XA_STRING && f == 8 && n == strlen(expected) &&
              memcmp(d, expected, n) == 0);
        XFree(d);
    }
    return ok;
}

static int prop_unset(Display *dpy, Window w, Atom prop) {
    Atom t = None; int f = 0; unsigned long n = 0, af = 0; unsigned char *d = NULL;
    int rc = XGetWindowProperty(dpy, w, prop, 0, 32, False, AnyPropertyType, &t, &f, &n, &af, &d);
    if (d) XFree(d);
    return (rc == Success && t == None && n == 0);
}

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    Atom a_supported = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
    Atom a_below = XInternAtom(dpy, "_NET_WM_STATE_BELOW", False);
    Atom a_sticky = XInternAtom(dpy, "_NET_WM_STATE_STICKY", False);
    Atom a_attn = XInternAtom(dpy, "_NET_WM_STATE_DEMANDS_ATTENTION", False);
    Atom a_skip_tb = XInternAtom(dpy, "_NET_WM_STATE_SKIP_TASKBAR", False);
    Atom a_skip_pg = XInternAtom(dpy, "_NET_WM_STATE_SKIP_PAGER", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom a_desktop = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
    Atom a_cur_desk = XInternAtom(dpy, "_NET_CURRENT_DESKTOP", False);

    /* 1. All 7 new atoms must be advertised in _NET_SUPPORTED */
    assert(prop_has_atom(dpy, root, a_supported, a_stack));
    assert(prop_has_atom(dpy, root, a_supported, a_above));
    assert(prop_has_atom(dpy, root, a_supported, a_below));
    assert(prop_has_atom(dpy, root, a_supported, a_sticky));
    assert(prop_has_atom(dpy, root, a_supported, a_attn));
    assert(prop_has_atom(dpy, root, a_supported, a_skip_tb));
    assert(prop_has_atom(dpy, root, a_supported, a_skip_pg));

    Window w_a = XCreateSimpleWindow(dpy, root, 40, 40, 220, 160, 0, 0, 0);
    Window w_b = XCreateSimpleWindow(dpy, root, 80, 80, 220, 160, 0, 0, 0);
    XMapWindow(dpy, w_a);
    wait_sync(dpy);
    XMapWindow(dpy, w_b);
    wait_sync(dpy);

    /* 2. Stacking list reflects z-order (w_b raised above w_a) */
    assert(stacking_index(dpy, root, a_stack, w_a) >= 0);
    assert(stacking_index(dpy, root, a_stack, w_b) > stacking_index(dpy, root, a_stack, w_a));

    /* 3. ABOVE keeps w_a above w_b even after activating w_b */
    send_cm(dpy, root, w_a, a_state, 1, (long)a_above, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_above));
    send_cm(dpy, root, w_b, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_a) > stacking_index(dpy, root, a_stack, w_b));

    /* 4. BELOW clears ABOVE and drops w_a beneath w_b */
    send_cm(dpy, root, w_a, a_state, 1, (long)a_below, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_below));
    assert(!prop_has_atom(dpy, w_a, a_state, a_above));
    assert(stacking_index(dpy, root, a_stack, w_a) < stacking_index(dpy, root, a_stack, w_b));

    /* 5. SKIP_TASKBAR & SKIP_PAGER persist across focus changes */
    send_cm(dpy, root, w_a, a_state, 1, (long)a_skip_tb, (long)a_skip_pg);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_b, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_skip_tb));
    assert(prop_has_atom(dpy, w_a, a_state, a_skip_pg));
    assert(prop_has_atom(dpy, w_a, a_state, a_below));

    /* 6. STICKY sets _NET_WM_DESKTOP = 0xFFFFFFFF and stays mapped across workspace switch */
    send_cm(dpy, root, w_a, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    unsigned long desk = 0;
    assert(get_card(dpy, w_a, a_desktop, &desk) && (desk & 0xFFFFFFFFUL) == 0xFFFFFFFFUL);
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    XWindowAttributes wa;
    assert(XGetWindowAttributes(dpy, w_a, &wa) != 0 && wa.map_state == IsViewable);
    assert(XGetWindowAttributes(dpy, w_b, &wa) != 0 && wa.map_state != IsViewable);

    /* Activating sticky w_a on workspace 1 must NOT yank back to workspace 0 */
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    unsigned long cd = 99;
    assert(get_card(dpy, root, a_cur_desk, &cd) && cd == 1);

    /* Unsticking focused non-origin w_a must hide it and release _NET_ACTIVE_WINDOW */
    send_cm(dpy, root, w_a, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);
    assert(XGetWindowAttributes(dpy, w_a, &wa) != 0 && wa.map_state != IsViewable);
    assert(!prop_has_atom(dpy, w_a, a_state, XInternAtom(dpy, "_NET_WM_STATE_FOCUSED", False)));

    /* Re-stick on workspace 0, switch to 1, verify UnmapNotify removes sticky window cleanly */
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    Window w_s = XCreateSimpleWindow(dpy, root, 120, 120, 200, 140, 0, 0, 0);
    XMapWindow(dpy, w_s);
    wait_sync(dpy);
    send_cm(dpy, root, w_s, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 2, 0, 0);
    wait_sync(dpy);
    XUnmapWindow(dpy, w_s);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_s) == -1);
    XDestroyWindow(dpy, w_s);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* 6b. Transient dialog over ABOVE parent stays above parent, and fullscreen exit restacks */
    Atom a_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_above, 0);
    wait_sync(dpy);
    Window w_dlg = XCreateSimpleWindow(dpy, root, 90, 90, 140, 100, 0, 0, 0);
    XSetTransientForHint(dpy, w_dlg, w_a);
    XMapWindow(dpy, w_dlg);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_dlg) > stacking_index(dpy, root, a_stack, w_a));
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_dlg) > stacking_index(dpy, root, a_stack, w_a));
    XDestroyWindow(dpy, w_dlg);
    wait_sync(dpy);

    send_cm(dpy, root, w_b, a_state, 1, (long)a_fs, 0);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_b) > stacking_index(dpy, root, a_stack, w_a));
    send_cm(dpy, root, w_b, a_state, 0, (long)a_fs, 0);
    wait_sync(dpy);
    assert(stacking_index(dpy, root, a_stack, w_a) > stacking_index(dpy, root, a_stack, w_b));

    /* 7. DEMANDS_ATTENTION via ClientMessage and XUrgencyHint clears on focus */
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 10, 10);
    XSync(dpy, False);
    send_cm(dpy, root, w_a, a_state, 0, (long)a_above, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_b, a_active, 2, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_attn, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_attn));
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(!prop_has_atom(dpy, w_a, a_state, a_attn));

    send_cm(dpy, root, w_b, a_active, 2, 0, 0);
    wait_sync(dpy);
    XWMHints hints;
    memset(&hints, 0, sizeof(hints));
    hints.flags = XUrgencyHint;
    XSetWMHints(dpy, w_a, &hints);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_attn));
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(!prop_has_atom(dpy, w_a, a_state, a_attn));

    /* Unrelated WM_HINTS update without XUrgencyHint must NOT clear EWMH DEMANDS_ATTENTION */
    send_cm(dpy, root, w_b, a_active, 2, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_attn, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_attn));
    hints.flags = InputHint;
    hints.input = True;
    XSetWMHints(dpy, w_a, &hints);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_attn));
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(!prop_has_atom(dpy, w_a, a_state, a_attn));

    /* _NET_WM_DESKTOP = 0xFFFFFFFF ClientMessage marks window sticky */
    send_cm(dpy, root, w_a, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_desktop, 0xFFFFFFFFL, 0, 0);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_a, a_state, a_sticky));
    assert(get_card(dpy, w_a, a_desktop, &desk) && (desk & 0xFFFFFFFFUL) == 0xFFFFFFFFUL);

    /* Transient dialog spawned by sticky window on non-origin workspace inherits sticky */
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    Window w_sdlg = XCreateSimpleWindow(dpy, root, 110, 110, 140, 90, 0, 0, 0);
    XSetTransientForHint(dpy, w_sdlg, w_a);
    XMapWindow(dpy, w_sdlg);
    wait_sync(dpy);
    assert(prop_has_atom(dpy, w_sdlg, a_state, a_sticky));
    assert(XGetWindowAttributes(dpy, w_sdlg, &wa) != 0 && wa.map_state == IsViewable);
    XDestroyWindow(dpy, w_sdlg);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* 8. _MUZU_WS_SLIDE direction hints on workspace switch & clear on minimize */
    Atom a_ws_slide = XInternAtom(dpy, "_MUZU_WS_SLIDE", False);
    Atom a_wm_change = XInternAtom(dpy, "WM_CHANGE_STATE", False);
    Window rr = None, p_a = None, p_b = None, *ch = NULL;
    unsigned int nc = 0;
    Window outer_a = w_a, outer_b = w_b;
    if (XQueryTree(dpy, w_a, &rr, &p_a, &ch, &nc)) {
        if (ch) { XFree(ch); ch = NULL; }
        if (p_a && p_a != root) {
            Window gp = None;
            if (XQueryTree(dpy, p_a, &rr, &gp, &ch, &nc)) { if (ch) { XFree(ch); ch = NULL; } if (gp && gp != root) outer_a = gp; }
        }
    }
    if (XQueryTree(dpy, w_b, &rr, &p_b, &ch, &nc)) {
        if (ch) { XFree(ch); ch = NULL; }
        if (p_b && p_b != root) {
            Window gp = None;
            if (XQueryTree(dpy, p_b, &rr, &gp, &ch, &nc)) { if (ch) { XFree(ch); ch = NULL; } if (gp && gp != root) outer_b = gp; }
        }
    }

    /* Move w_b to ws 1 (single-window move clears _MUZU_WS_SLIDE), ensure w_a is non-sticky on ws 0 */
    send_cm(dpy, root, w_a, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_b, a_desktop, 1, 0, 0);
    wait_sync(dpy);

    /* Switch 0 -> 1: w_a outgoing slide_out_left, w_b incoming slide_in_right */
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    {
        Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
        assert(XGetWindowProperty(dpy, outer_a, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d) == Success && d);
        assert(t == XA_STRING && f == 8 && strcmp((char *)d, "slide_out_left") == 0);
        XFree(d); d = NULL;
        assert(XGetWindowProperty(dpy, outer_b, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d) == Success && d);
        assert(t == XA_STRING && f == 8 && strcmp((char *)d, "slide_in_right") == 0);
        XFree(d);
    }

    /* Switch 1 -> 0: w_b outgoing slide_out_right, w_a incoming slide_in_left */
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);
    {
        Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
        assert(XGetWindowProperty(dpy, outer_b, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d) == Success && d);
        assert(t == XA_STRING && f == 8 && strcmp((char *)d, "slide_out_right") == 0);
        XFree(d); d = NULL;
        assert(XGetWindowProperty(dpy, outer_a, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d) == Success && d);
        assert(t == XA_STRING && f == 8 && strcmp((char *)d, "slide_in_left") == 0);
        XFree(d);
    }

    /* Minimizing w_a deletes _MUZU_WS_SLIDE, and switching workspaces while minimized keeps it unset */
    send_cm(dpy, root, w_a, a_wm_change, IconicState, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);
    {
        Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
        XGetWindowProperty(dpy, outer_a, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d);
        assert(n == 0);
        if (d) XFree(d);
    }

    /* Sticky window keeps no stale _MUZU_WS_SLIDE during workspace switch */
    send_cm(dpy, root, w_a, a_active, 2, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    {
        Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
        XGetWindowProperty(dpy, outer_a, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d);
        assert(n == 0);
        if (d) XFree(d);
    }
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* Sticky toggle on a non-minimized window clears stale _MUZU_WS_SLIDE (w_b has slide_out_right) */
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_b, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    {
        Atom t; int f; unsigned long n, af; unsigned char *d = NULL;
        XGetWindowProperty(dpy, outer_b, a_ws_slide, 0, 32, False, XA_STRING, &t, &f, &n, &af, &d);
        assert(n == 0);
        if (d) XFree(d);
    }
    send_cm(dpy, root, w_b, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* 9. _MUZU_ANIM_HINT emission & stale-hint clearing across transitions */
    Atom a_anim_hint = XInternAtom(dpy, "_MUZU_ANIM_HINT", False);
    Atom a_shaded = XInternAtom(dpy, "_NET_WM_STATE_SHADED", False);
    Atom a_max_v = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    Atom a_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom a_show_desk = XInternAtom(dpy, "_NET_SHOWING_DESKTOP", False);
    Atom a_mr = XInternAtom(dpy, "_NET_WM_MOVERESIZE", False);

    /* Ensure w_a is non-sticky on ws 0 before creating w_h */
    send_cm(dpy, root, w_a, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);

    /* Initial manage clears pre-set _MUZU_ANIM_HINT */
    Window w_h = XCreateSimpleWindow(dpy, root, 140, 100, 260, 180, 0, 0, 0);
    XChangeProperty(dpy, w_h, a_anim_hint, XA_STRING, 8, PropModeReplace,
                    (const unsigned char *)"minimize", 8);
    XMapWindow(dpy, w_h);
    wait_sync(dpy);
    Window outer_h = find_outer(dpy, root, w_h);
    assert(prop_unset(dpy, w_h, a_anim_hint));
    assert(prop_unset(dpy, outer_h, a_anim_hint));

    /* Switch 0 -> 1 -> 0 gives w_h slide_in_left, then minimize clears slide and sets "minimize" */
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_ws_slide, "slide_in_left"));
    send_cm(dpy, root, w_h, a_wm_change, IconicState, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_ws_slide));
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "minimize"));

    /* Restore clears slide and sets "restore" */
    send_cm(dpy, root, w_h, a_active, 2, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_ws_slide));
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "restore"));

    /* Workspace switch clears _MUZU_ANIM_HINT on outgoing (non-sticky) and sticky windows */
    send_cm(dpy, root, w_a, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_a, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_a, a_anim_hint, "shade"));
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    assert(prop_eq_str(dpy, outer_h, a_ws_slide, "slide_out_left"));
    assert(prop_unset(dpy, outer_a, a_anim_hint));
    send_cm(dpy, root, w_a, a_state, 0, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_a, a_anim_hint, "unshade"));
    send_cm(dpy, root, w_a, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);
    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* Show desktop hide sets "minimize" & clears slide; unhide sets "restore" & clears slide */
    assert(prop_eq_str(dpy, outer_h, a_ws_slide, "slide_in_left"));
    send_cm(dpy, root, root, a_show_desk, 1, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_ws_slide));
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "minimize"));

    /* Showing-desktop re-hide on workspace switch sets "minimize" & clears slide on ws 1's w_b */
    send_cm(dpy, root, root, a_cur_desk, 1, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_b, a_ws_slide));
    assert(prop_eq_str(dpy, outer_b, a_anim_hint, "minimize"));

    send_cm(dpy, root, root, a_show_desk, 0, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_b, a_ws_slide));
    assert(prop_eq_str(dpy, outer_b, a_anim_hint, "restore"));

    send_cm(dpy, root, root, a_cur_desk, 0, 0, 0);
    wait_sync(dpy);

    /* Shade / unshade on w_h */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "shade"));
    send_cm(dpy, root, w_h, a_state, 0, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "unshade"));

    /* Single-window move clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_desktop, 1, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_desktop, 0, 0, 0);
    wait_sync(dpy);

    /* Sticky toggle via _NET_WM_STATE and _NET_WM_DESKTOP = 0xFFFFFFFF clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "shade"));
    send_cm(dpy, root, w_h, a_state, 1, (long)a_sticky, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);

    send_cm(dpy, root, w_h, a_state, 0, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "unshade"));
    send_cm(dpy, root, w_h, a_desktop, 0xFFFFFFFFL, 0, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_state, 0, (long)a_sticky, 0);
    wait_sync(dpy);

    /* Maximize toggle clears _MUZU_ANIM_HINT (even after shade -> auto-unshade) */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "shade"));
    send_cm(dpy, root, w_h, a_state, 1, (long)a_max_h, (long)a_max_v);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_state, 0, (long)a_max_h, (long)a_max_v);
    wait_sync(dpy);

    /* Fullscreen toggle clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "shade"));
    send_cm(dpy, root, w_h, a_state, 1, (long)a_fs, 0);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_state, 0, (long)a_fs, 0);
    wait_sync(dpy);

    /* Pointer resize drag start clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    send_cm(dpy, root, w_h, a_state, 0, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "unshade"));
    send_cm(dpy, root, w_h, a_mr, 140, 180, 7 /* SIZE_LEFT */);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_mr, 0, 0, 11 /* CANCEL */);
    wait_sync(dpy);

    /* Pointer move drag start clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_state, 1, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "shade"));
    send_cm(dpy, root, w_h, a_mr, 200, 180, 8 /* MOVE */);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_mr, 0, 0, 11 /* CANCEL */);
    wait_sync(dpy);

    /* Keyboard move drag start clears _MUZU_ANIM_HINT */
    send_cm(dpy, root, w_h, a_state, 0, (long)a_shaded, 0);
    wait_sync(dpy);
    assert(prop_eq_str(dpy, outer_h, a_anim_hint, "unshade"));
    send_cm(dpy, root, w_h, a_mr, 200, 180, 9 /* MOVE_KEYBOARD */);
    wait_sync(dpy);
    assert(prop_unset(dpy, outer_h, a_anim_hint));
    send_cm(dpy, root, w_h, a_mr, 0, 0, 11 /* CANCEL */);
    wait_sync(dpy);

    XDestroyWindow(dpy, w_h);
    XDestroyWindow(dpy, w_a);
    XDestroyWindow(dpy, w_b);
    wait_sync(dpy);
    XCloseDisplay(dpy);
    printf("PASS: FLDE EWMH gaps + _MUZU_WS_SLIDE + _MUZU_ANIM_HINT\n");
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/ewmh_flde_check.c" -o "$TMP_DIR/ewmh_flde_check" -lX11
"$TMP_DIR/ewmh_flde_check"

# 4b. Verify rules.conf loading, live reload, and manage-time application
cat > "$TMP_DIR/rules_check.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static int prop_has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 64, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *atoms = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (atoms[i] == target) { found = 1; break; }
            }
        }
        XFree(data);
    }
    return found;
}

static int get_card(Display *dpy, Window w, Atom prop, unsigned long *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_CARDINAL && fmt == 32 && n >= 1);
        if (ok) *out = ((unsigned long *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static int get_window_prop(Display *dpy, Window w, Atom prop, Window *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_WINDOW && fmt == 32 && n >= 1);
        if (ok) *out = ((Window *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static void send_cm(Display *dpy, Window root, Window w, Atom type, long l0, long l1, long l2) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.window = w;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = l0;
    ev.xclient.data.l[1] = l1;
    ev.xclient.data.l[2] = l2;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
}

static int get_outer_attrs(Display *dpy, Window root, Window w, XWindowAttributes *out_wa) {
    Window rr = None, pr = None, *ch = NULL;
    unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return 0;
    if (ch) { XFree(ch); ch = NULL; }
    Window target = w;
    if (pr != None && pr != root) {
        Window rr2 = None, gp = None;
        if (XQueryTree(dpy, pr, &rr2, &gp, &ch, &nc)) {
            if (ch) XFree(ch);
            if (gp != None && gp != root) target = gp;
        }
    }
    return XGetWindowAttributes(dpy, target, out_wa);
}

static int get_frame_extents_all(Display *dpy, Window w, Atom a_fe,
                                 int *l, int *r, int *t, int *b) {
    Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
    if (XGetWindowProperty(dpy, w, a_fe, 0, 4, False, XA_CARDINAL,
                           &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
        int ok = (rt == XA_CARDINAL && rf == 32 && rn == 4);
        if (ok) {
            unsigned long *v = (unsigned long *)rdata;
            if (l) *l = (int)v[0];
            if (r) *r = (int)v[1];
            if (t) *t = (int)v[2];
            if (b) *b = (int)v[3];
        }
        XFree(rdata);
        return ok;
    }
    return 0;
}

static void set_class(Display *dpy, Window w, const char *res_name, const char *res_class) {
    XClassHint *ch = XAllocClassHint();
    assert(ch != NULL);
    ch->res_name = (char *)res_name;
    ch->res_class = (char *)res_class;
    XSetClassHint(dpy, w, ch);
    XFree(ch);
}

#define WAIT_UNTIL(cond) do { \
    int _tries = 0; \
    while (!(cond) && _tries < 100) { usleep(20000); XSync(dpy, False); _tries++; } \
    assert(cond); \
} while (0)

int main(void) {
    const char *home_dir = getenv("HOME");
    assert(home_dir != NULL);

    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    Atom a_reload = XInternAtom(dpy, "_MUZU_RELOAD_SETTINGS", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
    Atom a_below = XInternAtom(dpy, "_NET_WM_STATE_BELOW", False);
    Atom a_sticky = XInternAtom(dpy, "_NET_WM_STATE_STICKY", False);
    Atom a_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
    Atom a_desktop = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);

    XWindowAttributes wa;
    unsigned long desk = 0;
    Window active = None;

    /* 0. RuleStartupApp loaded at WM startup from rules.conf */
    Window w_startup = XCreateSimpleWindow(dpy, root, 40, 40, 200, 150, 0, 0, 0);
    set_class(dpy, w_startup, "rulestartupapp", "RuleStartupApp");
    XMapWindow(dpy, w_startup);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_startup, &wa) && wa.width == 512 && wa.height == 384);
    XDestroyWindow(dpy, w_startup);
    XSync(dpy, False);

    char rules_path[512];
    snprintf(rules_path, sizeof(rules_path), "%s/.config/muzuwm/rules.conf", home_dir);
    FILE *rf = fopen(rules_path, "w");
    assert(rf != NULL);
    fprintf(rf,
            "class:RuleTestApp = workspace=2, mode=float, center=1, size=640x480, sticky=1, layer=above\n"
            "class:RuleNoFocusBorder = mode=float, border=0, focus=0, size=320x240\n"
            "class:RuleWsClamp = workspace=10, mode=float, size=300x200\n"
            "class:RuleFsApp = fullscreen=1, layer=below\n"
            "class:RuleNoFsApp = fullscreen=0, size=400x300\n"
            "class:RuleTiledApp = mode=tile\n"
            "class:RuleTiledBorderless = mode=tile, border=0\n");
    fclose(rf);

    /* Trigger live settings reload to load the newly written rules.conf */
    usleep(150000);
    unsigned long rel_val = 2;
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&rel_val, 1);
    XSync(dpy, False);
    usleep(150000);

    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 10, 10);
    XSync(dpy, False);

    /* 1. RuleTestApp: size=640x480, centered, sticky (0xFFFFFFFF), layer=above (not below) */
    Window w_rule = XCreateSimpleWindow(dpy, root, 20, 20, 200, 150, 0, 0, 0);
    set_class(dpy, w_rule, "ruletestapp", "RuleTestApp");
    XMapWindow(dpy, w_rule);
    XSync(dpy, False);

    WAIT_UNTIL(XGetWindowAttributes(dpy, w_rule, &wa) && wa.width == 640 && wa.height == 480);
    Atom a_fe = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    int rfl = 0, rfr = 0, rft = 0, rfb = 0;
    assert(get_frame_extents_all(dpy, w_rule, a_fe, &rfl, &rfr, &rft, &rfb) && rft > 0);
    XWindowAttributes wa_out;
    assert(get_outer_attrs(dpy, root, w_rule, &wa_out));
    /* Inner centered at (320, 120), outer frame offset by frame_l / frame_t */
    assert(wa_out.x == 320 - rfl && wa_out.y == 120 - rft);
    assert(wa_out.width == 640 + rfl + rfr && wa_out.height == 480 + rft + rfb);
    WAIT_UNTIL(get_card(dpy, w_rule, a_desktop, &desk) && (desk & 0xFFFFFFFFUL) == 0xFFFFFFFFUL);
    WAIT_UNTIL(prop_has_atom(dpy, w_rule, a_state, a_above));
    assert(!prop_has_atom(dpy, w_rule, a_state, a_below));
    assert(prop_has_atom(dpy, w_rule, a_state, a_sticky));
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == w_rule);

    /* 2. RuleNoFocusBorder: border=0 stays 0 even after focusing, focus=0 does not steal focus on map */
    Window w_nfb = XCreateSimpleWindow(dpy, root, 800, 400, 180, 120, 0, 0, 0);
    set_class(dpy, w_nfb, "rulenofocusborder", "RuleNoFocusBorder");
    XMapWindow(dpy, w_nfb);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_nfb, &wa) && wa.width == 320 && wa.height == 240 && wa.border_width == 0);
    usleep(80000);
    XSync(dpy, False);
    assert(get_window_prop(dpy, root, a_active, &active) && active == w_rule);
    send_cm(dpy, root, w_nfb, a_active, 2, 0, 0);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == w_nfb);
    assert(XGetWindowAttributes(dpy, w_nfb, &wa) && wa.border_width == 0);

    /* 3. RuleWsClamp: workspace=10 clamped to 3 (num_workspaces-1), starts unmapped on ws 0 */
    Window w_ws = XCreateSimpleWindow(dpy, root, 100, 100, 180, 120, 0, 0, 0);
    set_class(dpy, w_ws, "rulewsclamp", "RuleWsClamp");
    XMapWindow(dpy, w_ws);
    XSync(dpy, False);
    WAIT_UNTIL(get_card(dpy, w_ws, a_desktop, &desk) && desk == 3);
    assert(XGetWindowAttributes(dpy, w_ws, &wa) && wa.map_state != IsViewable);
    assert(wa.width == 300 && wa.height == 200);

    /* 4. RuleFsApp: fullscreen=1 and layer=below (mutually exclusive with above) */
    Window w_fs = XCreateSimpleWindow(dpy, root, 50, 50, 220, 160, 0, 0, 0);
    set_class(dpy, w_fs, "rulefsapp", "RuleFsApp");
    XMapWindow(dpy, w_fs);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_fs, &wa) && wa.width == 1280 && wa.height == 720 && wa.border_width == 0);
    assert(prop_has_atom(dpy, w_fs, a_state, a_fs));
    assert(prop_has_atom(dpy, w_fs, a_state, a_below));
    assert(!prop_has_atom(dpy, w_fs, a_state, a_above));

    /* 5. RuleNoFsApp: fullscreen=0 overrides initial _NET_WM_STATE_FULLSCREEN */
    Window w_nofs = XCreateSimpleWindow(dpy, root, 60, 60, 220, 160, 0, 0, 0);
    set_class(dpy, w_nofs, "rulenofsapp", "RuleNoFsApp");
    XChangeProperty(dpy, w_nofs, a_state, XA_ATOM, 32, PropModeReplace, (unsigned char *)&a_fs, 1);
    XMapWindow(dpy, w_nofs);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_nofs, &wa) && wa.width == 400 && wa.height == 300);
    assert(!prop_has_atom(dpy, w_nofs, a_state, a_fs));

    /* 6. RuleTiledApp: mode=tile triggers layout calculation (single tiled client outer frame fills workarea) */
    Window w_tile = XCreateSimpleWindow(dpy, root, 60, 60, 220, 160, 0, 0, 0);
    set_class(dpy, w_tile, "ruletiledapp", "RuleTiledApp");
    XMapWindow(dpy, w_tile);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, w_tile, &wa) && wa.width == 1280 && wa.height == 720 && wa.border_width == 0);
    XDestroyWindow(dpy, w_tile);
    XSync(dpy, False);

    /* 7. RuleTiledBorderless: mode=tile, border=0 fills full workarea (tiled, maximized, and after live reload) */
    Window w_tile_bl = XCreateSimpleWindow(dpy, root, 60, 60, 220, 160, 0, 0, 0);
    set_class(dpy, w_tile_bl, "ruletiledborderless", "RuleTiledBorderless");
    XMapWindow(dpy, w_tile_bl);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_tile_bl, &wa) && wa.width == 1280 && wa.height == 720 && wa.border_width == 0);
    Atom a_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom a_max_v = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    send_cm(dpy, root, w_tile_bl, a_state, 1, (long)a_max_h, (long)a_max_v);
    WAIT_UNTIL(XGetWindowAttributes(dpy, w_tile_bl, &wa) && wa.width == 1280 && wa.height == 720 && wa.border_width == 0);
    unsigned long rel_val2 = 3;
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&rel_val2, 1);
    XSync(dpy, False);
    usleep(120000);
    XSync(dpy, False);
    assert(XGetWindowAttributes(dpy, w_tile_bl, &wa) && wa.width == 1280 && wa.height == 720 && wa.border_width == 0);

    XDestroyWindow(dpy, w_tile_bl);
    XDestroyWindow(dpy, w_nofs);
    XDestroyWindow(dpy, w_fs);
    XDestroyWindow(dpy, w_ws);
    XDestroyWindow(dpy, w_nfb);
    XDestroyWindow(dpy, w_rule);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    printf("PASS: rules.conf startup load, live reload, and manage-time rule application verified\n");
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/rules_check.c" -o "$TMP_DIR/rules_check" -lX11
"$TMP_DIR/rules_check"

# 4c. Verify new_window_behavior = tile live reload, BSP tiling, Super+Left/Right,
#     exit keeps geometry, and float-like-tile placement with new_window_behavior = float
cat > "$TMP_DIR/tiling_mode_check.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>

static int get_window_prop(Display *dpy, Window w, Atom prop, Window *out) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        int ok = (type == XA_WINDOW && fmt == 32 && n >= 1);
        if (ok) *out = ((Window *)data)[0];
        XFree(data);
        return ok;
    }
    return 0;
}

static void send_cm(Display *dpy, Window root, Window w, Atom type, long l0, long l1, long l2) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.window = w;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = l0;
    ev.xclient.data.l[1] = l1;
    ev.xclient.data.l[2] = l2;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
}

static int has_snap_preview_visible(Display *dpy, Window root) {
    Window rr = None, pr = None, *children = NULL;
    unsigned int n = 0;
    int found = 0;
    Atom a_opacity = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);
    if (!XQueryTree(dpy, root, &rr, &pr, &children, &n) || !children) return 0;
    for (unsigned int i = 0; i < n; i++) {
        XWindowAttributes wa;
        if (!XGetWindowAttributes(dpy, children[i], &wa) ||
            wa.map_state != IsViewable || !wa.override_redirect) continue;
        Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
        if (XGetWindowProperty(dpy, children[i], a_opacity, 0, 1, False, XA_CARDINAL,
                               &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
            if (rt == XA_CARDINAL && rf == 32 && rn >= 1) found = 1;
            XFree(rdata);
        }
        if (found) break;
    }
    XFree(children);
    return found;
}

static void send_key_on_root(Display *dpy, Window root, unsigned int state, KeySym sym, unsigned long time_ms) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = KeyPress;
    ev.xkey.display = dpy;
    ev.xkey.window = root;
    ev.xkey.root = root;
    ev.xkey.subwindow = None;
    ev.xkey.time = time_ms;
    ev.xkey.state = state;
    ev.xkey.keycode = XKeysymToKeycode(dpy, sym);
    ev.xkey.same_screen = True;
    XSendEvent(dpy, root, False, KeyPressMask, &ev);
    XSync(dpy, False);
}

static int get_outer_attrs(Display *dpy, Window root, Window w, XWindowAttributes *out_wa) {
    Window rr = None, pr = None, *ch = NULL;
    unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return 0;
    if (ch) { XFree(ch); ch = NULL; }
    Window target = w;
    if (pr != None && pr != root) {
        Window rr2 = None, gp = None;
        if (XQueryTree(dpy, pr, &rr2, &gp, &ch, &nc)) {
            if (ch) XFree(ch);
            if (gp != None && gp != root) target = gp;
        }
    }
    return XGetWindowAttributes(dpy, target, out_wa);
}

static int get_frame_extents_all(Display *dpy, Window w, Atom a_fe,
                                 int *l, int *r, int *t, int *b) {
    Atom rt; int rf; unsigned long rn, ra; unsigned char *rdata = NULL;
    if (XGetWindowProperty(dpy, w, a_fe, 0, 4, False, XA_CARDINAL,
                           &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
        int ok = (rt == XA_CARDINAL && rf == 32 && rn == 4);
        if (ok) {
            unsigned long *v = (unsigned long *)rdata;
            if (l) *l = (int)v[0];
            if (r) *r = (int)v[1];
            if (t) *t = (int)v[2];
            if (b) *b = (int)v[3];
        }
        XFree(rdata);
        return ok;
    }
    return 0;
}

static void reload_behavior(Display *dpy, Window root, Atom a_reload,
                            const char *cfg_path, const char *behavior, unsigned long seq) {
    FILE *sf = fopen(cfg_path, "w");
    assert(sf != NULL);
    fprintf(sf,
            "new_window_behavior = %s\n"
            "focus_follows_mouse = 0\n"
            "enable_desktop_menu = 0\n"
            "theme_mode = light\n",
            behavior);
    fclose(sf);

    usleep(120000);
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&seq, 1);
    XSync(dpy, False);
    usleep(120000);
}

#define WAIT_UNTIL(cond) do { \
    int _tries = 0; \
    while (!(cond) && _tries < 100) { usleep(20000); XSync(dpy, False); _tries++; } \
    assert(cond); \
} while (0)

int main(void) {
    const char *home_dir = getenv("HOME");
    assert(home_dir != NULL);

    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    Atom a_reload = XInternAtom(dpy, "_MUZU_RELOAD_SETTINGS", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom a_fe = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);

    char cfg_path[512];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.config/muzuwm/settings.conf", home_dir);

    reload_behavior(dpy, root, a_reload, cfg_path, "float", 3);

    XWindowAttributes wa1, wa2, wa3, wa_in;
    int fl1 = 0, fr1 = 0, ft1 = 0, fb1 = 0;

    /* 1. True free-floating placement with new_window_behavior = float */
    Window f1 = XCreateSimpleWindow(dpy, root, 30, 30, 250, 180, 0, 0, 0);
    XMapWindow(dpy, f1);
    XSync(dpy, False);
    WAIT_UNTIL(get_frame_extents_all(dpy, f1, a_fe, &fl1, &fr1, &ft1, &fb1) && ft1 > 0 &&
               XGetWindowAttributes(dpy, f1, &wa_in) && wa_in.width == 250 && wa_in.height == 180 &&
               get_outer_attrs(dpy, root, f1, &wa1) &&
               wa1.x == ((30 - fl1) > 0 ? (30 - fl1) : 0) &&
               wa1.y == ((30 - ft1) > 0 ? (30 - ft1) : 0) &&
               wa1.width == 250 + fl1 + fr1 && wa1.height == 180 + ft1 + fb1);
    int f1_init_x = wa1.x, f1_init_y = wa1.y;

    Window f2 = XCreateSimpleWindow(dpy, root, 60, 60, 250, 180, 0, 0, 0);
    XMapWindow(dpy, f2);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, f2, &wa_in) && wa_in.width == 250 && wa_in.height == 180 &&
               get_outer_attrs(dpy, root, f2, &wa2) &&
               wa2.x == ((60 - fl1) > 0 ? (60 - fl1) : 0) &&
               wa2.y == ((60 - ft1) > 0 ? (60 - ft1) : 0) &&
               wa2.width == 250 + fl1 + fr1 && wa2.height == 180 + ft1 + fb1);
    /* f1 must NOT be locked or resized by f2 mapping in float mode */
    assert(get_outer_attrs(dpy, root, f1, &wa1));
    assert(wa1.x == f1_init_x && wa1.y == f1_init_y &&
           wa1.width == 250 + fl1 + fr1 && wa1.height == 180 + ft1 + fb1);

    /* f2 must remain CLIENT_FLOATING (free to move/resize via ConfigureRequest) */
    XMoveResizeWindow(dpy, f2, 100, 120, 420, 310);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f2, &wa2) &&
               wa2.x == 100 && wa2.y == 120 &&
               wa2.width == 420 + fl1 + fr1 && wa2.height == 310 + ft1 + fb1);

    /* 2. Live reload new_window_behavior = tile arranges windows via BSP tree */
    reload_behavior(dpy, root, a_reload, cfg_path, "tile", 4);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720 &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 720);

    /* 3. Focus f1 and send Super+Down (float) -> f1 floats while f2 expands, then Super+Left re-tiles f1 */
    Window active = None;
    send_cm(dpy, root, f1, a_active, 2, 0, 0);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == f1);

    send_key_on_root(dpy, root, Mod4Mask, XK_Down, 20100UL);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f2, &wa2) &&
               wa2.x == 0 && wa2.y == 0 && wa2.width == 1280 && wa2.height == 720);
    send_key_on_root(dpy, root, Mod4Mask, XK_Left, 20150UL);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720 &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 720);

    /* 4. Switching back to new_window_behavior = float leaves all windows at their exact current geometry */
    reload_behavior(dpy, root, a_reload, cfg_path, "float", 5);
    assert(get_outer_attrs(dpy, root, f1, &wa1));
    assert(get_outer_attrs(dpy, root, f2, &wa2));
    assert(wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720);
    assert(wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 720);

    /* 5. Re-enter tile mode via live reload, add f3 (BSP split), destroy f3 -> f2 expands back */
    reload_behavior(dpy, root, a_reload, cfg_path, "tile", 6);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720 &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 720);

    Window f3 = XCreateSimpleWindow(dpy, root, 90, 90, 200, 150, 0, 0, 0);
    XMapWindow(dpy, f3);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f2, &wa2) && get_outer_attrs(dpy, root, f3, &wa3) &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 360 &&
               wa3.x == 640 && wa3.y == 360 && wa3.width == 640 && wa3.height == 360);

    XDestroyWindow(dpy, f3);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f2, &wa2) &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 640 && wa2.height == 720);

    /* 5a. Super+Right (tile_right) on a 3rd window places it strictly on the right edge */
    Window f4 = XCreateSimpleWindow(dpy, root, 90, 90, 200, 150, 0, 0, 0);
    XMapWindow(dpy, f4);
    XSync(dpy, False);
    XWindowAttributes wa4;
    WAIT_UNTIL(get_outer_attrs(dpy, root, f4, &wa4) && wa4.height == 360);
    send_cm(dpy, root, f4, a_active, 2, 0, 0);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == f4);
    send_key_on_root(dpy, root, Mod4Mask, XK_Right, 20350UL);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               get_outer_attrs(dpy, root, f4, &wa4) &&
               wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720 &&
               wa2.x == 640 && wa2.y == 0 && wa2.width == 320 && wa2.height == 720 &&
               wa4.x == 960 && wa4.y == 0 && wa4.width == 320 && wa4.height == 720);
    assert(wa4.x >= wa2.x);
    XDestroyWindow(dpy, f4);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.width == 640 && wa2.x == 640 && wa2.width == 640);

    /* 5b. Super+Left/Super+Right on maximized or fullscreen window must not disturb tiled siblings */
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom a_max_v = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    Atom a_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
    Window f_ov = XCreateSimpleWindow(dpy, root, 100, 100, 300, 200, 0, 0, 0);
    XMapWindow(dpy, f_ov);
    XSync(dpy, False);
    XWindowAttributes wa_ov;
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == f_ov);
    send_cm(dpy, root, f_ov, a_state, 1 /* ADD */, (long)a_max_h, (long)a_max_v);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f_ov, &wa_ov) &&
               wa_ov.x == 0 && wa_ov.y == 0 && wa_ov.width == 1280 && wa_ov.height == 720);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.width == 640 && wa2.x == 640 && wa2.width == 640);
    send_key_on_root(dpy, root, Mod4Mask, XK_Left, 20360UL);
    send_key_on_root(dpy, root, Mod4Mask, XK_Right, 20370UL);
    usleep(80000);
    XSync(dpy, False);
    assert(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
           get_outer_attrs(dpy, root, f_ov, &wa_ov));
    assert(wa1.x == 0 && wa1.width == 640 && wa2.x == 640 && wa2.width == 640);
    assert(wa_ov.x == 0 && wa_ov.y == 0 && wa_ov.width == 1280 && wa_ov.height == 720);

    send_cm(dpy, root, f_ov, a_state, 0 /* REMOVE */, (long)a_max_h, (long)a_max_v);
    send_cm(dpy, root, f_ov, a_state, 1 /* ADD */, (long)a_fs, 0);
    int _ovl = 0, _ovr = 0, _ovt = 1, _ovb = 0;
    WAIT_UNTIL(get_frame_extents_all(dpy, f_ov, a_fe, &_ovl, &_ovr, &_ovt, &_ovb) && _ovt == 0 &&
               get_outer_attrs(dpy, root, f_ov, &wa_ov) &&
               wa_ov.x == 0 && wa_ov.y == 0 && wa_ov.width == 1280 && wa_ov.height == 720);
    send_key_on_root(dpy, root, Mod4Mask, XK_Left, 20380UL);
    send_key_on_root(dpy, root, Mod4Mask, XK_Right, 20390UL);
    usleep(80000);
    XSync(dpy, False);
    assert(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
           get_outer_attrs(dpy, root, f_ov, &wa_ov));
    assert(wa1.x == 0 && wa1.width == 640 && wa2.x == 640 && wa2.width == 640);
    assert(wa_ov.x == 0 && wa_ov.y == 0 && wa_ov.width == 1280 && wa_ov.height == 720);
    XDestroyWindow(dpy, f_ov);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && get_outer_attrs(dpy, root, f2, &wa2) &&
               wa1.x == 0 && wa1.width == 640 && wa2.x == 640 && wa2.width == 640);

    /* Exit tiling mode and verify Drag-to-Tile snap preview via real pointer warp + _NET_WM_MOVERESIZE */
    reload_behavior(dpy, root, a_reload, cfg_path, "float", 7);

    /* Move f1 back to center before drag test */
    XMoveResizeWindow(dpy, f1, 200, 100, 400, 300);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) && wa1.x == 200 && wa1.y == 100);

    /* Verify drag-to-tile snap preview using real pointer warps + _NET_WM_MOVERESIZE */
    Atom a_mr = XInternAtom(dpy, "_NET_WM_MOVERESIZE", False);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 300, 200);
    XSync(dpy, False);
    usleep(40000);
    send_cm(dpy, root, f1, a_mr, 300, 200, 8 /* _NET_WM_MOVERESIZE_MOVE */);
    usleep(60000);
    /* Dragging in float mode MUST show snap preview (opens floating, manual edge snap still works) */
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 5, 360);
    XSync(dpy, False);
    WAIT_UNTIL(has_snap_preview_visible(dpy, root) == 1);
    send_cm(dpy, root, f1, a_mr, 0, 0, 11 /* _NET_WM_MOVERESIZE_CANCEL */);
    WAIT_UNTIL(has_snap_preview_visible(dpy, root) == 0);

    /* In tile mode, dragging f1 MUST show snap preview at screen edge */
    reload_behavior(dpy, root, a_reload, cfg_path, "tile", 8);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) &&
               wa1.x == 0 && wa1.y == 0 && wa1.width == 640 && wa1.height == 720);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 300, 200);
    XSync(dpy, False);
    usleep(40000);
    send_cm(dpy, root, f1, a_mr, 300, 200, 8 /* _NET_WM_MOVERESIZE_MOVE */);
    usleep(60000);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 1275, 360);
    XSync(dpy, False);
    WAIT_UNTIL(has_snap_preview_visible(dpy, root) == 1);
    send_cm(dpy, root, f1, a_mr, 0, 0, 11 /* _NET_WM_MOVERESIZE_CANCEL */);
    WAIT_UNTIL(has_snap_preview_visible(dpy, root) == 0);

    /* Restore float mode cleanly */
    reload_behavior(dpy, root, a_reload, cfg_path, "float", 9);

    /* Verify left-edge resize keeps right edge fixed (_NET_WM_MOVERESIZE) */
    XMoveResizeWindow(dpy, f1, 300, 100, 400, 300);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) &&
               wa1.x == 300 && wa1.width == 400 + fl1 + fr1);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 305, 250);
    XSync(dpy, False);
    usleep(30000);
    send_cm(dpy, root, f1, a_mr, 305, 250, 7 /* _NET_WM_MOVERESIZE_SIZE_LEFT */);
    usleep(50000);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 205, 250);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, f1, &wa1) &&
               wa1.x == 200 && wa1.width == 500 + fl1 + fr1);
    send_cm(dpy, root, f1, a_mr, 0, 0, 11 /* _NET_WM_MOVERESIZE_CANCEL */);
    usleep(30000);

    XDestroyWindow(dpy, f2);
    XDestroyWindow(dpy, f1);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    printf("PASS: new_window_behavior=tile live reload, BSP tiling, Super+Left/Right, exit geometry preservation, true free-floating placement, and left resize verified\n");
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/tiling_mode_check.c" -o "$TMP_DIR/tiling_mode_check" -lX11
"$TMP_DIR/tiling_mode_check"

# 4z. Verify _NET_WM_SYNC_REQUEST handshake and stalled-counter resize timeout fallback
cat > "$TMP_DIR/sync_request_check.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/extensions/sync.h>

static unsigned long long mono_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0ULL;
    return (unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)(ts.tv_nsec / 1000000L);
}

static int prop_has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type;
    int fmt;
    unsigned long n, after;
    unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 128, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *atoms = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (atoms[i] == target) { found = 1; break; }
            }
        }
        XFree(data);
    }
    return found;
}

static void send_cm(Display *dpy, Window root, Window w, Atom type, long l0, long l1, long l2) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.window = w;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = l0;
    ev.xclient.data.l[1] = l1;
    ev.xclient.data.l[2] = l2;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
}

static int poll_sync_req(Display *dpy, Window target, Atom a_wm_protocols, Atom a_sync_req,
                         int max_tries, unsigned int *out_lo, unsigned int *out_hi) {
    for (int t = 0; t < max_tries; t++) {
        while (XPending(dpy) > 0) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == ClientMessage &&
                ev.xclient.window == target &&
                ev.xclient.message_type == a_wm_protocols &&
                (Atom)ev.xclient.data.l[0] == a_sync_req) {
                if (out_lo) *out_lo = (unsigned int)(ev.xclient.data.l[2] & 0xFFFFFFFFL);
                if (out_hi) *out_hi = (unsigned int)(ev.xclient.data.l[3] & 0xFFFFFFFFL);
                return 1;
            }
        }
        usleep(10000);
        XSync(dpy, False);
    }
    return 0;
}

static int get_outer_attrs(Display *dpy, Window root, Window w, XWindowAttributes *out_wa) {
    Window rr = None, pr = None, *ch = NULL;
    unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return 0;
    if (ch) { XFree(ch); ch = NULL; }
    Window target = w;
    if (pr != None && pr != root) {
        Window rr2 = None, gp = None;
        if (XQueryTree(dpy, pr, &rr2, &gp, &ch, &nc)) {
            if (ch) XFree(ch);
            if (gp != None && gp != root) target = gp;
        }
    }
    return XGetWindowAttributes(dpy, target, out_wa);
}

#define WAIT_UNTIL(cond) do { \
    int _tries = 0; \
    while (!(cond) && _tries < 100) { usleep(20000); XSync(dpy, False); _tries++; } \
    assert(cond); \
} while (0)

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    int sync_ev = 0, sync_err = 0, major = 0, minor = 0;
    assert(XSyncQueryExtension(dpy, &sync_ev, &sync_err));
    assert(XSyncInitialize(dpy, &major, &minor));

    Atom a_supported = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_wm_protocols = XInternAtom(dpy, "WM_PROTOCOLS", False);
    Atom a_sync_req = XInternAtom(dpy, "_NET_WM_SYNC_REQUEST", False);
    Atom a_sync_ctr = XInternAtom(dpy, "_NET_WM_SYNC_REQUEST_COUNTER", False);
    Atom a_mr = XInternAtom(dpy, "_NET_WM_MOVERESIZE", False);

    assert(prop_has_atom(dpy, root, a_supported, a_sync_req));
    assert(prop_has_atom(dpy, root, a_supported, a_sync_ctr));

    Window sw = XCreateSimpleWindow(dpy, root, 100, 100, 300, 200, 0, 0, 0);
    XSyncValue init_val;
    XSyncIntToValue(&init_val, 0);
    XSyncCounter counter = XSyncCreateCounter(dpy, init_val);
    assert(counter != None);
    unsigned long ctr_prop = (unsigned long)counter;
    XChangeProperty(dpy, sw, a_sync_ctr, XA_CARDINAL, 32, PropModeReplace,
                    (unsigned char *)&ctr_prop, 1);
    XSetWMProtocols(dpy, sw, &a_sync_req, 1);
    XMapWindow(dpy, sw);
    XSync(dpy, False);

    XWindowAttributes wa, wa_out;
    WAIT_UNTIL(XGetWindowAttributes(dpy, sw, &wa) && wa.map_state == IsViewable);
    XMoveResizeWindow(dpy, sw, 100, 100, 300, 200);
    XSync(dpy, False);
    WAIT_UNTIL(get_outer_attrs(dpy, root, sw, &wa_out) && wa_out.x == 100 && wa_out.y == 100 &&
               XGetWindowAttributes(dpy, sw, &wa) && wa.width == 300 && wa.height == 200);

    /* Start bottom-right resize drag at (400, 300) */
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 400, 300);
    XSync(dpy, False);
    usleep(40000);
    send_cm(dpy, root, sw, a_mr, 400, 300, 4 /* _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT */);
    usleep(40000);

    /* 1. First resize motion triggers _NET_WM_SYNC_REQUEST (hi=0, lo=1) */
    unsigned long long t_req1 = mono_ms();
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 460, 340);
    XSync(dpy, False);
    unsigned int lo = 0, hi = 0;
    assert(poll_sync_req(dpy, sw, a_wm_protocols, a_sync_req, 50, &lo, &hi) == 1);
    assert(hi == 0U && lo == 1U);
    WAIT_UNTIL(XGetWindowAttributes(dpy, sw, &wa) && wa.width == 360 && wa.height == 240);

    /* Acknowledge counter -> WM receives XSyncAlarmNotify and clears sync_pending */
    XSyncValue ack;
    XSyncIntsToValue(&ack, lo, (int)hi);
    XSyncSetCounter(dpy, counter, ack);
    XSync(dpy, False);
    usleep(20000);

    /* 2. Immediate next resize motion triggers request (hi=0, lo=2) before timeout */
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 520, 380);
    XSync(dpy, False);
    assert(poll_sync_req(dpy, sw, a_wm_protocols, a_sync_req, 8, &lo, &hi) == 1);
    assert(hi == 0U && lo == 2U);
    assert(mono_ms() - t_req1 < 120ULL);
    WAIT_UNTIL(XGetWindowAttributes(dpy, sw, &wa) && wa.width == 420 && wa.height == 280);

    /* 3. Stall counter (do NOT ack #2): motion before timeout must NOT emit request #3 */
    usleep(20000);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 560, 410);
    XSync(dpy, False);
    assert(poll_sync_req(dpy, sw, a_wm_protocols, a_sync_req, 3, &lo, &hi) == 0);

    /* 4. After > 120ms timeout, WM falls back cleanly, emits request #3, and completes resize */
    usleep(160000);
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 620, 460);
    XSync(dpy, False);
    assert(poll_sync_req(dpy, sw, a_wm_protocols, a_sync_req, 50, &lo, &hi) == 1);
    assert(hi == 0U && lo == 3U);
    WAIT_UNTIL(XGetWindowAttributes(dpy, sw, &wa) && wa.width == 520 && wa.height == 360);

    send_cm(dpy, root, sw, a_mr, 0, 0, 11 /* _NET_WM_MOVERESIZE_CANCEL */);
    usleep(40000);
    XDestroyWindow(dpy, sw);
    XSyncDestroyCounter(dpy, counter);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    printf("PASS: _NET_WM_SYNC_REQUEST ack handshake and stalled-counter timeout fallback verified\n");
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/sync_request_check.c" -o "$TMP_DIR/sync_request_check" -lX11 -lXext
"$TMP_DIR/sync_request_check"

# 13. Verify live UNIX domain socket IPC and `bin/muzu msg` CLI under ASan+UBSan
if [ ! -S "$WM1_SOCK" ]; then
    echo "FAIL: Expected live IPC socket at $WM1_SOCK"
    exit 1
fi
cat > "$TMP_DIR/ipc_win_holder.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <X11/Xlib.h>

static volatile sig_atomic_t g_stop = 0;
static void on_term(int sig) { (void)sig; g_stop = 1; }

int main(void) {
    signal(SIGTERM, on_term);
    signal(SIGINT, on_term);
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);
    Window w1 = XCreateSimpleWindow(dpy, root, 40, 40, 320, 220, 0, 0, 0);
    XMapWindow(dpy, w1);
    XSync(dpy, False);
    usleep(80000);
    Window w2 = XCreateSimpleWindow(dpy, root, 420, 40, 320, 220, 0, 0, 0);
    XMapWindow(dpy, w2);
    XSync(dpy, False);
    printf("0x%lx 0x%lx\n", (unsigned long)w1, (unsigned long)w2);
    fflush(stdout);
    while (!g_stop) {
        usleep(20000);
    }
    XDestroyWindow(dpy, w2);
    XDestroyWindow(dpy, w1);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/ipc_win_holder.c" -o "$TMP_DIR/ipc_win_holder" -lX11
rm -f "$TMP_DIR/ipc_wins.txt"
"$TMP_DIR/ipc_win_holder" >"$TMP_DIR/ipc_wins.txt" &
IPC_HOLDER_PID=$!
for _ in $(seq 1 50); do
    if [ -s "$TMP_DIR/ipc_wins.txt" ]; then break; fi
    sleep 0.02
done
read -r IPC_WIN_A IPC_WIN_B < "$TMP_DIR/ipc_wins.txt"
[ -n "${IPC_WIN_A:-}" ] && [ -n "${IPC_WIN_B:-}" ] || { echo "FAIL: ipc_win_holder failed to map windows"; exit 1; }

python3 - "$WM1_SOCK" "$MUZUWM_VERSION" "$IPC_WIN_A" "$IPC_WIN_B" "$REPO_ROOT/bin/muzu" << 'PYEOF'
import json
import os
import socket
import subprocess
import sys
import time

sock_path, expected_version, win_a, win_b, muzu_bin = sys.argv[1:6]


def ipc(req):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(2.0)
        s.connect(sock_path)
        s.sendall((req + "\n").encode("utf-8"))
        chunks = []
        while True:
            data = s.recv(4096)
            if not data:
                break
            chunks.append(data)
            if b"\n" in data:
                break
        line = b"".join(chunks).split(b"\n", 1)[0].decode("utf-8")
        return json.loads(line)


def wait_until(pred, desc, timeout=2.0):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if pred():
            return
        time.sleep(0.02)
    raise AssertionError(f"Timed out waiting for: {desc}")


# 1. version -> ok: true, matches VERSION
ver = ipc("version")
assert ver.get("ok") is True and ver.get("version") == expected_version, ver

# Also exercise bin/muzu msg against the live socket
cli_ver = subprocess.run(
    [sys.executable, muzu_bin, "msg", "--socket", sock_path, "version"],
    capture_output=True, text=True, timeout=5, check=True,
)
assert json.loads(cli_ver.stdout.strip()) == ver, cli_ver.stdout

# 2. state -> ok: true, contains required fields
st = ipc("state")
assert st.get("ok") is True, st
for key in ("workspace", "num_workspaces", "monitor_count", "client_count"):
    assert isinstance(st.get(key), int), (key, st)

# 3. workspaces, monitors, clients -> ok: true with valid JSON arrays
ws = ipc("workspaces")
assert ws.get("ok") is True and isinstance(ws.get("workspaces"), list) and len(ws["workspaces"]) == st["num_workspaces"], ws
mons = ipc("monitors")
assert mons.get("ok") is True and isinstance(mons.get("monitors"), list) and len(mons["monitors"]) == st["monitor_count"], mons
clis = ipc("clients")
assert clis.get("ok") is True and isinstance(clis.get("clients"), list), clis

# 4. cmd workspace_2 -> ok: true, state updates to workspace index 1 (number 2); switch back to workspace_1
r_ws2 = ipc("cmd workspace_2")
assert r_ws2.get("ok") is True, r_ws2
st2 = ipc("state")
assert st2.get("workspace") == 1, st2
ws2 = ipc("workspaces")
assert any(w.get("number") == 2 and w.get("active") is True for w in ws2["workspaces"]), ws2

# 8. cmd close when no window focused (empty workspace 2) -> ok: false, error mentions no_focused_client
assert st2.get("focused_window") is None, st2
r_close = ipc("cmd close")
assert r_close.get("ok") is False and "no_focused_client" in r_close.get("error", ""), r_close

# Switch back to workspace_1
r_ws1 = ipc("cmd workspace_1")
assert r_ws1.get("ok") is True, r_ws1
assert ipc("state").get("workspace") == 0

# 5. cmd workspace_10 -> ok: false, error mentions workspace_out_of_range
r_ws10 = ipc("cmd workspace_10")
assert r_ws10.get("ok") is False and "workspace_out_of_range" in r_ws10.get("error", ""), r_ws10

# 6. cmd exec id -> ok: false
r_exec = ipc("cmd exec id")
assert r_exec.get("ok") is False and r_exec.get("error") == "action_not_allowed", r_exec

# 7. cmd alttab_next -> ok: false
r_alt = ipc("cmd alttab_next")
assert r_alt.get("ok") is False and r_alt.get("error") == "action_not_allowed", r_alt

# 9. focus <win_id> activates mapped client win_a, and cmd maximize / reload return ok: true
wait_until(
    lambda: {c.get("window") for c in ipc("clients")["clients"]} >= {win_a, win_b},
    f"clients {win_a}, {win_b} to be mapped",
)
r_focus = ipc(f"focus {win_a}")
assert r_focus.get("ok") is True and r_focus.get("window") == win_a, r_focus
wait_until(lambda: ipc("state").get("focused_window") == win_a, f"focused_window == {win_a}")

r_max = ipc("cmd maximize")
assert r_max.get("ok") is True, r_max
wait_until(
    lambda: any(c.get("window") == win_a and c.get("maximized") is True for c in ipc("clients")["clients"]),
    f"{win_a} maximized",
)

r_reload = ipc("reload")
assert r_reload.get("ok") is True and r_reload.get("reloading") is True, r_reload

# Verify bin/muzu msg --json state returns ok: true
cli_st = subprocess.run(
    [sys.executable, muzu_bin, "msg", "--socket", sock_path, "--json", "state"],
    capture_output=True, text=True, timeout=5, check=True,
)
assert json.loads(cli_st.stdout.strip()).get("ok") is True, cli_st.stdout

print("PASS: Check 13 live IPC socket and muzu msg CLI verified under ASan+UBSan")
PYEOF

kill -TERM "$IPC_HOLDER_PID"
wait "$IPC_HOLDER_PID" || true
IPC_HOLDER_PID=""

# Check 14: Live EWMH protocol pack (_NET_DESKTOP_NAMES/VIEWPORT, _NET_REQUEST_FRAME_EXTENTS,
# _NET_MOVERESIZE_WINDOW, _NET_WM_STATE_MODAL focus redirect & stacking, _NET_WM_USER_TIME=0)
cat > "$TMP_DIR/ewmh_pack_test.c" << 'EWMH_EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static int has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type; int fmt; unsigned long n, after; unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 128, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *a = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) if (a[i] == target) { found = 1; break; }
        }
        XFree(data);
    }
    return found;
}

static Window get_active(Display *dpy, Window root, Atom a_active) {
    Atom type; int fmt; unsigned long n, after; unsigned char *data = NULL;
    Window res = None;
    if (XGetWindowProperty(dpy, root, a_active, 0, 1, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_WINDOW && fmt == 32 && n >= 1) res = ((Window *)data)[0];
        XFree(data);
    }
    return res;
}

static void send_cm(Display *dpy, Window root, Window w, Atom type, long l0, long l1, long l2, long l3, long l4) {
    XEvent ev; memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.display = dpy;
    ev.xclient.window = w;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = l0;
    ev.xclient.data.l[1] = l1;
    ev.xclient.data.l[2] = l2;
    ev.xclient.data.l[3] = l3;
    ev.xclient.data.l[4] = l4;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XFlush(dpy);
}

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);

    Atom a_sup = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_ut = XInternAtom(dpy, "_NET_WM_USER_TIME", False);
    Atom a_utw = XInternAtom(dpy, "_NET_WM_USER_TIME_WINDOW", False);
    Atom a_modal = XInternAtom(dpy, "_NET_WM_STATE_MODAL", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_dvp = XInternAtom(dpy, "_NET_DESKTOP_VIEWPORT", False);
    Atom a_dnames = XInternAtom(dpy, "_NET_DESKTOP_NAMES", False);
    Atom a_rfe = XInternAtom(dpy, "_NET_REQUEST_FRAME_EXTENTS", False);
    Atom a_fe = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Atom a_mrw = XInternAtom(dpy, "_NET_MOVERESIZE_WINDOW", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom a_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    Atom a_num = XInternAtom(dpy, "_NET_NUMBER_OF_DESKTOPS", False);
    Atom a_utf8 = XInternAtom(dpy, "UTF8_STRING", False);

    assert(has_atom(dpy, root, a_sup, a_ut));
    assert(has_atom(dpy, root, a_sup, a_utw));
    assert(has_atom(dpy, root, a_sup, a_modal));
    assert(has_atom(dpy, root, a_sup, a_dvp));
    assert(has_atom(dpy, root, a_sup, a_dnames));
    assert(has_atom(dpy, root, a_sup, a_rfe));
    assert(has_atom(dpy, root, a_sup, a_mrw));

    /* _NET_DESKTOP_VIEWPORT & _NET_DESKTOP_NAMES */
    Atom type; int fmt; unsigned long n, after; unsigned char *data = NULL;
    assert(XGetWindowProperty(dpy, root, a_num, 0, 1, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data);
    unsigned long num_ws = ((unsigned long *)data)[0];
    XFree(data); data = NULL;
    assert(num_ws >= 1);
    assert(XGetWindowProperty(dpy, root, a_dvp, 0, 64, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data);
    assert(type == XA_CARDINAL && fmt == 32 && n == num_ws * 2);
    XFree(data); data = NULL;
    assert(XGetWindowProperty(dpy, root, a_dnames, 0, 64, False, a_utf8, &type, &fmt, &n, &after, &data) == Success && data);
    assert(type == a_utf8 && fmt == 8 && n >= num_ws * 2);
    assert(data[0] == '1' && data[1] == '\0');
    XFree(data); data = NULL;

    /* _NET_REQUEST_FRAME_EXTENTS on an unmapped window */
    Window probe = XCreateSimpleWindow(dpy, root, 0, 0, 200, 150, 0, 0, 0);
    XSync(dpy, False);
    send_cm(dpy, root, probe, a_rfe, 0, 0, 0, 0, 0);
    int got_fe = 0;
    for (int i = 0; i < 40; i++) {
        usleep(25000);
        if (XGetWindowProperty(dpy, probe, a_fe, 0, 4, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
            if (type == XA_CARDINAL && fmt == 32 && n == 4) got_fe = 1;
            XFree(data); data = NULL;
            if (got_fe) break;
        }
    }
    assert(got_fe == 1);
    XDestroyWindow(dpy, probe);

    /* _NET_MOVERESIZE_WINDOW */
    Window parent = XCreateSimpleWindow(dpy, root, 50, 50, 400, 300, 0, 0, 0);
    XMapWindow(dpy, parent);
    XSync(dpy, False);
    usleep(120000);
    send_cm(dpy, root, parent, a_mrw,
            NorthWestGravity | (1L << 8) | (1L << 9) | (1L << 10) | (1L << 11),
            120, 140, 500, 350);
    int moved_ok = 0;
    for (int i = 0; i < 40; i++) {
        usleep(25000);
        XWindowAttributes wa;
        if (XGetWindowAttributes(dpy, parent, &wa) && wa.width >= 500 && wa.height >= 350) {
            Window child_ret = None; int rx = 0, ry = 0;
            XTranslateCoordinates(dpy, parent, root, 0, 0, &rx, &ry, &child_ret);
            if (rx >= 120 && ry >= 140) { moved_ok = 1; break; }
        }
    }
    assert(moved_ok == 1);

    /* _NET_WM_USER_TIME = 0 prevents focus stealing on map */
    Window bg = XCreateSimpleWindow(dpy, root, 80, 80, 300, 200, 0, 0, 0);
    unsigned long zero_time = 0;
    XChangeProperty(dpy, bg, a_ut, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&zero_time, 1);
    XMapWindow(dpy, bg);
    XSync(dpy, False);
    usleep(150000);
    assert(get_active(dpy, root, a_active) == parent);
    XDestroyWindow(dpy, bg);
    XSync(dpy, False);
    usleep(80000);

    /* _NET_WM_STATE_MODAL redirects focus from parent to modal child & stacks child above parent */
    Window modal = XCreateSimpleWindow(dpy, root, 100, 100, 260, 180, 0, 0, 0);
    XSetTransientForHint(dpy, modal, parent);
    XChangeProperty(dpy, modal, a_state, XA_ATOM, 32, PropModeReplace, (unsigned char *)&a_modal, 1);
    XMapWindow(dpy, modal);
    XSync(dpy, False);
    usleep(150000);
    assert(get_active(dpy, root, a_active) == modal);
    send_cm(dpy, root, parent, a_active, 2, 0, 0, 0, 0);
    XSync(dpy, False);
    usleep(120000);
    assert(get_active(dpy, root, a_active) == modal);

    /* Check stacking order: modal above parent */
    int p_idx = -1, m_idx = -1;
    if (XGetWindowProperty(dpy, root, a_stack, 0, 64, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        Window *ws = (Window *)data;
        for (unsigned long i = 0; i < n; i++) {
            if (ws[i] == parent) p_idx = (int)i;
            if (ws[i] == modal) m_idx = (int)i;
        }
        XFree(data);
    }
    assert(p_idx >= 0 && m_idx > p_idx);

    XDestroyWindow(dpy, modal);
    XDestroyWindow(dpy, parent);
    XCloseDisplay(dpy);
    printf("PASS: Check 14 EWMH pack (USER_TIME, MODAL, DESKTOP_NAMES/VIEWPORT, REQUEST_FRAME_EXTENTS, MOVERESIZE_WINDOW)\n");
    return 0;
}
EWMH_EOF
gcc -Wall -Wextra -Werror -std=c11 "$TMP_DIR/ewmh_pack_test.c" -o "$TMP_DIR/ewmh_pack_test" -lX11
"$TMP_DIR/ewmh_pack_test"

# 4b. Check 15: Parity Pack (WM_S0, BYPASS_COMPOSITOR, SHADED, FULLSCREEN_MONITORS, RESTACK, SHOWING_DESKTOP, COLORMAP, PING, XI2/SM IPC)
cat > "$TMP_DIR/parity_pack_test.c" << 'PARITY_EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static void send_cm(Display *dpy, Window root, Window win, Atom type,
                    long d0, long d1, long d2, long d3, long d4) {
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.xclient.window = win;
    ev.xclient.message_type = type;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = d0;
    ev.xclient.data.l[1] = d1;
    ev.xclient.data.l[2] = d2;
    ev.xclient.data.l[3] = d3;
    ev.xclient.data.l[4] = d4;
    XSendEvent(dpy, root, False, SubstructureNotifyMask | SubstructureRedirectMask, &ev);
    XFlush(dpy);
}

static int prop_has_atom(Display *dpy, Window win, Atom prop, Atom needle) {
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, 256, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_ATOM && fmt == 32) {
            Atom *as = (Atom *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (as[i] == needle) { found = 1; break; }
            }
        }
        XFree(data);
    }
    return found;
}

static int prop_has_window(Display *dpy, Window win, Atom prop, Window needle) {
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, 256, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_WINDOW && fmt == 32) {
            Window *ws = (Window *)data;
            for (unsigned long i = 0; i < n; i++) {
                if (ws[i] == needle) { found = 1; break; }
            }
        }
        XFree(data);
    }
    return found;
}

static unsigned long get_card(Display *dpy, Window win, Atom prop, int *ok) {
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = NULL;
    *ok = 0;
    unsigned long v = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, 1, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data) {
        if (type == XA_CARDINAL && fmt == 32 && n >= 1) {
            v = (unsigned long)((const long *)data)[0];
            *ok = 1;
        }
        XFree(data);
    }
    return v;
}

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);

    Atom a_wm_s0 = XInternAtom(dpy, "WM_S0", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
    Atom a_shaded = XInternAtom(dpy, "_NET_WM_STATE_SHADED", False);
    Atom a_action_shade = XInternAtom(dpy, "_NET_WM_ACTION_SHADE", False);
    Atom a_supported = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_allowed = XInternAtom(dpy, "_NET_WM_ALLOWED_ACTIONS", False);
    Atom a_client_list = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    Atom a_show = XInternAtom(dpy, "_NET_SHOWING_DESKTOP", False);
    Atom a_restack = XInternAtom(dpy, "_NET_RESTACK_WINDOW", False);
    Atom a_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    Atom a_bypass = XInternAtom(dpy, "_NET_WM_BYPASS_COMPOSITOR", False);
    Atom a_fm = XInternAtom(dpy, "_NET_WM_FULLSCREEN_MONITORS", False);
    Atom a_cmap = XInternAtom(dpy, "WM_COLORMAP_WINDOWS", False);
    Atom a_cur_ws = XInternAtom(dpy, "_NET_CURRENT_DESKTOP", False);
    Atom a_ping = XInternAtom(dpy, "_NET_WM_PING", False);

    /* WM_S0 owner exists */
    assert(XGetSelectionOwner(dpy, a_wm_s0) != None);

    /* Frameless floating window for BYPASS_COMPOSITOR, FULLSCREEN_MONITORS, WM_COLORMAP_WINDOWS */
    Window w1 = XCreateSimpleWindow(dpy, root, 60, 60, 320, 220, 0, 0, 0);
    unsigned long bc = 1;
    XChangeProperty(dpy, w1, a_bypass, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&bc, 1);
    XSetWMProtocols(dpy, w1, &a_ping, 1);
    Window sub = XCreateSimpleWindow(dpy, w1, 0, 0, 10, 10, 0, 0, 0);
    XChangeProperty(dpy, w1, a_cmap, XA_WINDOW, 32, PropModeReplace, (unsigned char *)&sub, 1);
    XMapWindow(dpy, w1);
    XSync(dpy, False);
    usleep(120000);

    /* Verify w1 is reparented into SSD frame (plate -> frame -> root) and shade roundtrip works */
    Window qroot = None, qparent = None, *children = NULL;
    unsigned int nchild = 0;
    assert(XQueryTree(dpy, w1, &qroot, &qparent, &children, &nchild) && qparent != root);
    if (children) { XFree(children); children = NULL; }
    Window qgrand = None;
    assert(XQueryTree(dpy, qparent, &qroot, &qgrand, &children, &nchild) && qgrand != root);
    if (children) { XFree(children); children = NULL; }
    int ok = 0;
    assert(get_card(dpy, w1, a_bypass, &ok) == 1 && ok == 1);
    assert(prop_has_atom(dpy, root, a_supported, a_shaded) == 1);
    assert(prop_has_atom(dpy, root, a_supported, a_action_shade) == 1);
    assert(prop_has_atom(dpy, w1, a_allowed, a_action_shade) == 1);
    XWindowAttributes attr_before, attr_shaded, attr_after;
    assert(XGetWindowAttributes(dpy, qgrand, &attr_before) != 0);
    assert(attr_before.height > 100);
    send_cm(dpy, root, w1, a_state, 1, (long)a_shaded, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (prop_has_atom(dpy, w1, a_state, a_shaded)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w1, a_state, a_shaded) == 1);
    assert(XGetWindowAttributes(dpy, qgrand, &attr_shaded) != 0);
    assert(attr_shaded.height > 0 && attr_shaded.height < attr_before.height);
    assert(attr_shaded.height <= 64);
    assert(prop_has_window(dpy, root, a_client_list, w1) == 1);
    send_cm(dpy, root, w1, a_state, 0, (long)a_shaded, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (!prop_has_atom(dpy, w1, a_state, a_shaded)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w1, a_state, a_shaded) == 0);
    assert(XGetWindowAttributes(dpy, qgrand, &attr_after) != 0);
    assert(attr_after.height == attr_before.height);
    assert(prop_has_window(dpy, root, a_client_list, w1) == 1);

    /* Shade blocks _NET_WM_MOVERESIZE resize, and maximize unshades cleanly */
    Atom a_moveresize = XInternAtom(dpy, "_NET_WM_MOVERESIZE", False);
    Atom a_maxv = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    Atom a_maxh = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    send_cm(dpy, root, w1, a_state, 1, (long)a_shaded, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (prop_has_atom(dpy, w1, a_state, a_shaded)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w1, a_state, a_shaded) == 1);
    XWindowAttributes attr_mr;
    assert(XGetWindowAttributes(dpy, qgrand, &attr_mr) != 0);
    int shaded_h = attr_mr.height;
    assert(shaded_h > 0 && shaded_h <= 64);
    send_cm(dpy, root, w1, a_moveresize, 100, 100, 4 /* SIZE_BOTTOMRIGHT */, 1, 1);
    usleep(80000);
    assert(XGetWindowAttributes(dpy, qgrand, &attr_mr) != 0);
    assert(attr_mr.height == shaded_h);
    send_cm(dpy, root, w1, a_state, 1, (long)a_maxv, (long)a_maxh, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (!prop_has_atom(dpy, w1, a_state, a_shaded) &&
            prop_has_atom(dpy, w1, a_state, a_maxv)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w1, a_state, a_shaded) == 0);
    assert(prop_has_atom(dpy, w1, a_state, a_maxv) == 1);
    assert(XGetWindowAttributes(dpy, qgrand, &attr_after) != 0);
    assert(attr_after.height > attr_before.height);
    send_cm(dpy, root, w1, a_state, 0, (long)a_maxv, (long)a_maxh, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (!prop_has_atom(dpy, w1, a_state, a_maxv)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w1, a_state, a_maxv) == 0);
    assert(XGetWindowAttributes(dpy, qgrand, &attr_after) != 0);
    assert(attr_after.height == attr_before.height);

    /* _NET_WM_FULLSCREEN_MONITORS accepts valid [0,0,0,0] and ignores invalid [9,9,9,9] */
    send_cm(dpy, root, w1, a_fm, 0, 0, 0, 0, 0);
    usleep(100000);
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = NULL;
    assert(XGetWindowProperty(dpy, w1, a_fm, 0, 4, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data);
    assert(n == 4 && ((const long *)data)[0] == 0);
    XFree(data); data = NULL;
    send_cm(dpy, root, w1, a_fm, 9, 9, 9, 9, 0);
    usleep(100000);
    assert(XGetWindowProperty(dpy, w1, a_fm, 0, 4, False, XA_CARDINAL, &type, &fmt, &n, &after, &data) == Success && data);
    assert(n == 4 && ((const long *)data)[0] == 0);
    XFree(data); data = NULL;

    /* _NET_RESTACK_WINDOW respects ABOVE layer */
    Window w2 = XCreateSimpleWindow(dpy, root, 120, 120, 260, 180, 0, 0, 0);
    XMapWindow(dpy, w2);
    XSync(dpy, False);
    usleep(150000);
    send_cm(dpy, root, w2, a_state, 1, (long)a_above, 0, 0, 0);
    usleep(100000);
    send_cm(dpy, root, w1, a_restack, 2, (long)w2, Above, 0, 0);
    usleep(120000);
    int i1 = -1, i2 = -1;
    if (XGetWindowProperty(dpy, root, a_stack, 0, 64, False, XA_WINDOW, &type, &fmt, &n, &after, &data) == Success && data) {
        Window *ws = (Window *)data;
        for (unsigned long i = 0; i < n; i++) {
            if (ws[i] == w1) i1 = (int)i;
            if (ws[i] == w2) i2 = (int)i;
        }
        XFree(data);
    }
    assert(i1 >= 0 && i2 >= 0 && i2 > i1);

    /* _NET_SHOWING_DESKTOP hides w1, preserves pre-minimized w2, and survives workspace switch */
    send_cm(dpy, root, w2, a_state, 1, (long)a_hidden, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (prop_has_atom(dpy, w2, a_state, a_hidden)) break;
        usleep(25000);
    }
    assert(prop_has_atom(dpy, w2, a_state, a_hidden) == 1);
    send_cm(dpy, root, root, a_show, 1, 0, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (get_card(dpy, root, a_show, &ok) == 1 && ok == 1) break;
        usleep(25000);
    }
    assert(get_card(dpy, root, a_show, &ok) == 1 && ok == 1);
    assert(prop_has_atom(dpy, w1, a_state, a_hidden) == 1);
    send_cm(dpy, root, root, a_cur_ws, 1, 0, 0, 0, 0);
    usleep(100000);
    send_cm(dpy, root, root, a_cur_ws, 0, 0, 0, 0, 0);
    usleep(100000);
    assert(prop_has_atom(dpy, w1, a_state, a_hidden) == 1);
    send_cm(dpy, root, root, a_show, 0, 0, 0, 0, 0);
    for (int i = 0; i < 40; i++) {
        if (get_card(dpy, root, a_show, &ok) == 0 && ok == 1) break;
        usleep(25000);
    }
    assert(get_card(dpy, root, a_show, &ok) == 0 && ok == 1);
    assert(prop_has_atom(dpy, w1, a_state, a_hidden) == 0);
    assert(prop_has_atom(dpy, w2, a_state, a_hidden) == 1);

    XDestroyWindow(dpy, w2);
    XDestroyWindow(dpy, w1);
    XCloseDisplay(dpy);
    printf("PASS: Check 15a parity core (WM_S0, BYPASS_COMPOSITOR, SHADED, FULLSCREEN_MONITORS, RESTACK, SHOWING_DESKTOP, COLORMAP)\n");
    return 0;
}
PARITY_EOF
gcc -Wall -Wextra -Werror -std=c11 "$TMP_DIR/parity_pack_test.c" -o "$TMP_DIR/parity_pack_test" -lX11
"$TMP_DIR/parity_pack_test"

# Check 15b: IPC state exposes xi2 & sm_client_id
STATE_JSON="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json state)"
python3 -c '
import json, sys
d = json.loads(sys.argv[1])
assert d["ok"] is True
assert "sm_client_id" in d
assert "xi2" in d and isinstance(d["xi2"]["enabled"], bool)
print("PASS: Check 15b IPC state exposes xi2 and sm_client_id")
' "$STATE_JSON"

# Check 15c: _NET_WM_PING hung detection via silent client
cat > "$TMP_DIR/silent_ping.c" << 'PING_EOF'
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <X11/Xlib.h>
int main(void) {
    Display *d = XOpenDisplay(NULL);
    if (!d) return 1;
    Window w = XCreateSimpleWindow(d, DefaultRootWindow(d), 40, 40, 200, 150, 0, 0, 0);
    Atom a_ping = XInternAtom(d, "_NET_WM_PING", False);
    XSetWMProtocols(d, w, &a_ping, 1);
    XMapWindow(d, w);
    XFlush(d);
    printf("0x%lx\n", (unsigned long)w);
    fflush(stdout);
    sleep(8);
    XCloseDisplay(d);
    return 0;
}
PING_EOF
gcc -Wall -Wextra -std=c11 "$TMP_DIR/silent_ping.c" -o "$TMP_DIR/silent_ping" -lX11
"$TMP_DIR/silent_ping" > "$TMP_DIR/ping_win" &
PING_PID=$!
sleep 0.4
PING_WIN="$(cat "$TMP_DIR/ping_win")"
python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json ping "$PING_WIN" | grep -q '"ok":true'
sleep 3.3
CLIENTS_JSON="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json clients)"
python3 -c '
import json, sys
d = json.loads(sys.argv[1])
win = sys.argv[2].lower()
hits = [c for c in d["clients"] if c["window"].lower() == win]
assert hits and hits[0]["hung"] is True, f"expected hung=True for {win}, got {hits}"
print("PASS: Check 15c _NET_WM_PING timeout marks unresponsive client hung=true")
' "$CLIENTS_JSON" "$PING_WIN"
kill "$PING_PID" 2>/dev/null || true
wait "$PING_PID" 2>/dev/null || true

# Check 15d: Second WM without --replace must fail; with --replace transfers ownership cleanly
set +e
MUZUWM_SOCKET="$TMP_DIR/wm2_conflict.sock" "$TMP_DIR/muzuwm" > "$TMP_DIR/wm2_c.out" 2> "$TMP_DIR/wm2_c.err"
CONFLICT_RC=$?
set -e
if [ "$CONFLICT_RC" -eq 0 ]; then
    echo "FAIL: second WM started without --replace"
    exit 1
fi
echo "PASS: Check 15d second WM without --replace rejected (rc=$CONFLICT_RC)"

MUZUWM_SOCKET="$TMP_DIR/wm2.sock" "$TMP_DIR/muzuwm" --replace > "$TMP_DIR/wm2.out" 2> "$TMP_DIR/wm2.err" &
WM2_PID=$!
DEADLINE=$(( $(date +%s%N) + 3000000000 ))
while kill -0 "$WM1_PID" 2>/dev/null; do
    if [ "$(date +%s%N)" -gt "$DEADLINE" ]; then
        echo "FAIL: WM1 did not exit on --replace"
        kill -9 "$WM2_PID" 2>/dev/null || true
        exit 1
    fi
    sleep 0.05
done
set +e
wait "$WM1_PID"
WM1_RC=$?
set -e
if [ "$WM1_RC" -ne 0 ]; then
    echo "FAIL: WM1 exited with rc=$WM1_RC on --replace"
    cat "$TMP_DIR/wm1.err"
    kill -TERM "$WM2_PID" 2>/dev/null || true
    wait "$WM2_PID" 2>/dev/null || true
    exit 1
fi
if [ -e "$WM1_SOCK" ]; then
    echo "FAIL: WM1 did not unlink IPC socket on --replace exit"
    kill -TERM "$WM2_PID" 2>/dev/null || true
    wait "$WM2_PID" 2>/dev/null || true
    exit 1
fi
if grep -qE "ERROR: AddressSanitizer|ERROR: LeakSanitizer|runtime error:" "$TMP_DIR/wm1.err"; then
    echo "FAIL: Sanitizer error detected in WM1"
    cat "$TMP_DIR/wm1.err"
    kill -TERM "$WM2_PID" 2>/dev/null || true
    wait "$WM2_PID" 2>/dev/null || true
    exit 1
fi
echo "PASS: Check 15e --replace cleanly transferred WM_S0 (WM1 rc=0, socket unlinked)"
if ! kill -0 "$WM2_PID" 2>/dev/null; then echo "=== WM2 DIED EARLY ==="; cat "$TMP_DIR/wm2.err"; cat "$TMP_DIR/wm2.out"; wait "$WM2_PID" || true; exit 1; fi
WM1_PID="$WM2_PID"
WM1_SOCK="$TMP_DIR/wm2.sock"
WM2_PID=""
for _ in $(seq 1 60); do
    [ -S "$WM1_SOCK" ] && break
    if ! kill -0 "$WM1_PID" 2>/dev/null; then
        echo "=== WM2 DIED BEFORE IPC SOCKET READY ==="
        cat "$TMP_DIR/wm2.err"
        exit 1
    fi
    sleep 0.05
done
[ -S "$WM1_SOCK" ] || { echo "FAIL: WM2 IPC socket not ready: $WM1_SOCK"; cat "$TMP_DIR/wm2.err"; exit 1; }

# Check 16: Polish & Fluid LDE IPC pack (PID/role/MWM_FUNC, window_gap, titlebar/Pango, get_tree, subscribe, restart)
cat >> "$HOME/.config/muzuwm/rules.conf" << 'RULES16_EOF'
role:PolishRole = mode=float, center=1, size=420x300
RULES16_EOF
cat > "$HOME/.config/muzuwm/settings.conf" << 'SET16_EOF'
workspace_count = 4
new_window_behavior = tile
window_gap = 12
enable_alttab = 1
enable_desktop_menu = 1
focus_follows_mouse = 1
theme_mode = light
SET16_EOF
python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" reload >/dev/null
sleep 0.25

cat > "$TMP_DIR/polish_pack_test.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static int has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 64, False, XA_ATOM, &type, &fmt, &n, &after, &data) != Success || !data)
        return 0;
    int found = 0;
    if (type == XA_ATOM && fmt == 32) {
        const Atom *atoms = (const Atom *)data;
        for (unsigned long i = 0; i < n; i++) if (atoms[i] == target) { found = 1; break; }
    }
    XFree(data);
    return found;
}

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) return 2;
    Window root = DefaultRootWindow(dpy);
    Atom a_pid = XInternAtom(dpy, "_NET_WM_PID", False);
    Atom a_role = XInternAtom(dpy, "WM_WINDOW_ROLE", False);
    Atom a_machine = XInternAtom(dpy, "WM_CLIENT_MACHINE", False);
    Atom a_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom a_utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    Atom a_icon = XInternAtom(dpy, "_NET_WM_ICON", False);
    Atom a_mwm = XInternAtom(dpy, "_MOTIF_WM_HINTS", False);
    Atom a_actions = XInternAtom(dpy, "_NET_WM_ALLOWED_ACTIONS", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_ACTION_ABOVE", False);
    Atom a_below = XInternAtom(dpy, "_NET_WM_ACTION_BELOW", False);
    Atom a_stick = XInternAtom(dpy, "_NET_WM_ACTION_STICK", False);

    Window w = XCreateSimpleWindow(dpy, root, 20, 20, 300, 200, 0, 0, 0xffffff);
    unsigned long pid = (unsigned long)getpid();
    XChangeProperty(dpy, w, a_pid, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&pid, 1);
    XChangeProperty(dpy, w, a_role, XA_STRING, 8, PropModeReplace, (const unsigned char *)"PolishRole", 10);
    XChangeProperty(dpy, w, a_machine, XA_STRING, 8, PropModeReplace, (const unsigned char *)"testhost", 8);
    const char *thai = "ทดสอบ MUZUwm";
    XChangeProperty(dpy, w, a_name, a_utf8, 8, PropModeReplace, (const unsigned char *)thai, (int)strlen(thai));
    unsigned long icon_data[2 + 4 * 4];
    icon_data[0] = 4; icon_data[1] = 4;
    for (int i = 0; i < 16; i++) icon_data[2 + i] = 0xFF3366CCUL;
    XChangeProperty(dpy, w, a_icon, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)icon_data, 18);
    /* MWM hints: flags=MWM_HINTS_FUNCTIONS(1), functions=MOVE|CLOSE (0x04|0x20), disallow MIN/MAX */
    long mwm[5] = { 1, 0x24, 0, 0, 0 };
    XChangeProperty(dpy, w, a_mwm, a_mwm, 32, PropModeReplace, (unsigned char *)mwm, 5);

    XMapWindow(dpy, w);
    XSync(dpy, False);
    usleep(250000);

    if (!has_atom(dpy, w, a_actions, a_above) ||
        !has_atom(dpy, w, a_actions, a_below) ||
        !has_atom(dpy, w, a_actions, a_stick)) {
        fprintf(stderr, "FAIL: missing ABOVE/BELOW/STICK in _NET_WM_ALLOWED_ACTIONS\n");
        return 1;
    }
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, w, &wa)) return 1;
    /* Print window id and pid for shell verification */
    printf("0x%lx %lu\n", (unsigned long)w, pid);
    fflush(stdout);
    sleep(4);
    XDestroyWindow(dpy, w);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/polish_pack_test.c" -o "$TMP_DIR/polish_pack_test" -lX11
"$TMP_DIR/polish_pack_test" > "$TMP_DIR/polish_win.txt" 2> "$TMP_DIR/polish_win.err" &
POLISH_PID=$!
for _ in $(seq 1 30); do
    if [ -s "$TMP_DIR/polish_win.txt" ]; then break; fi
    sleep 0.05
done
[ -s "$TMP_DIR/polish_win.txt" ] || { echo "FAIL: Check 16a polish_pack_test failed"; cat "$TMP_DIR/polish_win.err"; exit 1; }
read -r POLISH_WIN POLISH_EXP_PID < "$TMP_DIR/polish_win.txt"

CLIENTS16="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json clients)"
python3 - "$CLIENTS16" "$POLISH_WIN" "$POLISH_EXP_PID" << 'PYEOF'
import json, sys
d = json.loads(sys.argv[1])
win = sys.argv[2].lower()
exp_pid = int(sys.argv[3])
hits = [c for c in d["clients"] if c["window"].lower() == win]
assert hits, f"client {win} not found in {d}"
c = hits[0]
assert c["pid"] == exp_pid, f"expected pid={exp_pid}, got {c['pid']}"
assert c["role"] == "PolishRole", f"expected role=PolishRole, got {c['role']}"
assert c["mode"] == "floating", f"expected role rule mode=floating, got {c['mode']}"
assert c["frame"] != "0x0", f"expected decorated frame, got {c['frame']}"
assert c["width"] >= 420 and c["height"] > 300, f"expected decorated outer >=420x>300, got {c['width']}x{c['height']}"
print("PASS: Check 16a _NET_WM_PID, WM_WINDOW_ROLE + role: rule, MWM_FUNC, actions")
PYEOF

# Check 16b: get_tree returns valid monitor/workspace tree JSON
TREE16="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json get_tree)"
python3 -c '
import json, sys
d = json.loads(sys.argv[1])
assert d.get("ok") is True and len(d.get("monitors", [])) >= 1
ws = d["monitors"][0]["workspaces"]
assert len(ws) >= 1 and "bsp" in ws[0] and "floating" in ws[0]
print("PASS: Check 16b IPC get_tree JSON structure")
' "$TREE16"

# Check 16c: IPC subscribe receives workspace event on switch
python3 -c '
import json, socket, sys, subprocess
sock_path = sys.argv[1]
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.settimeout(3.0)
s.connect(sock_path)
s.sendall(b"subscribe focus,workspace\n")
ack = json.loads(s.recv(4096).decode().split("\n")[0])
assert ack.get("ok") is True and ack.get("subscribed") is True, ack
subprocess.check_call([sys.executable, sys.argv[2], "msg", "--socket", sock_path, "cmd", "workspace_2"], stdout=subprocess.DEVNULL)
buf = ""
found = False
for _ in range(10):
    chunk = s.recv(4096).decode()
    if not chunk:
        break
    buf += chunk
    while "\n" in buf:
        line, buf = buf.split("\n", 1)
        if not line:
            continue
        ev = json.loads(line)
        if ev.get("event") == "workspace" and ev.get("data", {}).get("current") == 1:
            found = True
            break
    if found:
        break
s.close()
assert found, f"did not receive workspace event; buf={buf!r}"
print("PASS: Check 16c IPC subscribe received live workspace event")
' "$WM1_SOCK" "$REPO_ROOT/bin/muzu"

# Check 16d: IPC restart preserves workspace and managed client
python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json restart | grep -q '"restarting":true'
RESTART_OK=0
for _ in $(seq 1 40); do
    if STATE_AFTER="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json state 2>/dev/null)"; then
        if echo "$STATE_AFTER" | grep -q '"workspace":1'; then
            RESTART_OK=1
            break
        fi
    fi
    sleep 0.05
done
[ "$RESTART_OK" -eq 1 ] || { echo "FAIL: Check 16d IPC restart did not restore workspace 1"; cat "$TMP_DIR/wm2.err"; exit 1; }
echo "PASS: Check 16d IPC in-place restart restored workspace 1"
kill "$POLISH_PID" 2>/dev/null || true
wait "$POLISH_PID" 2>/dev/null || true

# Check 17: Reparenting SSD vs CSD/MWM frameless, live ob_theme reload + fallback, and button drag-out release
cat > "$TMP_DIR/ssd_pack_test.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

static int get_extents(Display *dpy, Window w, Atom a_fe, int *l, int *r, int *t, int *b) {
    Atom rt = None; int rf = 0; unsigned long rn = 0, ra = 0; unsigned char *rdata = NULL;
    if (XGetWindowProperty(dpy, w, a_fe, 0, 4, False, XA_CARDINAL, &rt, &rf, &rn, &ra, &rdata) != Success || !rdata)
        return 0;
    int ok = (rt == XA_CARDINAL && rf == 32 && rn == 4);
    if (ok) {
        unsigned long *v = (unsigned long *)rdata;
        *l = (int)v[0]; *r = (int)v[1]; *t = (int)v[2]; *b = (int)v[3];
    }
    XFree(rdata);
    return ok;
}

static Window get_parent(Display *dpy, Window w) {
    Window rr = None, pr = None, *ch = NULL; unsigned int nc = 0;
    if (!XQueryTree(dpy, w, &rr, &pr, &ch, &nc)) return None;
    if (ch) XFree(ch);
    return pr;
}

static void reload_settings_ex(Display *dpy, Window root, Atom a_reload, const char *cfg_path,
                               const char *ob_theme, int enable_ssd, unsigned long seq) {
    FILE *f = fopen(cfg_path, "w");
    assert(f != NULL);
    fprintf(f,
            "workspace_count = 4\n"
            "new_window_behavior = float\n"
            "focus_follows_mouse = 0\n"
            "enable_desktop_menu = 0\n"
            "theme_mode = light\n"
            "enable_ssd = %d\n"
            "ob_theme = %s\n"
            "title_layout = NLIMC\n",
            enable_ssd, ob_theme);
    fclose(f);
    usleep(100000);
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&seq, 1);
    XSync(dpy, False);
    usleep(150000);
}

static void reload_settings(Display *dpy, Window root, Atom a_reload, const char *cfg_path,
                            const char *ob_theme, unsigned long seq) {
    reload_settings_ex(dpy, root, a_reload, cfg_path, ob_theme, 1, seq);
}

#define WAIT_UNTIL(cond) do { \
    int _tries = 0; \
    while (!(cond) && _tries < 100) { usleep(20000); XSync(dpy, False); _tries++; } \
    assert(cond); \
} while (0)

int main(void) {
    const char *home_dir = getenv("HOME");
    assert(home_dir != NULL);
    char cfg_path[512];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.config/muzuwm/settings.conf", home_dir);

    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);
    Atom a_fe = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Atom a_gtk_fe = XInternAtom(dpy, "_GTK_FRAME_EXTENTS", False);
    Atom a_mwm = XInternAtom(dpy, "_MOTIF_WM_HINTS", False);
    Atom a_reload = XInternAtom(dpy, "_MUZU_RELOAD_SETTINGS", False);
    Atom a_client_list = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    Atom a_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom a_utf8 = XInternAtom(dpy, "UTF8_STRING", False);

    reload_settings(dpy, root, a_reload, cfg_path, "Clearlooks-3.4", 20);

    /* 1. Plain X11 window gets reparented SSD with inner 400x300 and outer 400+l+r x 300+t+b */
    Window w_ssd = XCreateSimpleWindow(dpy, root, 100, 100, 400, 300, 0, 0, 0);
    const char *thai = "ทดสอบ SSD ภาษาไทย";
    XChangeProperty(dpy, w_ssd, a_name, a_utf8, 8, PropModeReplace, (const unsigned char *)thai, (int)strlen(thai));
    XMapWindow(dpy, w_ssd);
    XSync(dpy, False);

    int l = 0, r = 0, t = 0, b = 0;
    WAIT_UNTIL(get_extents(dpy, w_ssd, a_fe, &l, &r, &t, &b) && t > 0);
    Window plate = get_parent(dpy, w_ssd);
    assert(plate != None && plate != root);
    Window frame = get_parent(dpy, plate);
    assert(frame != None && frame != root);
    XWindowAttributes wa_in, wa_out;
    assert(XGetWindowAttributes(dpy, w_ssd, &wa_in) && wa_in.width == 400 && wa_in.height == 300);
    assert(XGetWindowAttributes(dpy, frame, &wa_out));
    assert(wa_out.width == 400 + l + r && wa_out.height == 300 + t + b);

    /* 2. CSD (_GTK_FRAME_EXTENTS) stays frameless [0,0,0,0] */
    Window w_csd = XCreateSimpleWindow(dpy, root, 150, 150, 300, 200, 0, 0, 0);
    unsigned long gfe[4] = { 10, 10, 10, 10 };
    XChangeProperty(dpy, w_csd, a_gtk_fe, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)gfe, 4);
    XMapWindow(dpy, w_csd);
    XSync(dpy, False);
    WAIT_UNTIL(get_extents(dpy, w_csd, a_fe, &l, &r, &t, &b) && l == 0 && r == 0 && t == 0 && b == 0);
    assert(get_parent(dpy, w_csd) == root);

    /* 3. MWM decor=0 stays frameless [0,0,0,0] */
    Window w_mwm = XCreateSimpleWindow(dpy, root, 200, 200, 300, 200, 0, 0, 0);
    long mwm[5] = { 2 /* MWM_HINTS_DECORATIONS */, 0, 0, 0, 0 };
    XChangeProperty(dpy, w_mwm, a_mwm, a_mwm, 32, PropModeReplace, (unsigned char *)mwm, 5);
    XMapWindow(dpy, w_mwm);
    XSync(dpy, False);
    WAIT_UNTIL(get_extents(dpy, w_mwm, a_fe, &l, &r, &t, &b) && l == 0 && r == 0 && t == 0 && b == 0);
    assert(get_parent(dpy, w_mwm) == root);

    /* 4. Live reload ob_theme = Onyx and invalid fallback ob_theme = nonexistent_xyz */
    reload_settings(dpy, root, a_reload, cfg_path, "Onyx", 21);
    WAIT_UNTIL(get_extents(dpy, w_ssd, a_fe, &l, &r, &t, &b) && t > 0);
    reload_settings(dpy, root, a_reload, cfg_path, "nonexistent_xyz", 22);
    WAIT_UNTIL(get_extents(dpy, w_ssd, a_fe, &l, &r, &t, &b) && t > 0);

    /* 4b. Live reload enable_ssd = 0 switches decorated window to borderless, 1 restores SSD */
    reload_settings_ex(dpy, root, a_reload, cfg_path, "Clearlooks-3.4", 0, 23);
    WAIT_UNTIL(get_extents(dpy, w_ssd, a_fe, &l, &r, &t, &b) && l == 0 && r == 0 && t == 0 && b == 0 &&
               get_parent(dpy, w_ssd) == root);
    reload_settings_ex(dpy, root, a_reload, cfg_path, "Clearlooks-3.4", 1, 24);
    WAIT_UNTIL(get_extents(dpy, w_ssd, a_fe, &l, &r, &t, &b) && t > 0 &&
               get_parent(dpy, w_ssd) != root);
    plate = get_parent(dpy, w_ssd);
    frame = get_parent(dpy, plate);
    assert(frame != None && frame != root);

    /* 5. Button press on close button + drag outside + release must NOT close w_ssd */
    assert(XGetWindowAttributes(dpy, frame, &wa_out));
    int close_x = wa_out.x + wa_out.width - 10;
    int close_y = wa_out.y + t / 2;
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, close_x, close_y);
    XSync(dpy, False);
    usleep(50000);
    Window rr = None, cr = None; int rx = 0, ry = 0, wx = 0, wy = 0; unsigned int mask = 0;
    XQueryPointer(dpy, frame, &rr, &cr, &rx, &ry, &wx, &wy, &mask);
    assert(cr != None);
    Window rr2 = None, btn = None;
    XQueryPointer(dpy, cr, &rr2, &btn, &rx, &ry, &wx, &wy, &mask);
    assert(btn != None);
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xbutton.type = ButtonPress;
    ev.xbutton.display = dpy;
    ev.xbutton.window = btn;
    ev.xbutton.root = root;
    ev.xbutton.button = Button1;
    ev.xbutton.x = 2; ev.xbutton.y = 2;
    ev.xbutton.x_root = close_x; ev.xbutton.y_root = close_y;
    ev.xbutton.same_screen = True;
    XSendEvent(dpy, btn, False, ButtonPressMask, &ev);
    memset(&ev, 0, sizeof(ev));
    ev.xcrossing.type = LeaveNotify;
    ev.xcrossing.display = dpy;
    ev.xcrossing.window = btn;
    ev.xcrossing.root = root;
    ev.xcrossing.mode = NotifyNormal;
    ev.xcrossing.detail = NotifyNonlinear;
    ev.xcrossing.same_screen = True;
    XSendEvent(dpy, btn, False, LeaveWindowMask, &ev);
    memset(&ev, 0, sizeof(ev));
    ev.xbutton.type = ButtonRelease;
    ev.xbutton.display = dpy;
    ev.xbutton.window = btn;
    ev.xbutton.root = root;
    ev.xbutton.button = Button1;
    ev.xbutton.x = 200; ev.xbutton.y = 200;
    ev.xbutton.x_root = close_x; ev.xbutton.y_root = close_y + 200;
    ev.xbutton.same_screen = True;
    XSendEvent(dpy, btn, False, ButtonReleaseMask, &ev);
    XSync(dpy, False);
    usleep(120000);
    /* w_ssd must still be in _NET_CLIENT_LIST */
    Atom rt = None; int rf = 0; unsigned long rn = 0, ra = 0; unsigned char *rdata = NULL;
    int still_alive = 0;
    if (XGetWindowProperty(dpy, root, a_client_list, 0, 64, False, XA_WINDOW, &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
        Window *ws = (Window *)rdata;
        for (unsigned long i = 0; i < rn; i++) if (ws[i] == w_ssd) still_alive = 1;
        XFree(rdata);
    }
    assert(still_alive == 1);

    /* 6. Synthetic ConfigureNotify reports inner coords (frame_x + l, frame_y + t, 400, 300) */
    XSelectInput(dpy, w_ssd, StructureNotifyMask);
    XMoveResizeWindow(dpy, w_ssd, 100, 100, 400, 300);
    XSync(dpy, False);
    int got_synth_cn = 0;
    for (int _t = 0; _t < 50 && !got_synth_cn; _t++) {
        while (XPending(dpy) > 0) {
            XEvent ce;
            XNextEvent(dpy, &ce);
            if (ce.type == ConfigureNotify && ce.xconfigure.send_event && ce.xconfigure.window == w_ssd) {
                assert(ce.xconfigure.x == 100 + l && ce.xconfigure.y == 100 + t);
                assert(ce.xconfigure.width == 400 && ce.xconfigure.height == 300);
                got_synth_cn = 1;
            }
        }
        if (!got_synth_cn) { usleep(20000); XSync(dpy, False); }
    }
    assert(got_synth_cn == 1);

    /* 7. Decorated client self-unmap must NOT be swallowed by ignore_unmap (no ghost frame) */
    Window w_unmap = XCreateSimpleWindow(dpy, root, 120, 120, 260, 180, 0, 0, 0);
    XMapWindow(dpy, w_unmap);
    XSync(dpy, False);
    int ul = 0, ur = 0, ut = 0, ub = 0;
    WAIT_UNTIL(get_extents(dpy, w_unmap, a_fe, &ul, &ur, &ut, &ub) && ut > 0);
    XUnmapWindow(dpy, w_unmap);
    XSync(dpy, False);
    int unmap_removed = 0;
    for (int _t = 0; _t < 60 && !unmap_removed; _t++) {
        int found_u = 0;
        if (XGetWindowProperty(dpy, root, a_client_list, 0, 64, False, XA_WINDOW, &rt, &rf, &rn, &ra, &rdata) == Success && rdata) {
            Window *ws = (Window *)rdata;
            for (unsigned long i = 0; i < rn; i++) if (ws[i] == w_unmap) found_u = 1;
            XFree(rdata);
        }
        if (!found_u) unmap_removed = 1;
        else usleep(20000);
    }
    assert(unmap_removed == 1);

    /* 8. Positive close button click (release inside btn_close) triggers WM_DELETE_WINDOW */
    Window w_click = XCreateSimpleWindow(dpy, root, 140, 140, 260, 180, 0, 0, 0);
    Atom a_wm_del = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, w_click, &a_wm_del, 1);
    XMapWindow(dpy, w_click);
    XSync(dpy, False);
    WAIT_UNTIL(get_extents(dpy, w_click, a_fe, &ul, &ur, &ut, &ub) && ut > 0);
    Window uplate = get_parent(dpy, w_click);
    Window uframe = get_parent(dpy, uplate);
    assert(uframe != None && uframe != root);
    XWindowAttributes uwa;
    assert(XGetWindowAttributes(dpy, uframe, &uwa));
    int ucx = uwa.x + uwa.width - 10;
    int ucy = uwa.y + ut / 2;
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, ucx, ucy);
    XSync(dpy, False);
    usleep(50000);
    Window ucr = None, ubtn = None;
    XQueryPointer(dpy, uframe, &rr, &ucr, &rx, &ry, &wx, &wy, &mask);
    assert(ucr != None);
    XQueryPointer(dpy, ucr, &rr2, &ubtn, &rx, &ry, &wx, &wy, &mask);
    assert(ubtn != None);
    memset(&ev, 0, sizeof(ev));
    ev.xcrossing.type = EnterNotify;
    ev.xcrossing.display = dpy;
    ev.xcrossing.window = ubtn;
    ev.xcrossing.root = root;
    ev.xcrossing.mode = NotifyNormal;
    ev.xcrossing.detail = NotifyNonlinear;
    ev.xcrossing.same_screen = True;
    XSendEvent(dpy, ubtn, False, EnterWindowMask, &ev);
    memset(&ev, 0, sizeof(ev));
    ev.xbutton.type = ButtonPress;
    ev.xbutton.display = dpy;
    ev.xbutton.window = ubtn;
    ev.xbutton.root = root;
    ev.xbutton.button = Button1;
    ev.xbutton.x = 2; ev.xbutton.y = 2;
    ev.xbutton.x_root = ucx; ev.xbutton.y_root = ucy;
    ev.xbutton.same_screen = True;
    XSendEvent(dpy, ubtn, False, ButtonPressMask, &ev);
    ev.xbutton.type = ButtonRelease;
    XSendEvent(dpy, ubtn, False, ButtonReleaseMask, &ev);
    XSync(dpy, False);
    int got_del = 0;
    Atom a_prot = XInternAtom(dpy, "WM_PROTOCOLS", False);
    for (int _t = 0; _t < 50 && !got_del; _t++) {
        while (XPending(dpy) > 0) {
            XEvent de;
            XNextEvent(dpy, &de);
            if (de.type == ClientMessage && de.xclient.window == w_click &&
                de.xclient.message_type == a_prot && (Atom)de.xclient.data.l[0] == a_wm_del) {
                got_del = 1;
            }
        }
        if (!got_del) { usleep(20000); XSync(dpy, False); }
    }
    assert(got_del == 1);
    XDestroyWindow(dpy, w_click);
    XDestroyWindow(dpy, w_unmap);

    printf("0x%lx 0x%lx 0x%lx\n", (unsigned long)w_ssd, (unsigned long)w_csd, (unsigned long)w_mwm);
    fflush(stdout);
    sleep(2);
    XDestroyWindow(dpy, w_mwm);
    XDestroyWindow(dpy, w_csd);
    XDestroyWindow(dpy, w_ssd);
    XSync(dpy, False);
    XCloseDisplay(dpy);
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/ssd_pack_test.c" -o "$TMP_DIR/ssd_pack_test" -lX11
"$TMP_DIR/ssd_pack_test" > "$TMP_DIR/ssd_wins.txt" 2> "$TMP_DIR/ssd_wins.err" &
SSD_PID=$!
for _ in $(seq 1 120); do
    if [ -s "$TMP_DIR/ssd_wins.txt" ]; then break; fi
    if ! kill -0 "$SSD_PID" 2>/dev/null; then break; fi
    sleep 0.05
done
[ -s "$TMP_DIR/ssd_wins.txt" ] || { echo "FAIL: Check 17 ssd_pack_test failed"; cat "$TMP_DIR/ssd_wins.err"; exit 1; }
read -r SSD_W CSD_W MWM_W < "$TMP_DIR/ssd_wins.txt"
CLIENTS17="$(python3 "$REPO_ROOT/bin/muzu" msg --socket "$WM1_SOCK" --json clients)"
python3 - "$CLIENTS17" "$SSD_W" "$CSD_W" "$MWM_W" << 'PYEOF'
import json, sys
d = json.loads(sys.argv[1])
ssd_w, csd_w, mwm_w = [x.lower() for x in sys.argv[2:5]]
by_w = {c["window"].lower(): c for c in d["clients"]}
assert ssd_w in by_w and by_w[ssd_w]["frame"] != "0x0", by_w.get(ssd_w)
assert csd_w in by_w and by_w[csd_w]["frame"] == "0x0", by_w.get(csd_w)
assert mwm_w in by_w and by_w[mwm_w]["frame"] == "0x0", by_w.get(mwm_w)
print("PASS: Check 17 reparenting SSD, CSD/MWM frameless, live ob_theme reload+fallback, IPC frame field, drag-out release")
PYEOF
wait "$SSD_PID" || { echo "FAIL: Check 17 ssd_pack_test exit non-zero"; cat "$TMP_DIR/ssd_wins.err"; exit 1; }

# 5. Idle SIGTERM must terminate WM cleanly within 1.5s
kill -TERM "$WM1_PID"
DEADLINE=$(( $(date +%s%N) + 1500000000 ))
while kill -0 "$WM1_PID" 2>/dev/null; do
    if [ "$(date +%s%N)" -gt "$DEADLINE" ]; then
        echo "FAIL: WM1 hung on idle SIGTERM (XNextEvent blocking)"
        exit 1
    fi
    sleep 0.05
done
set +e
wait "$WM1_PID"
WM1_RC=$?
set -e
WM1_PID=""
if [ "$WM1_RC" -ne 0 ]; then
    echo "FAIL: WM1 exited with rc=$WM1_RC on SIGTERM"
    cat "$TMP_DIR/wm1.err"
    exit 1
fi
if [ -e "$WM1_SOCK" ]; then
    echo "FAIL: WM1 did not unlink IPC socket on clean exit: $WM1_SOCK"
    exit 1
fi
if grep -qE "ERROR: AddressSanitizer|ERROR: LeakSanitizer|runtime error:" "$TMP_DIR/wm1.err" "$TMP_DIR/wm2.err"; then
    echo "FAIL: Sanitizer error detected in WM"
    cat "$TMP_DIR/wm1.err"
    cat "$TMP_DIR/wm2.err"
    exit 1
fi
echo "PASS: Idle SIGTERM clean exit (< 1.5s, rc=0, socket unlinked)"
