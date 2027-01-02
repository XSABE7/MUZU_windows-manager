#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>

#include "frame.h"
#include "wm.h"
#include "wm_state.h"

int main(void) {
    // 1. Inner <-> outer geometry round-trip
    int ox = 0, oy = 0, ow = 0, oh = 0;
    frame_inner_to_outer(80, 60, 400, 300, 1, 1, 22, 5, &ox, &oy, &ow, &oh);
    assert(ox == 79 && oy == 38 && ow == 402 && oh == 327);
    int ix = 0, iy = 0, iw = 0, ih = 0;
    frame_outer_to_inner(ox, oy, ow, oh, 1, 1, 22, 5, &ix, &iy, &iw, &ih);
    assert(ix == 80 && iy == 60 && iw == 400 && ih == 300);

    // 2. client_outer_win
    Client c_plain = {0};
    c_plain.win = 100;
    assert(client_outer_win(&c_plain) == 100);
    c_plain.frame = 200;
    assert(client_outer_win(&c_plain) == 200);
    assert(client_outer_win(NULL) == None);

    // 3. Button hit & resize dir hit
    c_plain.plate = 201;
    c_plain.title_win = 202;
    c_plain.label = 203;
    c_plain.icon = 204;
    c_plain.btn_desk = 211;
    c_plain.btn_shade = 217;
    c_plain.btn_iconify = 205;
    c_plain.btn_max = 206;
    c_plain.btn_close = 207;
    c_plain.title_sep = 212;
    c_plain.cb_top = 213;
    c_plain.cb_bottom = 214;
    c_plain.cb_left = 215;
    c_plain.cb_right = 216;
    c_plain.handle = 208;
    c_plain.left_grip = 209;
    c_plain.right_grip = 210;
    c_plain.can_resize = 1;

    assert(frame_hit_button(&c_plain, 211) == FRAME_BTN_DESK);
    assert(frame_hit_button(&c_plain, 217) == FRAME_BTN_SHADE);
    assert(frame_hit_button(&c_plain, 205) == FRAME_BTN_ICONIFY);
    assert(frame_hit_button(&c_plain, 206) == FRAME_BTN_MAX);
    assert(frame_hit_button(&c_plain, 207) == FRAME_BTN_CLOSE);
    assert(frame_hit_button(&c_plain, 202) == FRAME_BTN_NONE);
    assert(frame_hit_resize_dir(&c_plain, 208, 0, 0) == WM_MOVERESIZE_SIZE_BOTTOM);
    assert(frame_hit_resize_dir(&c_plain, 209, 0, 0) == WM_MOVERESIZE_SIZE_BOTTOMLEFT);
    assert(frame_hit_resize_dir(&c_plain, 210, 0, 0) == WM_MOVERESIZE_SIZE_BOTTOMRIGHT);
    assert(frame_hit_resize_dir(&c_plain, 202, 0, 0) == -1);

    // 4. client_find_by_any matches every frame subwindow
    Client *head = NULL;
    client_add(&head, 500, CLIENT_FLOATING);
    Client *fc = client_find(head, 500);
    fc->frame = 600; fc->plate = 601; fc->title_win = 602; fc->label = 603; fc->icon = 604;
    fc->btn_iconify = 605; fc->btn_max = 606; fc->btn_close = 607;
    fc->handle = 608; fc->left_grip = 609; fc->right_grip = 610;
    fc->btn_desk = 611; fc->title_sep = 612;
    fc->cb_top = 613; fc->cb_bottom = 614; fc->cb_left = 615; fc->cb_right = 616;
    fc->btn_shade = 617;
    for (Window w = 600; w <= 617; w++) {
        assert(client_find_by_any(head, w) == fc);
    }
    assert(client_find_by_any(head, 500) == fc);
    assert(client_find_by_any(head, 999) == NULL);
    client_remove(&head, 500);

    // 5. Extents & live Xvfb reparent/destroy round-trip
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    RrInstance *inst = RrInstanceNew(dpy, scr);
    assert(inst != NULL);
    RrFont *fa = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_BOLD, RR_FONTSLANT_NORMAL);
    RrFont *fi = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    RrTheme *theme = RrThemeNew(inst, "Clearlooks-3.4", TRUE, fa, fi, fa, fi, fa, fi);
    assert(theme != NULL);

    int l = 99, r = 99, t = 99, b = 99;
    frame_compute_extents(theme, 1, 0, 0, 0, &l, &r, &t, &b);
    assert(l == 0 && r == 0 && t == 0 && b == 0);
    frame_compute_extents(theme, 1, 1, 0, 1, &l, &r, &t, &b);
    assert(l == 0 && r == 0 && t == 0 && b == 0);
    frame_compute_extents(theme, 1, 0, 0, 1, &l, &r, &t, &b);
    assert(t > 0 && l >= 0 && r >= 0 && b >= 0);
    int ml = 0, mr = 0, mt = 0, mb = 0;
    frame_compute_extents(theme, 0, 0, 0, 1, &ml, &mr, &mt, &mb);
    assert(mb <= b);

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

    Display *client_dpy = XOpenDisplay(NULL);
    assert(client_dpy != NULL);
    Window win = XCreateSimpleWindow(client_dpy, DefaultRootWindow(client_dpy), 80, 60, 400, 300, 0, 0, 0);
    XSync(client_dpy, False);
    XSync(dpy, False);
    client_add(&st.clients, win, CLIENT_FLOATING);
    Client *c = client_find(st.clients, win);
    c->x = 80;
    c->y = 60;
    c->width = 400 + l + r;
    c->height = 300 + t + b;
    c->can_resize = 1;
    c->can_fullscreen = 1;

    frame_create(&st, c);
    XSync(dpy, False);
    assert(c->frame != None && c->plate != None);
    assert(c->ignore_unmap == 0);
    assert(client_outer_win(c) == c->frame);

    Window rr = None, parent = None, *ch = NULL;
    unsigned int nc = 0;
    assert(XQueryTree(dpy, win, &rr, &parent, &ch, &nc) && parent == c->plate);
    if (ch) XFree(ch);
    assert(XQueryTree(dpy, c->plate, &rr, &parent, &ch, &nc) && parent == c->frame);
    if (ch) XFree(ch);

    XWindowAttributes wa;
    assert(XGetWindowAttributes(dpy, win, &wa));
    assert(wa.width == 400 && wa.height == 300);

    // Shaded height helper matches fb + title_height + fb
    int th_fb = (theme->fbwidth > 0) ? theme->fbwidth : 0;
    int th_h = (theme->title_height > 0) ? theme->title_height : 20;
    int expected_shaded_h = th_fb + th_h + th_fb;
    assert(frame_shaded_height(theme) == expected_shaded_h);
    assert(frame_shaded_height(NULL) == 0);

    // Under default title_layout "NLIMC", btn_shade is unmapped
    XWindowAttributes swa, fwa, pwa;
    assert(c->btn_shade != None);
    assert(XGetWindowAttributes(dpy, c->btn_shade, &swa) && swa.map_state == IsUnmapped);

    // Under "NLIMSC", btn_shade is mapped inside title_win
    strcpy(st.title_layout, "NLIMSC");
    frame_layout_subwindows(&st, c);
    XSync(dpy, False);
    assert(XGetWindowAttributes(dpy, c->btn_shade, &swa) && swa.map_state != IsUnmapped);
    assert(XQueryTree(dpy, c->btn_shade, &rr, &parent, &ch, &nc) && parent == c->title_win);
    if (ch) XFree(ch);

    // Shading collapses frame height, hides plate, keeps c->win alive/reparented
    XMapWindow(dpy, win);
    XMapWindow(dpy, c->frame);
    XSync(dpy, False);
    int orig_h = c->height;
    c->saved_shade_h = orig_h;
    c->is_shaded = 1;
    frame_layout_subwindows(&st, c);
    XSync(dpy, False);
    assert(XGetWindowAttributes(dpy, c->frame, &fwa) && fwa.height == expected_shaded_h);
    assert(XGetWindowAttributes(dpy, c->plate, &pwa) && pwa.map_state == IsUnmapped);
    assert(XQueryTree(dpy, win, &rr, &parent, &ch, &nc) && parent == c->plate);
    if (ch) XFree(ch);
    assert(XGetWindowAttributes(dpy, win, &wa) && wa.map_state != IsUnmapped && wa.height == 300);

    // Entering fullscreen while shaded expands to fullscreen height without overwriting saved_shade_h
    c->height = 720;
    frame_set_fullscreen(&st, c, 1);
    XSync(dpy, False);
    assert(c->is_fullscreen == 1);
    assert(c->saved_shade_h == orig_h);
    assert(XGetWindowAttributes(dpy, c->frame, &fwa) && fwa.height == 720);
    assert(XGetWindowAttributes(dpy, c->plate, &pwa) && pwa.map_state != IsUnmapped);
    assert(c->frame_l == 0 && c->frame_r == 0 && c->frame_t == 0 && c->frame_b == 0);

    // Exiting fullscreen restores shaded height cleanly without overwriting saved_shade_h
    c->height = orig_h;
    frame_set_fullscreen(&st, c, 0);
    XSync(dpy, False);
    assert(c->is_fullscreen == 0);
    assert(c->is_shaded == 1);
    assert(c->saved_shade_h == orig_h);
    assert(XGetWindowAttributes(dpy, c->frame, &fwa) && fwa.height == expected_shaded_h);
    assert(XGetWindowAttributes(dpy, c->plate, &pwa) && pwa.map_state == IsUnmapped);

    // Unshading restores exact saved_shade_h and remaps plate
    c->is_shaded = 0;
    c->height = c->saved_shade_h;
    frame_layout_subwindows(&st, c);
    XSync(dpy, False);
    assert(XGetWindowAttributes(dpy, c->frame, &fwa) && fwa.height == orig_h);
    assert(XGetWindowAttributes(dpy, c->plate, &pwa) && pwa.map_state != IsUnmapped);

    // Restore default layout and verify fullscreen collapses extents to [0,0,0,0]
    strcpy(st.title_layout, "NLIMC");
    frame_set_fullscreen(&st, c, 1);
    XSync(dpy, False);
    assert(c->frame_l == 0 && c->frame_r == 0 && c->frame_t == 0 && c->frame_b == 0);
    frame_set_fullscreen(&st, c, 0);
    XSync(dpy, False);
    assert(c->frame_t == t);

    // Destroy frame cleanly reparents client back to root
    frame_destroy(&st, c, 1);
    XSync(dpy, False);
    assert(c->frame == None && c->plate == None);
    assert(XQueryTree(dpy, win, &rr, &parent, &ch, &nc) && parent == root);
    if (ch) XFree(ch);
    assert(XGetWindowAttributes(dpy, win, &wa));
    assert(wa.x == 80 + l && wa.y == 60 + t);

    XDestroyWindow(client_dpy, win);
    XCloseDisplay(client_dpy);
    client_remove(&st.clients, win);
    RrThemeFree(theme);
    RrFontClose(fa);
    RrFontClose(fi);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_frame passed!\n");
    return 0;
}
