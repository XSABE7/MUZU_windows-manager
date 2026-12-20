// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <stdlib.h>
#include <string.h>
#include <X11/Xatom.h>
#include "frame.h"
#include "actions.h"
#include "ewmh.h"
#include "workspace.h"

void wm_apply_client_border(WmState *st, const Client *c, int bw) {
    if (!st || !st->dpy || !c || c->win == None) return;
    Display *d = st->dpy;
    Window outer = client_outer_win(c);
    if (c->frame != None) {
        XSetWindowBorderWidth(d, c->win, 0);
    }
    if (c->is_fullscreen) {
        XSetWindowBorderWidth(d, outer, 0);
        return;
    }
    int clamped = (bw > 0) ? bw : 0;
    XSetWindowBorderWidth(d, outer, (unsigned int)clamped);
    if (clamped > 0) {
        XSetWindowBorder(d, outer, c->is_focused ? st->focus_border_pixel : st->unfocus_border_pixel);
    }
}

void wm_publish_titlebar_state(WmState *st) {
    if (!st || !st->dpy || st->root == None ||
        st->atoms.muzu_titlebar_state == None || st->atoms.utf8_string == None) {
        return;
    }
    int framed = 0;
    for (Client *curr = st->clients; curr; curr = curr->next) {
        if (curr->frame != None) framed++;
    }
    char buf[128];
    int len = titlebar_format_state(&st->tb_cfg, framed, buf, sizeof(buf));
    if (len > 0) {
        XChangeProperty(st->dpy, st->root, st->atoms.muzu_titlebar_state, st->atoms.utf8_string,
                        8, PropModeReplace, (const unsigned char *)buf, len);
    }
}

void wm_client_sync_geometry(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    Display *d = st->dpy;
    Window outer = client_outer_win(c);
    XMoveResizeWindow(d, outer, c->x, c->y, (unsigned int)c->width, (unsigned int)c->height);
    if (c->frame != None) {
        if (c->is_fullscreen) {
            XMoveResizeWindow(d, c->win, 0, 0, (unsigned int)c->width, (unsigned int)c->height);
        } else {
            int th = (c->titlebar_height > 0) ? c->titlebar_height : 0;
            int ch = c->height - th;
            if (ch < 10) ch = 10;
            XMoveResizeWindow(d, c->win, 0, th, (unsigned int)c->width, (unsigned int)ch);
            titlebar_draw(d, c, &st->tb_cfg);
        }
    }
}

void wm_send_synthetic_configure_notify(WmState *st, const Client *c) {
    if (!st || !st->dpy || !c || c->win == None) return;
    int cx = c->x;
    int cy = c->y;
    int cw = c->width;
    int ch = c->height;
    if (c->frame != None && !c->is_fullscreen) {
        int th = (c->titlebar_height > 0) ? c->titlebar_height : 0;
        cy += th;
        ch -= th;
        if (ch < 10) ch = 10;
    }
    XEvent ce;
    memset(&ce, 0, sizeof(ce));
    ce.type = ConfigureNotify;
    ce.xconfigure.display = st->dpy;
    ce.xconfigure.event = c->win;
    ce.xconfigure.window = c->win;
    ce.xconfigure.x = cx;
    ce.xconfigure.y = cy;
    ce.xconfigure.width = cw;
    ce.xconfigure.height = ch;
    ce.xconfigure.border_width = 0;
    ce.xconfigure.above = None;
    ce.xconfigure.override_redirect = False;
    XSendEvent(st->dpy, c->win, False, StructureNotifyMask, &ce);
}

void wm_clamp_floating_vertical(WmState *st, Client *c, int min_h) {
    if (!st || !c) return;
    LayoutConfig mon_cfg = st->cfg;
    wm_monitor_layout_for_client(st, c, &mon_cfg);
    int bw = (st->cfg.border_width > 0) ? st->cfg.border_width : 0;
    int wa_top = mon_cfg.mon_y + mon_cfg.top_inset;
    int wa_bottom = mon_cfg.mon_y + mon_cfg.screen_height - mon_cfg.bottom_inset - 2 * bw;
    int max_h = wa_bottom - wa_top;
    if (max_h < min_h) max_h = min_h;
    if (c->height < min_h) c->height = min_h;
    if (c->height > max_h) c->height = max_h;
    if (c->y + c->height > wa_bottom) {
        c->y = wa_bottom - c->height;
        if (c->y < wa_top) c->y = wa_top;
    }
}

