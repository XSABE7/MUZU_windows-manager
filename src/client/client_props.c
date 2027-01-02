// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include "client_props.h"

typedef struct {
    Display *dpy;
    Atom wm_protocols;
    Atom wm_delete;
    Atom wm_take_focus;
    Atom net_wm_name;
    Atom utf8_string;
    Atom net_wm_window_type;
    Atom a_desktop;
    Atom a_dock;
    Atom a_toolbar;
    Atom a_menu;
    Atom a_utility;
    Atom a_splash;
    Atom a_dialog;
    Atom a_notify;
    Atom a_normal;
    Atom a_popup_menu;
    Atom a_dropdown_menu;
    Atom a_tooltip;
    Atom a_combo;
    Atom a_dnd;
    Atom motif_hints;
    Atom gtk_frame_extents;
    Atom net_opacity;
} ClientPropsAtoms;

static ClientPropsAtoms g_cp_atoms;

static const ClientPropsAtoms *cp_atoms(Display *dpy) {
    if (g_cp_atoms.dpy != dpy) {
        g_cp_atoms.dpy = dpy;
        g_cp_atoms.wm_protocols = XInternAtom(dpy, "WM_PROTOCOLS", False);
        g_cp_atoms.wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
        g_cp_atoms.wm_take_focus = XInternAtom(dpy, "WM_TAKE_FOCUS", False);
        g_cp_atoms.net_wm_name = XInternAtom(dpy, "_NET_WM_NAME", False);
        g_cp_atoms.utf8_string = XInternAtom(dpy, "UTF8_STRING", False);
        g_cp_atoms.net_wm_window_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
        g_cp_atoms.a_desktop = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
        g_cp_atoms.a_dock = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK", False);
        g_cp_atoms.a_toolbar = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_TOOLBAR", False);
        g_cp_atoms.a_menu = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_MENU", False);
        g_cp_atoms.a_utility = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_UTILITY", False);
        g_cp_atoms.a_splash = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_SPLASH", False);
        g_cp_atoms.a_dialog = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DIALOG", False);
        g_cp_atoms.a_notify = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_NOTIFICATION", False);
        g_cp_atoms.a_normal = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_NORMAL", False);
        g_cp_atoms.a_popup_menu = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_POPUP_MENU", False);
        g_cp_atoms.a_dropdown_menu = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DROPDOWN_MENU", False);
        g_cp_atoms.a_tooltip = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_TOOLTIP", False);
        g_cp_atoms.a_combo = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_COMBO", False);
        g_cp_atoms.a_dnd = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DND", False);
        g_cp_atoms.motif_hints = XInternAtom(dpy, "_MOTIF_WM_HINTS", False);
        g_cp_atoms.gtk_frame_extents = XInternAtom(dpy, "_GTK_FRAME_EXTENTS", False);
        g_cp_atoms.net_opacity = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);
    }
    return &g_cp_atoms;
}

int client_protocols_contain(const Atom *protocols, int count, Atom target) {
    if (!protocols || count <= 0) return 0;
    for (int i = 0; i < count; i++) {
        if (protocols[i] == target) {
            return 1;
        }
    }
    return 0;
}

void client_sanitize_title(char *out_buf, size_t maxlen, const char *raw_title) {
    if (!out_buf || maxlen == 0) return;

    if (!raw_title || raw_title[0] == '\0') {
        snprintf(out_buf, maxlen, "%s", DEFAULT_TITLE);
    } else {
        snprintf(out_buf, maxlen, "%s", raw_title);
    }
}

size_t client_utf8_truncate_len(const char *s, size_t max_bytes) {
    if (!s || max_bytes == 0) return 0;

    size_t len = 0;
    while (len < max_bytes && s[len] != '\0') {
        len++;
    }
    if (len == 0) return 0;

    size_t back = len;
    while (back > 0 && ((unsigned char)s[back - 1] & 0xC0) == 0x80) {
        back--;
    }
    if (back == 0) return 0;

    unsigned char lead = (unsigned char)s[back - 1];
    size_t need = 0;
    if ((lead & 0x80) == 0x00)      need = 1;
    else if ((lead & 0xE0) == 0xC0) need = 2;
    else if ((lead & 0xF0) == 0xE0) need = 3;
    else if ((lead & 0xF8) == 0xF0) need = 4;
    else return back - 1;

    if ((back - 1) + need > len) {
        return back - 1;
    }
    return len;
}

