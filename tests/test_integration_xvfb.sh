#!/usr/bin/env bash
# this for MUZU made in 2026-11-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -euo pipefail

if ! command -v Xvfb >/dev/null 2>&1; then
    echo "SKIP: Xvfb not installed"
    exit 0
fi

TMP_DIR=$(mktemp -d)
XVFB_PID=""
WM1_PID=""
WM2_PID=""

cleanup() {
    set +e
    [ -n "$WM2_PID" ] && kill -9 "$WM2_PID" 2>/dev/null || true
    [ -n "$WM1_PID" ] && kill -9 "$WM1_PID" 2>/dev/null || true
    if [ -n "$XVFB_PID" ]; then
        kill -TERM "$XVFB_PID" 2>/dev/null || true
        wait "$XVFB_PID" 2>/dev/null || true
    fi
    rm -rf "$TMP_DIR"
}
trap cleanup EXIT INT TERM

CFLAGS=$(pkg-config --cflags cairo x11 xext xcursor xrandr fontconfig)
LIBS="$(pkg-config --libs cairo x11 xext xcursor xrandr fontconfig) -lm"
SRCS="src/wm.c src/atoms.c src/titlebar.c src/client_props.c src/ewmh.c src/monitors.c src/workspace.c src/config_rules.c src/struts.c src/snap_preview.c src/menu.c src/alttab.c src/frame.c src/actions.c src/events.c src/main.c"

echo "Building ASan+UBSan muzuwm in $TMP_DIR..."
gcc -Wall -Wextra -pedantic -std=c11 -O1 -g -fsanitize=address,undefined -Iinclude \
    $CFLAGS $SRCS -o "$TMP_DIR/muzuwm" -fsanitize=address,undefined $LIBS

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

static int get_utf8_prop(Display *dpy, Window w, Atom prop, Atom a_utf8, char *out, size_t out_len) {
    Atom rt;
    int rf;
    unsigned long rn = 0, ra = 0;
    unsigned char *rd = NULL;
    if (out_len > 0) out[0] = '\0';
    if (XGetWindowProperty(dpy, w, prop, 0, 2048, False, a_utf8, &rt, &rf, &rn, &ra, &rd) == Success && rd) {
        int ok = (rt == a_utf8 && rf == 8);
        if (ok && out_len > 0) {
            size_t copy = rn < out_len - 1 ? rn : out_len - 1;
            memcpy(out, rd, copy);
            out[copy] = '\0';
        }
        XFree(rd);
        return ok;
    }
    return 0;
}

static int get_frame_extents_top(Display *dpy, Window w, Atom a_fe, unsigned long *out_top) {
    Atom rt;
    int rf;
    unsigned long rn = 0, ra = 0;
    unsigned char *rd = NULL;
    if (XGetWindowProperty(dpy, w, a_fe, 0, 4, False, XA_CARDINAL, &rt, &rf, &rn, &ra, &rd) == Success && rd) {
        int ok = (rt == XA_CARDINAL && rf == 32 && rn == 4);
        if (ok && out_top) *out_top = ((unsigned long *)rd)[2];
        XFree(rd);
        return ok;
    }
    return 0;
}

static Window get_window_parent(Display *dpy, Window w) {
    Window rr = None, parent = None, *ch = NULL;
    unsigned int n = 0;
    if (XQueryTree(dpy, w, &rr, &parent, &ch, &n)) {
        if (ch) XFree(ch);
        return parent;
    }
    return None;
}