void wm_client_attach_frame(WmState *st, Client *c) {
    if (!st || !st->dpy || !c || c->win == None || c->frame != None) return;
    if (!titlebar_should_frame_client(&st->tb_cfg, c)) return;

    Display *d = st->dpy;
    int th = st->tb_cfg.height;
    int bw = (st->cfg.border_width > 0) ? st->cfg.border_width : 0;

    if (c->mode == CLIENT_FLOATING && !c->is_maximized && !c->is_fullscreen) {
        c->height += th;
        wm_clamp_floating_vertical(st, c, th + 10);
    } else if (c->is_maximized && c->saved_mode == CLIENT_FLOATING) {
        LayoutConfig mon_cfg = st->cfg;
        wm_monitor_layout_for_client(st, c, &mon_cfg);
        int max_h = mon_cfg.screen_height - mon_cfg.top_inset - mon_cfg.bottom_inset - 2 * bw;
        if (max_h < th + 10) max_h = th + 10;
        c->saved_height += th;
        if (c->saved_height > max_h) c->saved_height = max_h;
    }

    int child_h = c->height - th;
    if (child_h < 10) child_h = 10;

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.background_pixel = BlackPixel(d, DefaultScreen(d));
    attrs.border_pixel = c->is_focused ? st->focus_border_pixel : st->unfocus_border_pixel;
    attrs.event_mask = NoEventMask;

    Window frame = XCreateWindow(d, st->root, c->x, c->y, (unsigned int)c->width, (unsigned int)c->height,
                                 (unsigned int)bw, CopyFromParent, InputOutput, CopyFromParent,
                                 CWBackPixel | CWBorderPixel | CWEventMask, &attrs);
    if (frame == None) return;

    c->frame = frame;
    c->titlebar_height = th;
    c->titlebar_hover_btn = -1;
    wm_grab_client_mod_buttons(d, frame);

    int visible = (!c->is_minimized && !c->ws_hidden);
    XGrabServer(d);
    XSelectInput(d, frame, NoEventMask);
    XSelectInput(d, st->root, ROOT_EVENT_MASK & ~SubstructureNotifyMask);
    XSelectInput(d, c->win, CLIENT_EVENT_MASK & ~StructureNotifyMask);
    XSetWindowBorderWidth(d, c->win, 0);
    XReparentWindow(d, c->win, frame, 0, th);
    XResizeWindow(d, c->win, (unsigned int)c->width, (unsigned int)child_h);
    XMapWindow(d, c->win);
    if (visible) {
        XMapWindow(d, frame);
    }
    XSync(d, False);
    XSelectInput(d, frame, FRAME_EVENT_MASK);
    XSelectInput(d, c->win, CLIENT_EVENT_MASK);
    XSelectInput(d, st->root, ROOT_EVENT_MASK);
    XUngrabServer(d);

    XWindowAttributes chk;
    if (!XGetWindowAttributes(d, c->win, &chk)) {
        wm_client_teardown(st, c->win);
        return;
    }

    wm_apply_client_border(st, c, st->cfg.border_width);
    ewmh_set_frame_extents(d, c->win, 0, 0, th, 0);
    if (visible) {
        titlebar_draw(d, c, &st->tb_cfg);
    }
    wm_send_synthetic_configure_notify(st, c);
}

void wm_client_detach_frame(WmState *st, Client *c, int restore_floating_height) {
    if (!st || !st->dpy || !c || c->frame == None) return;
    Display *d = st->dpy;
    Window frame = c->frame;
    int old_th = c->titlebar_height;

    titlebar_cleanup(c);
    if (st->tb_last_click_win == frame) {
        st->tb_last_click_win = None;
    }
    if (restore_floating_height) {
        if (c->is_fullscreen) {
            if (c->saved_fs_mode == CLIENT_FLOATING && !c->saved_fs_maximized) {
                int nh = c->saved_fs_h - old_th;
                if (nh < 10) nh = 10;
                c->saved_fs_h = nh;
            } else if (c->saved_fs_maximized && c->saved_mode == CLIENT_FLOATING) {
                int nh = c->saved_height - old_th;
                if (nh < 10) nh = 10;
                c->saved_height = nh;
            }
        } else if (c->is_maximized) {
            if (c->saved_mode == CLIENT_FLOATING) {
                int nh = c->saved_height - old_th;
                if (nh < 10) nh = 10;
                c->saved_height = nh;
            }
        } else if (c->mode == CLIENT_FLOATING) {
            int nh = c->height - old_th;
            if (nh < 10) nh = 10;
            c->height = nh;
        }
    }

    int visible = (!c->is_minimized && !c->ws_hidden);
    XGrabServer(d);
    XSelectInput(d, frame, NoEventMask);
    XSelectInput(d, st->root, ROOT_EVENT_MASK & ~SubstructureNotifyMask);
    XSelectInput(d, c->win, CLIENT_EVENT_MASK & ~StructureNotifyMask);
    if (!visible) {
        XUnmapWindow(d, c->win);
    }
    XReparentWindow(d, c->win, st->root, c->x, c->y);
    XResizeWindow(d, c->win, (unsigned int)c->width, (unsigned int)c->height);
    if (visible) {
        XMapWindow(d, c->win);
    }
    XDestroyWindow(d, frame);
    c->frame = None;
    c->titlebar_height = 0;
    c->titlebar_hover_btn = -1;
    XSync(d, False);
    XSelectInput(d, c->win, CLIENT_EVENT_MASK);
    XSelectInput(d, st->root, ROOT_EVENT_MASK);
    XUngrabServer(d);

    wm_apply_client_border(st, c, st->current_border_width);
    ewmh_set_frame_extents(d, c->win, 0, 0, 0, 0);
    workspace_set_slide_hint(d, c->win, NULL);
    wm_send_synthetic_configure_notify(st, c);
}