int client_copy_utf8_prop(char *out_buf, size_t maxlen, const unsigned char *prop,
                          unsigned long nitems, Atom actual_type, int actual_format, Atom utf8_string) {
    if (!out_buf || maxlen == 0 || !prop || nitems == 0) return 0;
    if (actual_format != 8 || (utf8_string != None && actual_type != utf8_string)) return 0;

    size_t copy_len = (nitems < maxlen - 1) ? (size_t)nitems : (maxlen - 1);
    size_t actual_len = 0;
    while (actual_len < copy_len && prop[actual_len] != '\0') {
        out_buf[actual_len] = (char)prop[actual_len];
        actual_len++;
    }
    out_buf[actual_len] = '\0';
    if (actual_len > 0) {
        actual_len = client_utf8_truncate_len(out_buf, actual_len);
        out_buf[actual_len] = '\0';
    }
    if (actual_len == 0) {
        client_sanitize_title(out_buf, maxlen, NULL);
    }
    return 1;
}

void client_calculate_dialog_geometry(int screen_w, int screen_h, int win_w, int win_h,
                                     int *out_x, int *out_y, int *out_w, int *out_h) {
    int w = win_w;
    int h = win_h;

    // Fallback for uninitialized dimensions
    if (w <= 0 || h <= 0) {
        w = 600;
        h = 400;
    }

    // Clamp maximum dimensions to screen with margin
    if (w > screen_w) {
        w = screen_w - 40;
    }
    if (h > screen_h) {
        h = screen_h - 60;
    }

    // Minimum boundary guards
    if (w < 200) w = 200;
    if (h < 150) h = 150;

    int x = (screen_w - w) / 2;
    int y = (screen_h - h) / 2;

    if (x < 0) x = 0;
    if (y < 0) y = 0;

    if (out_x) *out_x = x;
    if (out_y) *out_y = y;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

void client_resolve_initial_geometry(int screen_w, int screen_h,
                                     int top_inset, int bottom_inset,
                                     int req_x, int req_y, int req_w, int req_h,
                                     int is_csd,
                                     int *out_x, int *out_y, int *out_w, int *out_h) {
    int w = (req_w > 0) ? req_w : 600;
    int h = (req_h > 0) ? req_h : 400;
    int decor_h = is_csd ? 0 : 24;
    int avail_h = screen_h - top_inset - bottom_inset - decor_h;

    if (w > screen_w - 20) w = screen_w - 20;
    if (avail_h > 50 && h > avail_h) h = avail_h;
    if (w < 100 && screen_w >= 100) w = 100;
    if (h < 100 && avail_h >= 100) h = 100;
    if (w < 10) w = 10;
    if (h < 10) h = 10;

    int x, y;
    if ((req_x > 0 || req_y > 0) && req_x < screen_w - 20 && req_y < screen_h - 20) {
        x = req_x;
        y = (req_y < top_inset) ? top_inset : req_y;
    } else {
        x = (screen_w - w) / 2;
        y = top_inset + (avail_h - h) / 2;
        if (x < 0) x = 0;
        if (y < top_inset) y = top_inset;
    }

    if (out_x) *out_x = x;
    if (out_y) *out_y = y;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

void client_close(Display *dpy, Window win) {
    if (!dpy || win == None) return;

    const ClientPropsAtoms *at = cp_atoms(dpy);
    Atom *protocols = NULL;
    int count = 0;
    int supports_delete = 0;

    if (XGetWMProtocols(dpy, win, &protocols, &count) && protocols) {
        supports_delete = client_protocols_contain(protocols, count, at->wm_delete);
        XFree(protocols);
    }

    if (supports_delete) {
        XEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.type = ClientMessage;
        ev.xclient.window = win;
        ev.xclient.message_type = at->wm_protocols;
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = (long)at->wm_delete;
        ev.xclient.data.l[1] = CurrentTime;
        XSendEvent(dpy, win, False, NoEventMask, &ev);
    } else {
        XKillClient(dpy, win);
    }
    XFlush(dpy);
}

void client_get_title(Display *dpy, Window win, char *out_buf, size_t maxlen) {
    if (!dpy || win == None || !out_buf || maxlen == 0) return;

    const ClientPropsAtoms *at = cp_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;

    // 1. Try _NET_WM_NAME (UTF-8), capped to 1024 bytes (256 32-bit words)
    if (XGetWindowProperty(dpy, win, at->net_wm_name, 0, 256L, False,
                           at->utf8_string, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        int ok = client_copy_utf8_prop(out_buf, maxlen, prop, nitems, actual_type, actual_format, at->utf8_string);
        XFree(prop);
        if (ok) return;
    }

    // 2. Try WM_NAME (ICCCM)
    XTextProperty text_prop;
    memset(&text_prop, 0, sizeof(text_prop));
    if (XGetWMName(dpy, win, &text_prop)) {
        int ok = 0;
        if (text_prop.value && text_prop.nitems > 0 && text_prop.format == 8) {
            ok = client_copy_utf8_prop(out_buf, maxlen, text_prop.value,
                                       text_prop.nitems, text_prop.encoding,
                                       text_prop.format, None);
        }
        if (text_prop.value) XFree(text_prop.value);
        if (ok) return;
    }

    // 3. Try WM_CLASS
    XClassHint ch;
    memset(&ch, 0, sizeof(ch));
    if (XGetClassHint(dpy, win, &ch)) {
        if (ch.res_name && ch.res_name[0] != '\0') {
            client_sanitize_title(out_buf, maxlen, ch.res_name);
        } else if (ch.res_class && ch.res_class[0] != '\0') {
            client_sanitize_title(out_buf, maxlen, ch.res_class);
        } else {
            client_sanitize_title(out_buf, maxlen, NULL);
        }
        if (ch.res_name) XFree(ch.res_name);
        if (ch.res_class) XFree(ch.res_class);
        return;
    }

    // 4. Default fallback
    client_sanitize_title(out_buf, maxlen, NULL);
}

int client_is_shaped(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;
    int bs = 0, cs = 0, bx = 0, by = 0, cx = 0, cy = 0;
    unsigned int bw_s = 0, bh_s = 0, cw_s = 0, ch_s = 0;
    int sh_ev = 0, sh_err = 0;
    if (XShapeQueryExtension(dpy, &sh_ev, &sh_err) &&
        XShapeQueryExtents(dpy, win, &bs, &bx, &by, &bw_s, &bh_s,
                           &cs, &cx, &cy, &cw_s, &ch_s) && bs) {
        return 1;
    }
    return 0;
}

WindowType client_classify_window_type_atoms(const Atom *types, unsigned long nitems,
                                             Atom a_desktop, Atom a_dock, Atom a_toolbar,
                                             Atom a_menu, Atom a_utility, Atom a_splash,
                                             Atom a_dialog, Atom a_notification, Atom a_normal,
                                             int has_transient) {
    (void)a_normal;
    if (types && nitems > 0) {
        // Priority 1: Desktop / Dock / Notification (never managed as regular tiled windows)
        for (unsigned long i = 0; i < nitems; i++) {
            if (a_desktop != None && types[i] == a_desktop) return WIN_TYPE_DESKTOP;
            if (a_dock != None && types[i] == a_dock) return WIN_TYPE_DOCK;
            if (a_notification != None && types[i] == a_notification) return WIN_TYPE_NOTIFICATION;
        }
        // Priority 2: Splash / Dialog
        for (unsigned long i = 0; i < nitems; i++) {
            if (a_splash != None && types[i] == a_splash) return WIN_TYPE_SPLASH;
            if (a_dialog != None && types[i] == a_dialog) return WIN_TYPE_DIALOG;
        }
        // Priority 3: Utility / Toolbar / Menu
        for (unsigned long i = 0; i < nitems; i++) {
            if ((a_utility != None && types[i] == a_utility) ||
                (a_toolbar != None && types[i] == a_toolbar) ||
                (a_menu != None && types[i] == a_menu)) {
                return WIN_TYPE_UTILITY;
            }
        }
    }
    return has_transient ? WIN_TYPE_DIALOG : WIN_TYPE_NORMAL;
}

Window client_get_transient_for(Display *dpy, Window win) {
    if (!dpy || win == None) return None;
    Window transient_for = None;
    if (XGetTransientForHint(dpy, win, &transient_for) && transient_for != None) {
        return transient_for;
    }
    return None;
}

WindowType client_get_window_type(Display *dpy, Window win) {
    if (!dpy || win == None) return WIN_TYPE_NORMAL;

    int has_transient = (client_get_transient_for(dpy, win) != None);
    const ClientPropsAtoms *at = cp_atoms(dpy);

    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    WindowType result = has_transient ? WIN_TYPE_DIALOG : WIN_TYPE_NORMAL;

    if (XGetWindowProperty(dpy, win, at->net_wm_window_type, 0, 32L, False,
                           XA_ATOM, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_ATOM && actual_format == 32 && nitems > 0) {
            const Atom *atoms = (const Atom *)prop;
            int is_popup = 0;
            for (unsigned long i = 0; i < nitems; i++) {
                if ((at->a_popup_menu != None && atoms[i] == at->a_popup_menu) ||
                    (at->a_dropdown_menu != None && atoms[i] == at->a_dropdown_menu) ||
                    (at->a_tooltip != None && atoms[i] == at->a_tooltip) ||
                    (at->a_combo != None && atoms[i] == at->a_combo) ||
                    (at->a_dnd != None && atoms[i] == at->a_dnd)) {
                    is_popup = 1;
                    break;
                }
            }
            if (is_popup) {
                result = WIN_TYPE_POPUP;
            } else {
                result = client_classify_window_type_atoms(atoms, nitems,
                                                           at->a_desktop, at->a_dock, at->a_toolbar, at->a_menu,
                                                           at->a_utility, at->a_splash, at->a_dialog, at->a_notify,
                                                           at->a_normal, has_transient);
            }
        }
        XFree(prop);
    }

    return result;
}

int client_should_manage_as_normal(WindowType wtype) {
    return (wtype != WIN_TYPE_DOCK &&
            wtype != WIN_TYPE_NOTIFICATION &&
            wtype != WIN_TYPE_DESKTOP &&
            wtype != WIN_TYPE_POPUP);
}

void client_center_over_parent(int parent_x, int parent_y, int parent_w, int parent_h,
                               int mon_x, int mon_y, int mon_w, int mon_h,
                               int win_w, int win_h,
                               int *out_x, int *out_y, int *out_w, int *out_h) {
    int w = (win_w > 0) ? win_w : 600;
    int h = (win_h > 0) ? win_h : 400;

    if (mon_w > 40 && w > mon_w - 20) w = mon_w - 20;
    if (mon_h > 60 && h > mon_h - 20) h = mon_h - 20;
    if (w < 10) w = 10;
    if (h < 10) h = 10;

    int x = parent_x + (parent_w - w) / 2;
    int y = parent_y + (parent_h - h) / 2;

    if (x < mon_x) x = mon_x;
    if (y < mon_y) y = mon_y;
    if (mon_w > 0 && x + w > mon_x + mon_w) x = mon_x + mon_w - w;
    if (mon_h > 0 && y + h > mon_y + mon_h) y = mon_y + mon_h - h;
    if (x < mon_x) x = mon_x;
    if (y < mon_y) y = mon_y;

    if (out_x) *out_x = x;
    if (out_y) *out_y = y;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

int client_is_dialog(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;
    WindowType t = client_get_window_type(dpy, win);
    return (t == WIN_TYPE_DIALOG || t == WIN_TYPE_SPLASH || t == WIN_TYPE_UTILITY);
}

int client_parse_motif_decorations(const unsigned long *hints, unsigned long nitems) {
    if (!hints || nitems < 3) return 1; // Default to decorated

    unsigned long flags = hints[0];
    unsigned long decorations = hints[2];

    // MWM_HINTS_DECORATIONS = (1L << 1)
    if (flags & (1L << 1)) {
        return (decorations != 0) ? 1 : 0;
    }
    return 1;
}

unsigned int client_parse_motif_functions(const unsigned long *hints, unsigned long nitems) {
    if (!hints || nitems < 2) return MWM_ALLOW_ALL;
    unsigned long flags = hints[0];
    if (!(flags & (1UL << 0))) return MWM_ALLOW_ALL; /* MWM_HINTS_FUNCTIONS */
    unsigned long fn = hints[1];
    unsigned int out = 0U;
    if (fn & (1UL << 1)) out |= MWM_ALLOW_RESIZE;
    if (fn & (1UL << 2)) out |= MWM_ALLOW_MOVE;
    if (fn & (1UL << 3)) out |= MWM_ALLOW_MIN;
    if (fn & (1UL << 4)) out |= MWM_ALLOW_MAX;
    if (fn & (1UL << 5)) out |= MWM_ALLOW_CLOSE;
    if (fn & (1UL << 0)) { /* MWM_FUNC_ALL means exclude specified bits */
        return MWM_ALLOW_ALL & ~out;
    }
    return out;
}

unsigned int client_get_motif_functions(Display *dpy, Window win) {
    if (!dpy || win == None) return MWM_ALLOW_ALL;
    const ClientPropsAtoms *at = cp_atoms(dpy);
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    unsigned int allowed = MWM_ALLOW_ALL;
    if (XGetWindowProperty(dpy, win, at->motif_hints, 0, 5L, False,
                           AnyPropertyType, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (nitems >= 2 && actual_format == 32) {
            allowed = client_parse_motif_functions((const unsigned long *)prop, nitems);
        }
        XFree(prop);
    }
    return allowed;
}

int client_get_motif_decorations(Display *dpy, Window win) {
    if (!dpy || win == None) return 1;
    const ClientPropsAtoms *at = cp_atoms(dpy);
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    int decor = 1;
    if (XGetWindowProperty(dpy, win, at->motif_hints, 0, 5L, False,
                           AnyPropertyType, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (nitems >= 3 && actual_format == 32) {
            const unsigned long *hints = (const unsigned long *)prop;
            if ((hints[0] & (1UL << 1)) && hints[2] == 0) {
                decor = 0;
            }
        }
        XFree(prop);
    }
    return decor;
}

int client_should_decorate(int is_csd, int is_splash, int is_borderless, int mwm_decor, int is_shaped) {
    if (is_csd || is_splash || is_borderless || !mwm_decor || is_shaped) return 0;
    return 1;
}

unsigned long client_get_pid(Display *dpy, Window win, Atom pid_atom) {
    if (!dpy || win == None || pid_atom == None) return 0UL;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *prop = NULL;
    unsigned long pid = 0UL;
    if (XGetWindowProperty(dpy, win, pid_atom, 0, 1L, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && actual_format == 32 && nitems >= 1) {
            pid = ((const unsigned long *)prop)[0] & 0xFFFFFFFFUL;
        }
        XFree(prop);
    }
    return pid;
}

int client_get_string_prop(Display *dpy, Window win, Atom prop, char *out, size_t maxlen) {
    if (!out || maxlen == 0) return 0;
    out[0] = '\0';
    if (!dpy || win == None || prop == None) return 0;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *data = NULL;
    int ok = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, (long)((maxlen + 3) / 4), False, AnyPropertyType,
                           &actual_type, &actual_format, &nitems, &bytes_after,
                           &data) == Success && data) {
        if (actual_format == 8 && nitems > 0) {
            size_t copy_n = (nitems < maxlen - 1) ? (size_t)nitems : (maxlen - 1);
            size_t out_n = 0;
            for (size_t i = 0; i < copy_n; i++) {
                unsigned char ch = data[i];
                if (ch == '\0') break;
                out[out_n++] = (ch < 0x20 || ch == 0x7f) ? ' ' : (char)ch;
            }
            out[out_n] = '\0';
            ok = (out_n > 0);
        }
        XFree(data);
    }
    return ok;
}

int client_is_csd(Display *dpy, Window win) {
    if (!dpy || win == None) return 0;

    const ClientPropsAtoms *at = cp_atoms(dpy);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;

    // 1. Check _MOTIF_WM_HINTS (5 32-bit fields)
    if (XGetWindowProperty(dpy, win, at->motif_hints, 0, 5L, False,
                           AnyPropertyType, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (nitems >= 3 && actual_format == 32) {
            unsigned long *hints = (unsigned long *)prop;
            int decor = client_parse_motif_decorations(hints, nitems);
            XFree(prop);
            if (decor == 0) return 1; // CSD
        } else {
            XFree(prop);
        }
    }

    // 2. Check _GTK_FRAME_EXTENTS
    prop = NULL;
    if (XGetWindowProperty(dpy, win, at->gtk_frame_extents, 0, 4, False,
                           XA_CARDINAL, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success && prop) {
        if (actual_type == XA_CARDINAL && nitems == 4 && actual_format == 32) {
            unsigned long *extents = (unsigned long *)prop;
            if (extents[0] > 0 || extents[1] > 0 || extents[2] > 0 || extents[3] > 0) {
                XFree(prop);
                return 1;
            }
        }
        XFree(prop);
    }

    return 0;
}

int client_size_hints_allow_fullscreen(long flags, int min_w, int min_h, int max_w, int max_h, int is_dialog) {
    if (is_dialog) return 0;
    int has_max = (flags & PMaxSize) && max_w > 0 && max_h > 0;
    if (has_max && (flags & PMinSize) && (min_w == max_w || min_h == max_h)) return 0;
    if (has_max && (max_w < 800 || max_h < 600)) return 0;
    return 1;
}

int client_supports_fullscreen(Display *dpy, Window win) {
    if (!dpy || win == None) return 1;
    int is_dialog = client_is_dialog(dpy, win);
    XSizeHints hints;
    long supplied = 0;
    memset(&hints, 0, sizeof(hints));
    if (!XGetWMNormalHints(dpy, win, &hints, &supplied)) {
        return client_size_hints_allow_fullscreen(0, 0, 0, 0, 0, is_dialog);
    }
    return client_size_hints_allow_fullscreen(hints.flags, hints.min_width, hints.min_height,
                                              hints.max_width, hints.max_height, is_dialog);
}

int client_size_hints_allow_resize(long flags, int min_w, int min_h, int max_w, int max_h) {
    int has_min = (flags & PMinSize) != 0;
    int has_max = (flags & PMaxSize) && max_w > 0 && max_h > 0;
    if (has_min && has_max && min_w == max_w && min_h == max_h) {
        return 0;
    }
    return 1;
}

int client_supports_resize(Display *dpy, Window win) {
    if (!dpy || win == None) return 1;
    XSizeHints hints;
    long supplied = 0;
    memset(&hints, 0, sizeof(hints));
    if (!XGetWMNormalHints(dpy, win, &hints, &supplied)) {
        return 1;
    }
    return client_size_hints_allow_resize(hints.flags, hints.min_width, hints.min_height,
                                          hints.max_width, hints.max_height);
}

void client_resolve_aspect_hints(long flags, int min_num, int min_den,
                                 int max_num, int max_den, SizeLimits *out) {
    if (!out) return;
    out->has_aspect = 0;
    out->min_aspect_num = 0;
    out->min_aspect_den = 0;
    out->max_aspect_num = 0;
    out->max_aspect_den = 0;
    if (!(flags & PAspect)) return;

    int min_ok = (min_num > 0 && min_den > 0 && min_num <= 16384 && min_den <= 16384);
    int max_ok = (max_num > 0 && max_den > 0 && max_num <= 16384 && max_den <= 16384);
    if (!min_ok && !max_ok) return;

    if (min_ok && max_ok) {
        long long lhs = (long long)min_num * (long long)max_den;
        long long rhs = (long long)max_num * (long long)min_den;
        if (lhs > rhs) {
            int tn = min_num, td = min_den;
            min_num = max_num; min_den = max_den;
            max_num = tn; max_den = td;
        }
    }

    out->has_aspect = 1;
    if (min_ok) {
        out->min_aspect_num = min_num;
        out->min_aspect_den = min_den;
    }
    if (max_ok) {
        out->max_aspect_num = max_num;
        out->max_aspect_den = max_den;
    }
}

void client_resolve_size_limits_ex(long flags, int hint_min_w, int hint_min_h,
                                   int hint_max_w, int hint_max_h,
                                   int hint_base_w, int hint_base_h,
                                   int hint_inc_w, int hint_inc_h,
                                   int work_w, int work_h, int top_inset_h,
                                   int default_min_w, int default_min_h,
                                   SizeLimits *out) {
    if (!out) return;
    int th = (top_inset_h > 0) ? ((top_inset_h > 4096) ? 4096 : top_inset_h) : 0;
    int max_client_w = (work_w > 0 && work_w <= 16384) ? work_w : 16384;
    int max_client_h = (work_h > th && work_h <= 16384) ? (work_h - th)
                       : ((work_h > 0 && work_h <= 16384) ? work_h : 16384);

    int def_min_w = (default_min_w > 0 && default_min_w <= 16384) ? default_min_w : 100;
    int def_min_h = (default_min_h > 0 && default_min_h <= 16384) ? default_min_h : 100;

    int base_w = ((flags & PBaseSize) && hint_base_w > 0)
        ? ((hint_base_w > 16384) ? 16384 : hint_base_w) : 0;
    int base_h = ((flags & PBaseSize) && hint_base_h > 0)
        ? ((hint_base_h > 16384) ? 16384 : hint_base_h) : 0;

    int min_w = ((flags & PMinSize) && hint_min_w > 0) ? hint_min_w : def_min_w;
    int min_h = ((flags & PMinSize) && hint_min_h > 0) ? hint_min_h : def_min_h;
    if (min_w < 1) min_w = 1;
    if (min_h < 1) min_h = 1;

    int max_w = ((flags & PMaxSize) && hint_max_w > 0) ? hint_max_w : max_client_w;
    int max_h = ((flags & PMaxSize) && hint_max_h > 0) ? hint_max_h : max_client_h;

    if (max_w > max_client_w) max_w = max_client_w;
    if (max_h > max_client_h) max_h = max_client_h;
    if (min_w > max_w) min_w = max_w;
    if (min_h > max_h) min_h = max_h;

    int inc_w = ((flags & PResizeInc) && hint_inc_w > 0)
        ? ((hint_inc_w > 16384) ? 16384 : hint_inc_w) : 1;
    int inc_h = ((flags & PResizeInc) && hint_inc_h > 0)
        ? ((hint_inc_h > 16384) ? 16384 : hint_inc_h) : 1;

    out->min_w = min_w;
    out->min_h = min_h + th;
    out->max_w = max_w;
    out->max_h = max_h + th;
    out->base_w = base_w;
    out->base_h = base_h + th;
    out->inc_w = inc_w;
    out->inc_h = inc_h;
    out->has_aspect = 0;
    out->min_aspect_num = 0;
    out->min_aspect_den = 0;
    out->max_aspect_num = 0;
    out->max_aspect_den = 0;
}

void client_resolve_size_limits(long flags, int hint_min_w, int hint_min_h,
                                int hint_max_w, int hint_max_h,
                                int hint_base_w, int hint_base_h,
                                int hint_inc_w, int hint_inc_h,
                                int work_w, int work_h, int top_inset_h,
                                SizeLimits *out) {
    client_resolve_size_limits_ex(flags, hint_min_w, hint_min_h,
                                  hint_max_w, hint_max_h,
                                  hint_base_w, hint_base_h,
                                  hint_inc_w, hint_inc_h,
                                  work_w, work_h, top_inset_h,
                                  100, 100, out);
}

void client_get_size_limits_ex(Display *dpy, Window win, int work_w, int work_h,
                               int top_inset_h, int default_min_w, int default_min_h,
                               SizeLimits *out) {
    if (!out) return;
    if (!dpy || win == None) {
        client_resolve_size_limits_ex(0, 0, 0, 0, 0, 0, 0, 0, 0,
                                      work_w, work_h, top_inset_h,
                                      default_min_w, default_min_h, out);
        return;
    }
    XSizeHints hints;
    long supplied = 0;
    memset(&hints, 0, sizeof(hints));
    if (!XGetWMNormalHints(dpy, win, &hints, &supplied)) {
        client_resolve_size_limits_ex(0, 0, 0, 0, 0, 0, 0, 0, 0,
                                      work_w, work_h, top_inset_h,
                                      default_min_w, default_min_h, out);
        return;
    }
    client_resolve_size_limits_ex(hints.flags,
                                  hints.min_width, hints.min_height,
                                  hints.max_width, hints.max_height,
                                  hints.base_width, hints.base_height,
                                  hints.width_inc, hints.height_inc,
                                  work_w, work_h, top_inset_h,
                                  default_min_w, default_min_h, out);
    client_resolve_aspect_hints(hints.flags,
                                hints.min_aspect.x, hints.min_aspect.y,
                                hints.max_aspect.x, hints.max_aspect.y,
                                out);
}

void client_set_opacity(Display *dpy, Window win, unsigned int opacity) {
    if (!dpy || win == None) return;
    const ClientPropsAtoms *at = cp_atoms(dpy);
    if (opacity >= 0xFFFFFFFF) {
        XDeleteProperty(dpy, win, at->net_opacity);
    } else {
        unsigned long val = opacity;
        XChangeProperty(dpy, win, at->net_opacity, XA_CARDINAL, 32, PropModeReplace,
                        (unsigned char *)&val, 1);
    }
}

void client_resolve_focus_model(int has_input_hint, int input_val, int has_take_focus,
                                int *out_set_input, int *out_send_take_focus) {
    int set_input = has_input_hint ? (input_val != 0 ? 1 : 0) : 1;
    int take_focus = has_take_focus ? 1 : 0;
    if (out_set_input) *out_set_input = set_input;
    if (out_send_take_focus) *out_send_take_focus = take_focus;
}

void client_get_focus_model(Display *dpy, Window win, int *out_set_input, int *out_send_take_focus) {
    int has_input_hint = 0;
    int input_val = 1;
    int has_take_focus = 0;

    if (dpy && win != None) {
        XWMHints *hints = XGetWMHints(dpy, win);
        if (hints) {
            if (hints->flags & InputHint) {
                has_input_hint = 1;
                input_val = (hints->input != False) ? 1 : 0;
            }
            XFree(hints);
        }

        const ClientPropsAtoms *at = cp_atoms(dpy);
        Atom *protocols = NULL;
        int count = 0;
        if (XGetWMProtocols(dpy, win, &protocols, &count) && protocols) {
            has_take_focus = client_protocols_contain(protocols, count, at->wm_take_focus);
            XFree(protocols);
        }
    }

    client_resolve_focus_model(has_input_hint, input_val, has_take_focus,
                               out_set_input, out_send_take_focus);
}

int client_send_take_focus(Display *dpy, Window win, Time timestamp) {
    if (!dpy || win == None) return 0;
    const ClientPropsAtoms *at = cp_atoms(dpy);
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.xclient.window = win;
    ev.xclient.message_type = at->wm_protocols;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = (long)at->wm_take_focus;
    ev.xclient.data.l[1] = (long)timestamp;
    return XSendEvent(dpy, win, False, NoEventMask, &ev) ? 1 : 0;
}
