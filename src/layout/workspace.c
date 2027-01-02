// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdio.h>
#include <string.h>
#include <X11/Xatom.h>
#include "workspace.h"

typedef struct {
    Display *dpy;
    Atom net_num_desktops;
    Atom net_cur_desktop;
    Atom net_wm_desktop;
    Atom net_desktop_viewport;
    Atom net_desktop_names;
    Atom utf8_string;
    Atom muzu_ws_slide;
    Atom muzu_anim_hint;
} WorkspaceAtoms;

static WorkspaceAtoms g_ws_atoms;

static const WorkspaceAtoms *ws_atoms(Display *dpy) {
    if (g_ws_atoms.dpy != dpy) {
        g_ws_atoms.dpy = dpy;
        g_ws_atoms.net_num_desktops = XInternAtom(dpy, "_NET_NUMBER_OF_DESKTOPS", False);
        g_ws_atoms.net_cur_desktop = XInternAtom(dpy, "_NET_CURRENT_DESKTOP", False);
        g_ws_atoms.net_wm_desktop = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
        g_ws_atoms.net_desktop_viewport = XInternAtom(dpy, "_NET_DESKTOP_VIEWPORT", False);
        g_ws_atoms.net_desktop_names = XInternAtom(dpy, "_NET_DESKTOP_NAMES", False);
        g_ws_atoms.utf8_string = XInternAtom(dpy, "UTF8_STRING", False);
        g_ws_atoms.muzu_ws_slide = XInternAtom(dpy, "_MUZU_WS_SLIDE", False);
        g_ws_atoms.muzu_anim_hint = XInternAtom(dpy, "_MUZU_ANIM_HINT", False);
    }
    return &g_ws_atoms;
}

int workspace_clamp_index(int ws, int num_ws) {
    if (num_ws <= 0 || ws < 0 || ws >= num_ws) return -1;
    return ws;
}

int workspace_format_desktop_names(int num_ws, char *out, int out_size) {
    if (num_ws <= 0 || !out || out_size <= 0) return 0;
    if (num_ws > MAX_WORKSPACE_COUNT) num_ws = MAX_WORKSPACE_COUNT;
    int pos = 0;
    for (int i = 0; i < num_ws; i++) {
        char label[16];
        int len = snprintf(label, sizeof(label), "%d", i + 1);
        if (len <= 0 || pos + len + 1 > out_size) break;
        memcpy(out + pos, label, (size_t)len);
        pos += len;
        out[pos++] = '\0';
    }
    return pos;
}

void workspace_publish_ewmh(Display *dpy, Window root, int num_ws, int current_ws) {
    if (!dpy || root == None || num_ws <= 0) return;

    const WorkspaceAtoms *at = ws_atoms(dpy);
    int eff_ws = (num_ws <= MAX_WORKSPACE_COUNT) ? num_ws : MAX_WORKSPACE_COUNT;
    unsigned long n = (unsigned long)eff_ws;
    unsigned long cur = (unsigned long)(current_ws >= 0 && current_ws < eff_ws ? current_ws : 0);

    XChangeProperty(dpy, root, at->net_num_desktops, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)&n, 1);
    XChangeProperty(dpy, root, at->net_cur_desktop, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)&cur, 1);

    unsigned long viewports[MAX_WORKSPACE_COUNT * 2];
    memset(viewports, 0, sizeof(viewports));
    XChangeProperty(dpy, root, at->net_desktop_viewport, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)viewports, eff_ws * 2);

    char names_buf[MAX_WORKSPACE_COUNT * 16];
    int names_len = workspace_format_desktop_names(eff_ws, names_buf, (int)sizeof(names_buf));
    if (names_len > 0) {
        XChangeProperty(dpy, root, at->net_desktop_names, at->utf8_string, 8,
                        PropModeReplace, (unsigned char *)names_buf, names_len);
    }
}

void workspace_set_client_sticky(Display *dpy, Window win, int is_sticky, int fallback_ws) {
    if (!dpy || win == None) return;
    const WorkspaceAtoms *at = ws_atoms(dpy);
    unsigned long val = is_sticky ? WORKSPACE_ALL
                                  : (unsigned long)(fallback_ws >= 0 ? fallback_ws : 0);
    XChangeProperty(dpy, win, at->net_wm_desktop, XA_CARDINAL, 32,
                    PropModeReplace, (unsigned char *)&val, 1);
}

const char *workspace_slide_hint(int old_ws, int target_ws, int is_incoming) {
    if (old_ws < 0 || target_ws < 0 || old_ws == target_ws) return NULL;
    if (target_ws > old_ws) {
        return is_incoming ? "slide_in_right" : "slide_out_left";
    }
    return is_incoming ? "slide_in_left" : "slide_out_right";
}

void workspace_set_anim_hint(Display *dpy, Window win, const char *hint) {
    if (!dpy || win == None) return;
    const WorkspaceAtoms *at = ws_atoms(dpy);
    if (!hint || hint[0] == '\0') {
        XDeleteProperty(dpy, win, at->muzu_anim_hint);
    } else {
        XChangeProperty(dpy, win, at->muzu_anim_hint, XA_STRING, 8, PropModeReplace,
                        (const unsigned char *)hint, (int)strlen(hint));
    }
}