static int atom_prop_contains(Display *dpy, Window w, Atom prop, Atom target) {
    Atom rt;
    int rf;
    unsigned long rn = 0, ra = 0;
    unsigned char *rd = NULL;
    int found = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 256, False, XA_ATOM, &rt, &rf, &rn, &ra, &rd) == Success && rd) {
        if (rt == XA_ATOM && rf == 32) {
            Atom *atoms = (Atom *)rd;
            for (unsigned long i = 0; i < rn; i++) {
                if (atoms[i] == target) found = 1;
            }
        }
        XFree(rd);
    }
    return found;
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

    // 6. Focus borders, EnterNotify focus-follows-mouse, reload, and desktop menu disable
    Window fa = XCreateSimpleWindow(dpy, root, 40, 40, 300, 200, 0, 0, 0);
    XMapWindow(dpy, fa);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fa);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 2);

    Window fb = XCreateSimpleWindow(dpy, root, 420, 40, 300, 200, 0, 0, 0);
    XMapWindow(dpy, fb);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fb);

    // Warp pointer into fa -> EnterNotify moves focus to fa
    XWarpPointer(dpy, None, root, 0, 0, 0, 0, 120, 120);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_prop(dpy, root, a_active, &active) && active == fa);

    // Fullscreen strips border_width to 0, exiting restores border_width == 2
    send_root_client_msg(dpy, root, fa, a_wm_state, 1 /* ADD */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 0 && wa.width == 1280);
    send_root_client_msg(dpy, root, fa, a_wm_state, 0 /* REMOVE */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 2);

    // Live reload border_width=4 and enable_desktop_menu=0
    const char *home_dir = getenv("HOME");
    assert(home_dir != NULL);
    char cfg_path[512];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.config/muzuwm/settings.conf", home_dir);
    FILE *sf = fopen(cfg_path, "w");
    assert(sf != NULL);
    fprintf(sf, "border_width=4\nfocus_border_color=#ff5500\nunfocus_border_color=#223344\nenable_desktop_menu=0\nfocus_follows_mouse=1\n");
    fclose(sf);
    unsigned long rel_val = 1;
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&rel_val, 1);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 4);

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

    // Maximized window shrinks cleanly when border_width increases on live reload
    send_root_client_msg(dpy, root, fa, a_wm_state, 1 /* ADD */, (long)XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False), (long)XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False));
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.width == 1272 && wa.height == 712);
    sf = fopen(cfg_path, "w");
    assert(sf != NULL);
    fprintf(sf, "border_width=8\nfocus_border_color=#89b4fa\nunfocus_border_color=#45475a\nenable_desktop_menu=0\nfocus_follows_mouse=1\n");
    fclose(sf);
    XChangeProperty(dpy, root, a_reload, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&rel_val, 1);
    XSync(dpy, False);
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.border_width == 8 && wa.width == 1264 && wa.height == 704);

    // 7. CSD protocols: _NET_FRAME_EXTENTS, _NET_WM_ALLOWED_ACTIONS, _NET_WM_STATE_FOCUSED, and WM_CHANGE_STATE (IconicState -> NormalState)
    Atom a_frame_extents = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Atom a_allowed = XInternAtom(dpy, "_NET_WM_ALLOWED_ACTIONS", False);
    Atom a_wm_change_state = XInternAtom(dpy, "WM_CHANGE_STATE", False);
    Atom a_wm_state_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
    Atom a_wm_state_focused = XInternAtom(dpy, "_NET_WM_STATE_FOCUSED", False);
    unsigned long fe_len = 0;
    rdata = NULL;
    assert(XGetWindowProperty(dpy, fa, a_frame_extents, 0, 4, False, XA_CARDINAL, &rt, &rf, &fe_len, &ra, &rdata) == Success && rdata);
    assert(rt == XA_CARDINAL && rf == 32 && fe_len == 4);
    XFree(rdata);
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
    WAIT_UNTIL(XGetWindowAttributes(dpy, fa, &wa) && wa.map_state == IsUnmapped);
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

    // 10. PXMZshell on-demand SSD titlebar protocol (_MUZU_TITLEBAR_CONFIG / _MUZU_TITLEBAR_STATE)
    Atom a_supported = XInternAtom(dpy, "_NET_SUPPORTED", False);
    Atom a_tb_cfg = XInternAtom(dpy, "_MUZU_TITLEBAR_CONFIG", False);
    Atom a_tb_state = XInternAtom(dpy, "_MUZU_TITLEBAR_STATE", False);
    Atom a_gtk_fe = XInternAtom(dpy, "_GTK_FRAME_EXTENTS", False);
    Atom a_wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    Atom a_max_h = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);

    assert(atom_prop_contains(dpy, root, a_supported, a_tb_cfg) == 1);
    assert(atom_prop_contains(dpy, root, a_supported, a_tb_state) == 1);

    char tb_state_buf[256] = {0};
    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "enabled=0") != NULL);

    Window tb_norm = XCreateSimpleWindow(dpy, root, 60, 60, 300, 200, 0, 0, 0);
    XSetWMProtocols(dpy, tb_norm, &a_wm_delete, 1);
    XMapWindow(dpy, tb_norm);

    Window tb_csd = XCreateSimpleWindow(dpy, root, 420, 60, 300, 200, 0, 0, 0);
    unsigned long gtk_ext[4] = {12, 12, 12, 12};
    XChangeProperty(dpy, tb_csd, a_gtk_fe, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)gtk_ext, 4);
    XMapWindow(dpy, tb_csd);
    XSync(dpy, False);

    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, tb_norm, &cl_count) &&
               client_list_contains(dpy, root, a_client_list, tb_csd, &cl_count));
    unsigned long fe_top = 99;
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 0);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_csd, a_frame_extents, &fe_top) && fe_top == 0);

    // Live toggle ON via _MUZU_TITLEBAR_CONFIG
    const char *cfg_on =
        "enabled=1\n"
        "height=28\n"
        "bg_focus=#1e1e2e\n"
        "button_side=left\n"
        "button_style=circle\n"
        "button_spacing=24\n"
        "buttons=close,minimize,maximize\n";
    XChangeProperty(dpy, root, a_tb_cfg, a_utf8, 8, PropModeReplace,
                    (const unsigned char *)cfg_on, (int)strlen(cfg_on));
    XSync(dpy, False);

    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "enabled=1") != NULL &&
               strstr(tb_state_buf, "height=28") != NULL &&
               strstr(tb_state_buf, "framed_clients=1") != NULL);
    assert(client_list_contains(dpy, root, a_client_list, tb_norm, &cl_count) == 1);
    Window tb_frame = get_window_parent(dpy, tb_norm);
    assert(tb_frame != None && tb_frame != root);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 28);
    assert(get_window_parent(dpy, tb_csd) == root);
    assert(get_frame_extents_top(dpy, tb_csd, a_frame_extents, &fe_top) && fe_top == 0);

    // Live config update (height 28 -> 34)
    const char *cfg_34 =
        "enabled=1\n"
        "height=34\n"
        "bg_focus=#11111b\n"
        "button_side=left\n"
        "button_style=circle\n"
        "button_spacing=24\n"
        "buttons=close,minimize,maximize\n";
    XChangeProperty(dpy, root, a_tb_cfg, a_utf8, 8, PropModeReplace,
                    (const unsigned char *)cfg_34, (int)strlen(cfg_34));
    XSync(dpy, False);
    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "height=34") != NULL);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 34);

    // Fullscreen hides titlebar and restores on exit; clicks on hidden frame must NOT trigger close
    send_root_client_msg(dpy, root, tb_norm, a_wm_state, 1 /* ADD */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, tb_norm, &wa) && wa.width == 1280 && wa.height == 720);

    XEvent fs_click;
    memset(&fs_click, 0, sizeof(fs_click));
    fs_click.type = ButtonPress;
    fs_click.xbutton.display = dpy;
    fs_click.xbutton.window = tb_frame;
    fs_click.xbutton.root = root;
    fs_click.xbutton.button = Button1;
    fs_click.xbutton.x = 20;
    fs_click.xbutton.y = 17;
    fs_click.xbutton.same_screen = True;
    XSendEvent(dpy, tb_frame, False, ButtonPressMask, &fs_click);
    XSync(dpy, False);
    usleep(120000);
    XSync(dpy, False);
    int got_fs_delete = 0;
    while (XPending(dpy) > 0) {
        XEvent dev;
        XNextEvent(dpy, &dev);
        if (dev.type == ClientMessage &&
            dev.xclient.window == tb_norm &&
            dev.xclient.message_type == a_wm_protocols &&
            (Atom)dev.xclient.data.l[0] == a_wm_delete) {
            got_fs_delete = 1;
        }
    }
    assert(got_fs_delete == 0);

    send_root_client_msg(dpy, root, tb_norm, a_wm_state, 0 /* REMOVE */, (long)a_wm_state_fs, 0);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 34);

    // Declarative button clicks on frame: slot 2 (maximize) at x=68, y=17; slot 0 (close) at x=20, y=17
    XEvent bclick;
    memset(&bclick, 0, sizeof(bclick));
    bclick.type = ButtonPress;
    bclick.xbutton.display = dpy;
    bclick.xbutton.window = tb_frame;
    bclick.xbutton.root = root;
    bclick.xbutton.button = Button1;
    bclick.xbutton.x = 68;
    bclick.xbutton.y = 17;
    bclick.xbutton.same_screen = True;
    XSendEvent(dpy, tb_frame, False, ButtonPressMask, &bclick);
    XSync(dpy, False);
    WAIT_UNTIL(atom_prop_contains(dpy, tb_norm, a_wm_state, a_max_h) == 1);

    XSendEvent(dpy, tb_frame, False, ButtonPressMask, &bclick);
    XSync(dpy, False);
    WAIT_UNTIL(atom_prop_contains(dpy, tb_norm, a_wm_state, a_max_h) == 0);

    bclick.xbutton.x = 20;
    XSendEvent(dpy, tb_frame, False, ButtonPressMask, &bclick);
    XSync(dpy, False);
    int got_wm_delete = 0;
    for (int t = 0; t < 100 && !got_wm_delete; t++) {
        while (XPending(dpy) > 0) {
            XEvent dev;
            XNextEvent(dpy, &dev);
            if (dev.type == ClientMessage &&
                dev.xclient.window == tb_norm &&
                dev.xclient.message_type == a_wm_protocols &&
                (Atom)dev.xclient.data.l[0] == a_wm_delete) {
                got_wm_delete = 1;
            }
        }
        if (!got_wm_delete) { usleep(20000); XSync(dpy, False); }
    }
    assert(got_wm_delete == 1);

    // Delete _MUZU_TITLEBAR_CONFIG -> live detach back to root, client survives in _NET_CLIENT_LIST
    XDeleteProperty(dpy, root, a_tb_cfg);
    XSync(dpy, False);
    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "enabled=0") != NULL &&
               strstr(tb_state_buf, "framed_clients=0") != NULL);
    assert(client_list_contains(dpy, root, a_client_list, tb_norm, &cl_count) == 1);
    assert(get_window_parent(dpy, tb_norm) == root);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_norm, a_frame_extents, &fe_top) && fe_top == 0);

    // 10b. Review regression tests:
    // (a) Minimized window framed while minimized must be IsViewable when restored, and stay unmapped on detach while minimized
    Window tb_min = XCreateSimpleWindow(dpy, root, 100, 100, 260, 160, 0, 0, 0);
    XMapWindow(dpy, tb_min);
    XSync(dpy, False);
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, tb_min, &cl_count) == 1);
    send_root_client_msg(dpy, root, tb_min, a_wm_change_state, IconicState, 0, 0);
    WAIT_UNTIL(atom_prop_contains(dpy, tb_min, a_wm_state, a_wm_state_hidden) == 1);
    XChangeProperty(dpy, root, a_tb_cfg, a_utf8, 8, PropModeReplace,
                    (const unsigned char *)cfg_on, (int)strlen(cfg_on));
    XSync(dpy, False);
    WAIT_UNTIL(get_window_parent(dpy, tb_min) != root);
    send_root_client_msg(dpy, root, tb_min, a_active, 1, CurrentTime, 0);
    WAIT_UNTIL(XGetWindowAttributes(dpy, tb_min, &wa) && wa.map_state == IsViewable);
    // Minimize while framed, then detach titlebar -> must stay IsUnmapped on root
    send_root_client_msg(dpy, root, tb_min, a_wm_change_state, IconicState, 0, 0);
    WAIT_UNTIL(atom_prop_contains(dpy, tb_min, a_wm_state, a_wm_state_hidden) == 1);
    XDeleteProperty(dpy, root, a_tb_cfg);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_parent(dpy, tb_min) == root);
    assert(XGetWindowAttributes(dpy, tb_min, &wa) && wa.map_state == IsUnmapped);
    XDestroyWindow(dpy, tb_min);
    XSync(dpy, False);

    // (b) Re-enable titlebars: splash window skipped, post-map CSD detaches, withdrawn framed client survives XUnmapWindow
    XChangeProperty(dpy, root, a_tb_cfg, a_utf8, 8, PropModeReplace,
                    (const unsigned char *)cfg_on, (int)strlen(cfg_on));
    XSync(dpy, False);
    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "enabled=1") != NULL);

    // Splash window must not be framed
    Atom a_type_splash = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_SPLASH", False);
    Window tb_splash = XCreateSimpleWindow(dpy, root, 200, 200, 240, 120, 0, 0, 0);
    XChangeProperty(dpy, tb_splash, a_win_type, XA_ATOM, 32, PropModeReplace,
                    (unsigned char *)&a_type_splash, 1);
    XMapWindow(dpy, tb_splash);
    XSync(dpy, False);
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, tb_splash, &cl_count) == 1);
    assert(get_window_parent(dpy, tb_splash) == root);
    assert(get_frame_extents_top(dpy, tb_splash, a_frame_extents, &fe_top) && fe_top == 0);
    XDestroyWindow(dpy, tb_splash);

    // Post-map _GTK_FRAME_EXTENTS must dynamically detach frame
    Window tb_late_csd = XCreateSimpleWindow(dpy, root, 120, 120, 260, 160, 0, 0, 0);
    XMapWindow(dpy, tb_late_csd);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_parent(dpy, tb_late_csd) != root);
    XChangeProperty(dpy, tb_late_csd, a_gtk_fe, XA_CARDINAL, 32, PropModeReplace,
                    (unsigned char *)gtk_ext, 4);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_parent(dpy, tb_late_csd) == root);
    WAIT_UNTIL(get_frame_extents_top(dpy, tb_late_csd, a_frame_extents, &fe_top) && fe_top == 0);
    XDestroyWindow(dpy, tb_late_csd);

    // Withdrawn framed client (XUnmapWindow) must survive reparented to root instead of being destroyed with frame
    Window tb_wd = XCreateSimpleWindow(dpy, root, 140, 140, 240, 150, 0, 0, 0);
    XMapWindow(dpy, tb_wd);
    XSync(dpy, False);
    WAIT_UNTIL(get_window_parent(dpy, tb_wd) != root);
    XUnmapWindow(dpy, tb_wd);
    XSync(dpy, False);
    WAIT_UNTIL(client_list_contains(dpy, root, a_client_list, tb_wd, &cl_count) == 0);
    assert(XGetWindowAttributes(dpy, tb_wd, &wa) != 0);
    assert(get_window_parent(dpy, tb_wd) == root);
    XDestroyWindow(dpy, tb_wd);

    // Detach before cleanup
    XDeleteProperty(dpy, root, a_tb_cfg);
    XSync(dpy, False);
    WAIT_UNTIL(get_utf8_prop(dpy, root, a_tb_state, a_utf8, tb_state_buf, sizeof(tb_state_buf)) &&
               strstr(tb_state_buf, "enabled=0") != NULL);

    XDestroyWindow(dpy, tb_csd);
    XDestroyWindow(dpy, tb_norm);
    XCloseDisplay(dpy);
    printf("PASS: _MUZU_TITLEBAR_CONFIG live reparent/detach, CSD skip, height update, fullscreen, and button clicks verified\n");
    return 0;
}
EOF

gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/x11_driver.c" -o "$TMP_DIR/x11_driver" -lX11

export HOME="$TMP_DIR/home"
mkdir -p "$HOME/.config/muzuwm"
printf 'touch "%s/child_ran"\n' "$TMP_DIR" > "$HOME/.config/muzuwm/auto_allowlist"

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
printf 'leak:_XEnq\nleak:libcairo.so\nleak:libfontconfig.so\n' > "$TMP_DIR/lsan.supp"
export LSAN_OPTIONS="suppressions=$TMP_DIR/lsan.supp"

# 1. Start primary WM
"$TMP_DIR/muzuwm" >"$TMP_DIR/wm1.out" 2>"$TMP_DIR/wm1.err" &
WM1_PID=$!
sleep 0.5
kill -0 "$WM1_PID" 2>/dev/null || { echo "FAIL: WM1 exited prematurely"; cat "$TMP_DIR/wm1.err"; exit 1; }

# 2. Verify auto_allowlist actually spawned child and zero zombie child processes remain
for _ in $(seq 1 40); do
    if [ -f "$TMP_DIR/child_ran" ]; then break; fi
    sleep 0.05
done
if [ ! -f "$TMP_DIR/child_ran" ]; then
    echo "FAIL: auto_allowlist child never ran (config_run_autostart missing?)"
    exit 1
