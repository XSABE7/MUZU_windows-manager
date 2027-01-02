#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "frame.h"
#include "framerender.h"
#include "wm.h"
#include "wm_state.h"

static int image_has_variation(Display *dpy, Window win, int w, int h) {
    XImage *img = XGetImage(dpy, win, 0, 0, (unsigned int)w, (unsigned int)h, AllPlanes, ZPixmap);
    if (!img) return 0;
    unsigned long first = XGetPixel(img, 0, 0);
    int varied = 0;
    for (int y = 0; y < h && !varied; y++) {
        for (int x = 0; x < w; x++) {
            if (XGetPixel(img, x, y) != first) {
                varied = 1;
                break;
            }
        }
    }
    XDestroyImage(img);
    return varied;
}

int main(void) {
    // 1. Live Xvfb frame render with Thai UTF-8 title & raw ARGB32 icon
    Display *dpy = XOpenDisplay(NULL);
    Display *client_dpy = XOpenDisplay(NULL);
    assert(dpy != NULL && client_dpy != NULL);
    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    RrInstance *inst = RrInstanceNew(dpy, scr);
    assert(inst != NULL);
    RrFont *fa = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_BOLD, RR_FONTSLANT_NORMAL);
    RrFont *fi = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    RrTheme *theme = RrThemeNew(inst, "Clearlooks-3.4", TRUE, fa, fi, fa, fi, fa, fi);
    assert(theme != NULL);

    WmState st;
    memset(&st, 0, sizeof(st));
    st.dpy = dpy;
    st.root = root;
    st.screen = scr;
    st.rr_inst = inst;
    st.ob_theme = theme;
    st.ob_font_active = fa;
    st.ob_font_inactive = fi;
    strcpy(st.title_layout, "NLIMC");

    Window win = XCreateSimpleWindow(client_dpy, DefaultRootWindow(client_dpy), 40, 40, 400, 260, 0, 0, 0);
    XSync(client_dpy, False);
    XSync(dpy, False);

    int l = 0, r_ext = 0, t = 0, b_ext = 0;
    frame_compute_extents(theme, 1, 0, 0, 1, &l, &r_ext, &t, &b_ext);
    client_add(&st.clients, win, CLIENT_FLOATING);
    Client *c = client_find(st.clients, win);
    c->x = 40;
    c->y = 40;
    c->width = 400 + l + r_ext;
    c->height = 260 + t + b_ext;
    c->can_resize = 1;
    c->can_fullscreen = 1;
    c->mwm_funcs = 0x1FU;
    c->is_focused = 1;
    snprintf(c->title, sizeof(c->title), "%s", "ทดสอบ กิ่งก้าน ภาษาไทย");

    uint32_t *icon = malloc(16 * 16 * sizeof(uint32_t));
    assert(icon != NULL);
    for (int i = 0; i < 16 * 16; i++) icon[i] = 0xFF3399E6u;
    c->icon_data = icon;
    c->icon_w = 16;
    c->icon_h = 16;

    frame_create(&st, c);
    frame_render(&st, c);
    XMapWindow(dpy, c->frame);
    XSync(dpy, False);

    XWindowAttributes lwa, cwa;
    assert(XGetWindowAttributes(dpy, c->label, &lwa) && lwa.width > 10 && lwa.height > 10);
    assert(XGetWindowAttributes(dpy, c->btn_close, &cwa) && cwa.width > 4 && cwa.height > 4);
    assert(image_has_variation(dpy, c->label, lwa.width, lwa.height) == 1);
    assert(image_has_variation(dpy, c->btn_close, cwa.width, cwa.height) == 1);

    // Unfocused + hover + pressed + disabled button renders cleanly without error
    c->is_focused = 0;
    c->hover_btn = FRAME_BTN_CLOSE;
    frame_render_button(&st, c, FRAME_BTN_CLOSE);
    c->pressed_btn = FRAME_BTN_MAX;
    frame_render_button(&st, c, FRAME_BTN_MAX);
    c->mwm_funcs = 0;
    frame_render(&st, c);
    XSync(dpy, False);

    frame_destroy(&st, c, 1);
    XSync(dpy, False);
    XDestroyWindow(client_dpy, win);
    client_remove(&st.clients, win);

    // 3. Parent-relative theme (Onyx): wide vs narrow unfocused hover, client.padding, title_sep, and D (sticky) button
    RrTheme *onyx = RrThemeNew(inst, "Onyx", FALSE, fa, fi, fa, fi, fa, fi);
    assert(onyx != NULL);
    st.ob_theme = onyx;
    strcpy(st.title_layout, "DNLIMC");
    assert(onyx->a_unfocused_title != NULL);
    assert(onyx->cbwidthx == 1 && onyx->cbwidthy == 1);
    int ol = 0, or_e = 0, ot = 0, ob = 0;
    frame_compute_extents(onyx, 1, 0, 0, 1, &ol, &or_e, &ot, &ob);
    assert(ol == onyx->fbwidth + onyx->cbwidthx);

    Window w_wide = XCreateSimpleWindow(client_dpy, DefaultRootWindow(client_dpy), 10, 10, 700, 180, 0, 0, 0);
    Window w_nar = XCreateSimpleWindow(client_dpy, DefaultRootWindow(client_dpy), 20, 20, 180, 120, 0, 0, 0);
    XSync(client_dpy, False);
    XSync(dpy, False);
    client_add(&st.clients, w_wide, CLIENT_FLOATING);
    client_add(&st.clients, w_nar, CLIENT_FLOATING);
    Client *cw = client_find(st.clients, w_wide);
    Client *cn = client_find(st.clients, w_nar);
    cw->x = 10; cw->y = 10; cw->width = 700 + ol + or_e; cw->height = 180 + ot + ob;
    cw->can_resize = 1; cw->can_fullscreen = 1; cw->mwm_funcs = 0x1FU; cw->is_focused = 0;
    snprintf(cw->title, sizeof(cw->title), "%s", "Wide Onyx Window");
    cn->x = 20; cn->y = 20; cn->width = 180 + ol + or_e; cn->height = 120 + ot + ob;
    cn->can_resize = 1; cn->can_fullscreen = 1; cn->mwm_funcs = 0x1FU; cn->is_focused = 0;
    snprintf(cn->title, sizeof(cn->title), "%s", "Narrow");

    frame_create(&st, cw);
    frame_create(&st, cn);
    frame_render(&st, cw);
    frame_render(&st, cn);
    XMapWindow(dpy, cw->frame);
    XMapWindow(dpy, cn->frame);
    XSync(dpy, False);

    // Narrow window rendered last; now hover close button on WIDE unfocused window
    assert(onyx->a_unfocused_title->w < 300);
    cw->hover_btn = FRAME_BTN_CLOSE;
    frame_render_button(&st, cw, FRAME_BTN_CLOSE);
    XSync(dpy, False);
    XWindowAttributes wbwa;
    assert(XGetWindowAttributes(dpy, cw->btn_close, &wbwa) && wbwa.width > 4);
    assert(onyx->a_unfocused_title->w >= 650);
    assert(image_has_variation(dpy, cw->btn_close, wbwa.width, wbwa.height) == 1);

    // Right grip on Onyx must not crash or read uninitialized heap pixels
    frame_render(&st, cn);
    XSync(dpy, False);

    // Shade button ('S') renders in normal, hover, pressed, and toggled shaded states
    strcpy(st.title_layout, "NLIMSC");
    cw->is_focused = 1;
    cw->hover_btn = FRAME_BTN_NONE;
    cw->pressed_btn = FRAME_BTN_NONE;
    cw->is_shaded = 0;
    frame_layout_subwindows(&st, cw);
    frame_render(&st, cw);
    XSync(dpy, False);
    XWindowAttributes shade_wa;
    assert(cw->btn_shade != None);
    assert(XGetWindowAttributes(dpy, cw->btn_shade, &shade_wa) &&
           shade_wa.map_state != IsUnmapped && shade_wa.width > 4 && shade_wa.height > 4);
    assert(image_has_variation(dpy, cw->btn_shade, shade_wa.width, shade_wa.height) == 1);
    cw->hover_btn = FRAME_BTN_SHADE;
    frame_render_button(&st, cw, FRAME_BTN_SHADE);
    cw->pressed_btn = FRAME_BTN_SHADE;
    cw->is_shaded = 1;
    frame_render_button(&st, cw, FRAME_BTN_SHADE);
    cw->hover_btn = FRAME_BTN_NONE;
    cw->pressed_btn = FRAME_BTN_NONE;
    frame_layout_subwindows(&st, cw);
    frame_render(&st, cw);
    XSync(dpy, False);
    assert(image_has_variation(dpy, cw->btn_shade, shade_wa.width, shade_wa.height) == 1);

    frame_destroy(&st, cn, 1);
    frame_destroy(&st, cw, 1);
    XSync(dpy, False);
    XDestroyWindow(client_dpy, w_nar);
    XDestroyWindow(client_dpy, w_wide);
    client_remove(&st.clients, w_nar);
    client_remove(&st.clients, w_wide);
    XCloseDisplay(client_dpy);
    RrThemeFree(onyx);
    RrThemeFree(theme);
    RrFontClose(fa);
    RrFontClose(fi);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_framerender passed!\n");
    return 0;
}
