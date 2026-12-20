// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_WORKSPACE_H
#define MUZU_WORKSPACE_H

#include <X11/Xlib.h>
#include "wm.h"

#define DEFAULT_WORKSPACE_COUNT 4
#define MAX_WORKSPACE_COUNT 10
#define WORKSPACE_ALL 0xFFFFFFFFUL

// Return ws if 0 <= ws < num_ws, otherwise -1
int workspace_clamp_index(int ws, int num_ws);

// Publish _NET_NUMBER_OF_DESKTOPS and _NET_CURRENT_DESKTOP on root
void workspace_publish_ewmh(Display *dpy, Window root, int num_ws, int current_ws);

// Publish _NET_WM_DESKTOP on a client window
void workspace_set_client_desktop(Display *dpy, Window win, int ws);

// Publish _NET_WM_DESKTOP as WORKSPACE_ALL when sticky, else fallback_ws
void workspace_set_client_sticky(Display *dpy, Window win, int is_sticky, int fallback_ws);

// Return _MUZU_WS_SLIDE direction string for workspace switch, or NULL if invalid/no-op
const char *workspace_slide_hint(int old_ws, int target_ws, int is_incoming);

// Set (or delete when hint is NULL/empty) _MUZU_WS_SLIDE on win
void workspace_set_slide_hint(Display *dpy, Window win, const char *hint);

// Switch active workspace, hiding inactive-workspace clients and showing target-workspace clients
int workspace_switch(Display *dpy, Window root, Client *clients, LayoutConfig *cfg,
                     int target_ws, int num_ws, Client **out_focus);

// Move a single client to target_ws, hiding it if target_ws != cfg->current_workspace
int workspace_move_client(Display *dpy, Client *c, Client *clients, LayoutConfig *cfg,
                          int target_ws, int num_ws, Client **out_focus);

#endif /* MUZU_WORKSPACE_H */