fi
sleep 0.1
ZOMBIES=$(ps -eo ppid=,stat= | awk -v p="$WM1_PID" '$1 == p && $2 ~ /Z/ { count++ } END { print count+0 }')
if [ "$ZOMBIES" -ne 0 ]; then
    echo "FAIL: Found $ZOMBIES zombie child process(es) under WM1"
    exit 1
fi
echo "PASS: auto_allowlist executed and zero zombie child processes"

# 3. Duplicate WM conflict must fail fast
set +e
timeout -k 1 2 "$TMP_DIR/muzuwm" >"$TMP_DIR/wm2.out" 2>"$TMP_DIR/wm2.err"
WM2_RC=$?
set -e
if [ "$WM2_RC" -eq 0 ] || [ "$WM2_RC" -eq 124 ] || [ "$WM2_RC" -eq 137 ]; then
    echo "FAIL: Duplicate WM did not fail fast on BadAccess (rc=$WM2_RC)"
    cat "$TMP_DIR/wm2.err"
    exit 1
fi
echo "PASS: Duplicate WM failed fast (rc=$WM2_RC)"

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
    if (XQueryTree(dpy, w_a, &rr, &p_a, &ch, &nc)) { if (ch) XFree(ch); if (p_a && p_a != root) outer_a = p_a; }
    if (XQueryTree(dpy, w_b, &rr, &p_b, &ch, &nc)) { if (ch) XFree(ch); if (p_b && p_b != root) outer_b = p_b; }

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

    XDestroyWindow(dpy, w_a);
    XDestroyWindow(dpy, w_b);
    wait_sync(dpy);
    XCloseDisplay(dpy);
    printf("PASS: FLDE EWMH gaps + _MUZU_WS_SLIDE (stacking, above/below, sticky, skip_*, urgency, ws_slide)\n");
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/ewmh_flde_check.c" -o "$TMP_DIR/ewmh_flde_check" -lX11
"$TMP_DIR/ewmh_flde_check"