void workspace_set_slide_hint(Display *dpy, Window win, const char *hint) {
    if (!dpy || win == None) return;
    const WorkspaceAtoms *at = ws_atoms(dpy);
    if (!hint || hint[0] == '\0') {
        XDeleteProperty(dpy, win, at->muzu_ws_slide);
    } else {
        XDeleteProperty(dpy, win, at->muzu_anim_hint);
        XChangeProperty(dpy, win, at->muzu_ws_slide, XA_STRING, 8, PropModeReplace,
                        (const unsigned char *)hint, (int)strlen(hint));
    }
}

static void map_client_windows(Display *dpy, Client *c) {
    if (!dpy || !c || c->win == None) return;
    XMapWindow(dpy, client_outer_win(c));
}

static void unmap_client_windows(Display *dpy, Client *c) {
    if (!dpy || !c || c->win == None) return;
    c->ignore_unmap++;
    XUnmapWindow(dpy, client_outer_win(c));
}

int workspace_switch(Display *dpy, Window root, Client *clients, LayoutConfig *cfg,
                     int target_ws, int num_ws, Client **out_focus) {
    if (!cfg) return 0;
    if (workspace_clamp_index(target_ws, num_ws) < 0) return 0;
    if (target_ws == cfg->current_workspace) return 0;

    int old_ws = cfg->current_workspace;
    cfg->current_workspace = target_ws;
    const char *in_hint = workspace_slide_hint(old_ws, target_ws, 1);
    const char *out_hint = workspace_slide_hint(old_ws, target_ws, 0);

    Client *first_visible = NULL;
    Client *first_sticky = NULL;
    for (Client *c = clients; c; c = c->next) {
        if (c->workspace == target_ws || c->is_sticky) {
            c->ws_hidden = 0;
            if (!c->is_minimized && !c->hidden_by_show_desktop) {
                if (!c->is_sticky) {
                    workspace_set_slide_hint(dpy, client_outer_win(c), in_hint);
                } else {
                    workspace_set_anim_hint(dpy, client_outer_win(c), NULL);
                }
                map_client_windows(dpy, c);
                if (c->workspace == target_ws && !c->is_sticky) {
                    if (!first_visible) first_visible = c;
                } else if (!first_sticky) {
                    first_sticky = c;
                }
            } else {
                workspace_set_anim_hint(dpy, client_outer_win(c), NULL);
            }
        } else {
            c->ws_hidden = 1;
            if (!c->is_minimized && !c->hidden_by_show_desktop) {
                workspace_set_slide_hint(dpy, client_outer_win(c), out_hint);
                unmap_client_windows(dpy, c);
            } else {
                workspace_set_anim_hint(dpy, client_outer_win(c), NULL);
            }
        }
    }

    if (!first_visible) first_visible = first_sticky;

    if (dpy && root != None) {
        workspace_publish_ewmh(dpy, root, num_ws, target_ws);
    }
    if (out_focus) *out_focus = first_visible;
    return 1;
}

int workspace_move_client(Display *dpy, Client *c, Client *clients, LayoutConfig *cfg,
                          int target_ws, int num_ws, Client **out_focus) {
    if (!c || !cfg) return 0;
    if (workspace_clamp_index(target_ws, num_ws) < 0) return 0;
    if (c->workspace == target_ws) return 0;

    c->workspace = target_ws;
    workspace_set_client_sticky(dpy, c->win, c->is_sticky, target_ws);
    workspace_set_anim_hint(dpy, client_outer_win(c), NULL);

    Client *next_focus = NULL;
    if (c->is_sticky) {
        c->ws_hidden = 0;
        if (!c->is_minimized && !c->hidden_by_show_desktop) {
            workspace_set_slide_hint(dpy, client_outer_win(c), NULL);
            map_client_windows(dpy, c);
        }
        next_focus = c;
    } else if (target_ws != cfg->current_workspace) {
        c->ws_hidden = 1;
        if (!c->is_minimized && !c->hidden_by_show_desktop) {
            workspace_set_slide_hint(dpy, client_outer_win(c), NULL);
            unmap_client_windows(dpy, c);
        }
        for (Client *curr = clients; curr; curr = curr->next) {
            if (curr != c && !curr->is_minimized && !curr->hidden_by_show_desktop &&
                (curr->workspace == cfg->current_workspace || curr->is_sticky)) {
                next_focus = curr;
                break;
            }
        }
    } else {
        c->ws_hidden = 0;
        if (!c->is_minimized && !c->hidden_by_show_desktop) {
            workspace_set_slide_hint(dpy, client_outer_win(c), NULL);
            map_client_windows(dpy, c);
        }
        next_focus = c;
    }

    if (out_focus) *out_focus = next_focus;
    return 1;
}
// how this shit just 188?? and alttab 591 mom?