void wm_reload_titlebar_config(WmState *st) {
    if (!st || !st->dpy || st->root == None) return;
    TitlebarConfig next_cfg;
    titlebar_config_init_defaults(&next_cfg);

    if (st->atoms.muzu_titlebar_config != None) {
        Atom rt = None;
        int rf = 0;
        unsigned long rn = 0, ra = 0;
        unsigned char *rd = NULL;
        if (XGetWindowProperty(st->dpy, st->root, st->atoms.muzu_titlebar_config, 0,
                               TITLEBAR_CONFIG_MAX_BYTES / 4, False, AnyPropertyType,
                               &rt, &rf, &rn, &ra, &rd) == Success && rd) {
            if (rf == 8 && (rt == st->atoms.utf8_string || rt == XA_STRING)) {
                size_t cap = (rn < TITLEBAR_CONFIG_MAX_BYTES) ? rn : TITLEBAR_CONFIG_MAX_BYTES;
                char *copy = malloc(cap + 1);
                if (copy) {
                    memcpy(copy, rd, cap);
                    copy[cap] = '\0';
                    titlebar_config_parse(copy, &next_cfg);
                    free(copy);
                }
            }
            XFree(rd);
        }
    }

    st->tb_cfg = next_cfg;

    Client *curr = st->clients;
    while (curr) {
        Client *next = curr->next;
        if (st->tb_cfg.enabled) {
            if (curr->frame == None) {
                if (titlebar_should_frame_client(&st->tb_cfg, curr)) {
                    wm_client_attach_frame(st, curr);
                }
            } else if (!curr->is_fullscreen) {
                if (curr->titlebar_height != st->tb_cfg.height) {
                    int delta = st->tb_cfg.height - curr->titlebar_height;
                    curr->titlebar_height = st->tb_cfg.height;
                    if (curr->mode == CLIENT_FLOATING && !curr->is_maximized) {
                        curr->height += delta;
                        wm_clamp_floating_vertical(st, curr, curr->titlebar_height + 10);
                    } else if (curr->is_maximized && curr->saved_mode == CLIENT_FLOATING) {
                        curr->saved_height += delta;
                        if (curr->saved_height < curr->titlebar_height + 10) {
                            curr->saved_height = curr->titlebar_height + 10;
                        }
                    }
                    ewmh_set_frame_extents(st->dpy, curr->win, 0, 0, curr->titlebar_height, 0);
                    wm_client_sync_geometry(st, curr);
                    wm_send_synthetic_configure_notify(st, curr);
                } else {
                    titlebar_draw(st->dpy, curr, &st->tb_cfg);
                }
            } else if (curr->titlebar_height != st->tb_cfg.height) {
                int delta = st->tb_cfg.height - curr->titlebar_height;
                curr->titlebar_height = st->tb_cfg.height;
                if (curr->saved_fs_mode == CLIENT_FLOATING && !curr->saved_fs_maximized) {
                    curr->saved_fs_h += delta;
                    if (curr->saved_fs_h < curr->titlebar_height + 10) {
                        curr->saved_fs_h = curr->titlebar_height + 10;
                    }
                } else if (curr->saved_fs_maximized && curr->saved_mode == CLIENT_FLOATING) {
                    curr->saved_height += delta;
                    if (curr->saved_height < curr->titlebar_height + 10) {
                        curr->saved_height = curr->titlebar_height + 10;
                    }
                }
            }
        } else {
            if (curr->frame != None) {
                wm_client_detach_frame(st, curr, 1);
            }
        }
        curr = next;
    }

    wm_reflow_all(st);
    wm_publish_titlebar_state(st);
}