# 4b. Verify SIGTERM reparents a live framed client cleanly back to root (Review Focus #5)
cat > "$TMP_DIR/framed_survivor.c" << 'EOF'
#define _DEFAULT_SOURCE
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>

static volatile sig_atomic_t stop = 0;
static void on_sig(int s) { (void)s; stop = 1; }

static Window get_parent(Display *dpy, Window w) {
    Window rr = None, p = None, *ch = NULL;
    unsigned int n = 0;
    if (XQueryTree(dpy, w, &rr, &p, &ch, &n)) {
        if (ch) XFree(ch);
        return p;
    }
    return None;
}

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    signal(SIGTERM, on_sig);
    signal(SIGINT, on_sig);
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    Window root = DefaultRootWindow(dpy);
    Atom a_cfg = XInternAtom(dpy, "_MUZU_TITLEBAR_CONFIG", False);
    Atom a_utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    const char *cfg = "enabled=1\nheight=28\nbuttons=close\n";
    XChangeProperty(dpy, root, a_cfg, a_utf8, 8, PropModeReplace, (const unsigned char *)cfg, (int)strlen(cfg));
    Window w = XCreateSimpleWindow(dpy, root, 50, 50, 260, 180, 0, 0, 0);
    XMapWindow(dpy, w);
    XSync(dpy, False);

    for (int i = 0; i < 100; i++) {
        Window p = get_parent(dpy, w);
        if (p != None && p != root) break;
        usleep(20000);
        XSync(dpy, False);
    }
    assert(get_parent(dpy, w) != root);
    FILE *f = fopen(argv[1], "w");
    assert(f != NULL);
    fprintf(f, "%lu\n", (unsigned long)w);
    fclose(f);

    while (!stop) {
        usleep(20000);
    }
    // Verify window survived WM shutdown and was reparented back to root
    XWindowAttributes wa;
    assert(XGetWindowAttributes(dpy, w, &wa) != 0);
    assert(get_parent(dpy, w) == root);
    XDestroyWindow(dpy, w);
    XCloseDisplay(dpy);
    return 0;
}
EOF
gcc -Wall -Wextra -pedantic -std=c11 -O1 "$TMP_DIR/framed_survivor.c" -o "$TMP_DIR/framed_survivor" -lX11
"$TMP_DIR/framed_survivor" "$TMP_DIR/survivor_ready" &
SURV_PID=$!
for _ in $(seq 1 80); do
    if [ -s "$TMP_DIR/survivor_ready" ]; then break; fi
    sleep 0.05
done
[ -s "$TMP_DIR/survivor_ready" ] || { echo "FAIL: framed_survivor did not become framed"; kill -9 "$SURV_PID" 2>/dev/null || true; exit 1; }

# 5. Idle SIGTERM must terminate WM1 cleanly within 1.5s and reparent surviving framed clients back to root
kill -TERM "$WM1_PID"
DEADLINE=$(( $(date +%s%N) + 1500000000 ))
while kill -0 "$WM1_PID" 2>/dev/null; do
    if [ "$(date +%s%N)" -gt "$DEADLINE" ]; then
        echo "FAIL: WM1 hung on idle SIGTERM (XNextEvent blocking)"
        kill -9 "$SURV_PID" 2>/dev/null || true
        exit 1
    fi
    sleep 0.05
done
set +e
wait "$WM1_PID"
WM1_RC=$?
set -e
WM1_PID=""
kill -TERM "$SURV_PID" 2>/dev/null || true
set +e
wait "$SURV_PID"
SURV_RC=$?
set -e
if [ "$SURV_RC" -ne 0 ]; then
    echo "FAIL: surviving framed client was not reparented back to root cleanly on WM shutdown (rc=$SURV_RC)"
    exit 1
fi
if [ "$WM1_RC" -ne 0 ]; then
    echo "FAIL: WM1 exited with rc=$WM1_RC on SIGTERM"
    cat "$TMP_DIR/wm1.err"
    exit 1
fi
if grep -qE "ERROR: AddressSanitizer|ERROR: LeakSanitizer|runtime error:" "$TMP_DIR/wm1.err"; then
    echo "FAIL: Sanitizer error detected in WM1"
    cat "$TMP_DIR/wm1.err"
    exit 1
fi
echo "PASS: Idle SIGTERM clean exit (< 1.5s, rc=0) and surviving framed client reparented to root"
