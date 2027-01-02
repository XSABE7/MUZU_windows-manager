// this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include "client_props.h"

int main(void) {
    printf("Running test_client_props...\n");

    // Test 1: Helper protocol matching logic
    Atom test_protocols[] = { 10, 20, 30, 40 };
    assert(client_protocols_contain(test_protocols, 4, 30) == 1);
    assert(client_protocols_contain(test_protocols, 4, 99) == 0);
    assert(client_protocols_contain(NULL, 0, 30) == 0);

    // Test 2: Safe title truncation and fallback
    char title_buf[32];
    client_sanitize_title(title_buf, sizeof(title_buf), "Normal Title");
    assert(strcmp(title_buf, "Normal Title") == 0);

    // Empty or NULL string should fallback to default
    client_sanitize_title(title_buf, sizeof(title_buf), NULL);
    assert(strcmp(title_buf, "MUZUwm Window") == 0);
    client_sanitize_title(title_buf, sizeof(title_buf), "");
    assert(strcmp(title_buf, "MUZUwm Window") == 0);

    // Long string should be safely truncated
    const char *long_str = "This is a very long window title that exceeds thirty-two characters by quite a bit";
    client_sanitize_title(title_buf, sizeof(title_buf), long_str);
    assert(strlen(title_buf) == sizeof(title_buf) - 1);
    assert(title_buf[sizeof(title_buf) - 1] == '\0');

    // Test 3: Dialog geometry centering and clamping
    int x = 0, y = 0, w = 0, h = 0;
    client_calculate_dialog_geometry(1366, 768, 500, 300, &x, &y, &w, &h);
    assert(w == 500);
    assert(h == 300);
    assert(x == (1366 - 500) / 2);
    assert(y == (768 - 300) / 2);

    // Dialog uninitialized (0x0 or negative)
    client_calculate_dialog_geometry(1366, 768, 0, 0, &x, &y, &w, &h);
    assert(w == 600);
    assert(h == 400);
    assert(x == (1366 - 600) / 2);
    assert(y == (768 - 400) / 2);

    // Dialog oversized (larger than screen)
    client_calculate_dialog_geometry(1366, 768, 1600, 1000, &x, &y, &w, &h);
    assert(w <= 1366);
    assert(h <= 768);
    assert(x >= 0 && y >= 0);

    // Dialog on small screen (e.g. 800x600)
    client_calculate_dialog_geometry(800, 600, 0, 0, &x, &y, &w, &h);
    assert(w == 600);
    assert(h == 400);
    assert(x == 100 && y == 100);

    // Dialog on ultra-compact screen (e.g. 640x480) with oversized window
    client_calculate_dialog_geometry(640, 480, 800, 800, &x, &y, &w, &h);
    assert(w == 640 - 40);
    assert(h == 480 - 60);
    assert(x == 20 && y == 30);

    // Test 4: GTK CSD / Motif hints parsing
    assert(client_is_csd(NULL, None) == 0);

    // Case A: MWM hints with decorations = 0 (GNOME Files / Nautilus CSD)
    unsigned long csd_hints[] = { 0x3, 0x1, 0x0, 0x0, 0x0 }; // flags=0x3, func=0x1, decor=0x0
    assert(client_parse_motif_decorations(csd_hints, 5) == 0); // 0 decorations -> CSD

    // Case B: MWM hints with decorations = 1 (Standard decorations enabled)
    unsigned long decor_hints[] = { 0x3, 0x1, 0x1, 0x0, 0x0 };
    assert(client_parse_motif_decorations(decor_hints, 5) == 1); // Has decorations

    // Case C: MWM hints with MWM_HINTS_DECORATIONS flag unset
    unsigned long no_flag_hints[] = { 0x1, 0x1, 0x0, 0x0, 0x0 };
    assert(client_parse_motif_decorations(no_flag_hints, 5) == 1); // Default to decorated

    // Case D: Invalid/truncated hints
    assert(client_parse_motif_decorations(NULL, 0) == 1);
    assert(client_parse_motif_decorations(csd_hints, 2) == 1);

    // Test 5: Client opacity manipulation
    client_set_opacity(NULL, None, 0xA6AAAAAA); // Safe null check
    Display *test_dpy = XOpenDisplay(NULL);
    if (test_dpy) {
        Window root_w = DefaultRootWindow(test_dpy);
        Window test_win = XCreateSimpleWindow(test_dpy, root_w, 0, 0, 100, 100, 0, 0, 0);
        client_set_opacity(test_dpy, test_win, 0xA6AAAAAA);

        Atom actual_type;
        int actual_format;
        unsigned long nitems, bytes_after;
        unsigned char *prop = NULL;
        Atom net_opacity = XInternAtom(test_dpy, "_NET_WM_WINDOW_OPACITY", False);
        XGetWindowProperty(test_dpy, test_win, net_opacity, 0, 1, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop);
        assert(nitems == 1);
        assert((uint32_t)*(unsigned long *)prop == (uint32_t)0xA6AAAAAA);
        XFree(prop);

        // Reset opacity to full (removes property)
        client_set_opacity(test_dpy, test_win, 0xFFFFFFFF);
        XGetWindowProperty(test_dpy, test_win, net_opacity, 0, 1, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop);
        assert(nitems == 0);
        if (prop) XFree(prop);

        XDestroyWindow(test_dpy, test_win);
        XCloseDisplay(test_dpy);
    }

    // Test 6: Fullscreen / resize capability detection from WM_NORMAL_HINTS and dialog state
    assert(client_size_hints_allow_fullscreen(PMinSize, 200, 150, 0, 0, 0) == 1);
    assert(client_size_hints_allow_fullscreen(0, 0, 0, 0, 0, 1) == 0);
    assert(client_size_hints_allow_fullscreen(PMinSize | PMaxSize, 400, 300, 400, 300, 0) == 0);
    assert(client_size_hints_allow_fullscreen(PMinSize | PMaxSize, 1200, 200, 1200, 900, 0) == 0);
    assert(client_size_hints_allow_fullscreen(PMaxSize, 100, 100, 500, 400, 0) == 0);
    assert(client_size_hints_allow_fullscreen(PMinSize | PMaxSize, 200, 150, 1920, 1080, 0) == 1);
    assert(client_supports_fullscreen(NULL, None) == 1);

    // Test 7: Initial geometry resolution preserves multi-window docked positions (e.g. Audacious)
    int rx = 0, ry = 0, rw = 0, rh = 0;
    // Audacious main player at (376, 142) size 425x100 (CSD)
    client_resolve_initial_geometry(1280, 700, 28, 0, 376, 142, 425, 100, 1, &rx, &ry, &rw, &rh);
    assert(rx == 376 && ry == 142 && rw == 425 && rh == 100);
    // Audacious playlist editor docked below at (526, 242) size 275x319 (CSD)
    int px = 0, py = 0, pw = 0, ph = 0;
    client_resolve_initial_geometry(1280, 700, 28, 0, 526, 242, 275, 319, 1, &px, &py, &pw, &ph);
    assert(px == 526 && py == 242 && pw == 275 && ph == 319);
    // Verify main player (y: 142..242) and playlist editor (y: 242..561) do not overlap vertically
    assert(ry + rh <= py);

    // Unpositioned window (0, 0) centers on workarea and preserves compact height (e.g. 325x112 dialog)
    client_resolve_initial_geometry(1280, 700, 28, 0, 0, 0, 325, 112, 0, &rx, &ry, &rw, &rh);
    assert(rw == 325 && rh == 112);
    assert(rx == (1280 - 325) / 2);
    assert(ry >= 28);

    // Test 8: _NET_WM_WINDOW_TYPE classification & transient-for helpers
    const Atom A_DESKTOP = 1, A_DOCK = 2, A_TOOLBAR = 3, A_MENU = 4;
    const Atom A_UTILITY = 5, A_SPLASH = 6, A_DIALOG = 7, A_NOTIFY = 8, A_NORMAL = 9;

    Atom t_dock[] = { A_DOCK };
    assert(client_classify_window_type_atoms(t_dock, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_DOCK);
    Atom t_notify[] = { A_NOTIFY };
    assert(client_classify_window_type_atoms(t_notify, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_NOTIFICATION);
    Atom t_desktop[] = { A_DESKTOP };
    assert(client_classify_window_type_atoms(t_desktop, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_DESKTOP);
    Atom t_splash[] = { A_SPLASH };
    assert(client_classify_window_type_atoms(t_splash, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_SPLASH);
    Atom t_dialog[] = { A_DIALOG };
    assert(client_classify_window_type_atoms(t_dialog, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_DIALOG);
    Atom t_util[] = { A_UTILITY };
    assert(client_classify_window_type_atoms(t_util, 1, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_UTILITY);

    // Transient without special type becomes DIALOG; empty without transient becomes NORMAL
    assert(client_classify_window_type_atoms(NULL, 0, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 1) == WIN_TYPE_DIALOG);
    assert(client_classify_window_type_atoms(NULL, 0, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_NORMAL);

    // Priority order: DOCK/DESKTOP/NOTIFY beat NORMAL; DIALOG beats UTILITY
    Atom t_prio1[] = { A_NORMAL, A_NOTIFY };
    assert(client_classify_window_type_atoms(t_prio1, 2, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_NOTIFICATION);
    Atom t_prio2[] = { A_UTILITY, A_DIALOG };
    assert(client_classify_window_type_atoms(t_prio2, 2, A_DESKTOP, A_DOCK, A_TOOLBAR, A_MENU,
                                             A_UTILITY, A_SPLASH, A_DIALOG, A_NOTIFY, A_NORMAL, 0) == WIN_TYPE_DIALOG);

    assert(client_should_manage_as_normal(WIN_TYPE_DOCK) == 0);
    assert(client_should_manage_as_normal(WIN_TYPE_NOTIFICATION) == 0);
    assert(client_should_manage_as_normal(WIN_TYPE_DESKTOP) == 0);
    assert(client_should_manage_as_normal(WIN_TYPE_NORMAL) == 1);
    assert(client_should_manage_as_normal(WIN_TYPE_DIALOG) == 1);
    assert(client_should_manage_as_normal(WIN_TYPE_UTILITY) == 1);
    assert(client_should_manage_as_normal(WIN_TYPE_SPLASH) == 1);

    assert(client_get_window_type(NULL, None) == WIN_TYPE_NORMAL);
    assert(client_get_transient_for(NULL, None) == None);

    // Test 9: Centering transient/dialog over parent within monitor bounds
    int cx = 0, cy = 0, cw = 0, ch = 0;
    client_center_over_parent(100, 100, 800, 600, 0, 0, 1920, 1080, 400, 200, &cx, &cy, &cw, &ch);
    assert(cx == 300 && cy == 300 && cw == 400 && ch == 200);

    // Clamps when parent is partially off-screen at top-left
    client_center_over_parent(-200, -100, 300, 200, 0, 28, 1920, 1052, 400, 200, &cx, &cy, &cw, &ch);
    assert(cx >= 0 && cy >= 28 && cx + cw <= 1920 && cy + ch <= 28 + 1052);

    // Uninitialized (0, 0) dialog gets safe default inside small monitor
    client_center_over_parent(50, 50, 500, 400, 0, 0, 800, 600, 0, 0, &cx, &cy, &cw, &ch);
    assert(cw == 600 && ch == 400);
    assert(cx >= 0 && cy >= 0 && cx + cw <= 800 && cy + ch <= 600);

    // Test 10: _NET_WM_NAME UTF-8 property type/format/length validation
    char utf8_title_buf[16];
    const Atom A_UTF8 = 300;
    const unsigned char raw_title[5] = {'H', 'e', 'l', 'l', 'o'};
    assert(client_copy_utf8_prop(utf8_title_buf, sizeof(utf8_title_buf), raw_title, 5, A_UTF8, 8, A_UTF8) == 1);
    assert(strcmp(utf8_title_buf, "Hello") == 0);
    assert(client_copy_utf8_prop(utf8_title_buf, sizeof(utf8_title_buf), raw_title, 5, A_UTF8, 32, A_UTF8) == 0);
    assert(client_copy_utf8_prop(utf8_title_buf, sizeof(utf8_title_buf), raw_title, 5, XA_ATOM, 8, A_UTF8) == 0);
    assert(client_copy_utf8_prop(utf8_title_buf, sizeof(utf8_title_buf), raw_title, 0, A_UTF8, 8, A_UTF8) == 0);

    // Test 11: ICCCM focus model resolution (Passive / Locally Active / Globally Active / No Input)
    int set_input = 0, send_tf = 0;
    client_resolve_focus_model(0, 0, 0, &set_input, &send_tf); // Unset InputHint defaults to Passive
    assert(set_input == 1 && send_tf == 0);
    client_resolve_focus_model(1, 1, 1, &set_input, &send_tf); // Locally Active
    assert(set_input == 1 && send_tf == 1);
    client_resolve_focus_model(1, 0, 1, &set_input, &send_tf); // Globally Active (Java/Swing)
    assert(set_input == 0 && send_tf == 1);
    client_resolve_focus_model(1, 0, 0, &set_input, &send_tf); // No Input
    assert(set_input == 0 && send_tf == 0);

    client_get_focus_model(NULL, None, &set_input, &send_tf);
    assert(set_input == 1 && send_tf == 0);
    assert(client_send_take_focus(NULL, None, CurrentTime) == 0);

    // Test 12: Use app WM_NORMAL_HINTS when set; otherwise use configurable MUZU default
    SizeLimits lim;
    // No hints -> MUZU default 100x100, max clamped to workarea
    client_resolve_size_limits(0, 0, 0, 0, 0, 0, 0, 0, 0, 1366, 740, 0, &lim);
    assert(lim.min_w == 100 && lim.min_h == 100);
    assert(lim.max_w == 1366 && lim.max_h == 740);
    assert(lim.inc_w == 1 && lim.inc_h == 1);

    // No hints with custom MUZU default 240x180
    client_resolve_size_limits_ex(0, 0, 0, 0, 0, 0, 0, 0, 0, 1366, 740, 28, 240, 180, &lim);
    assert(lim.min_w == 240 && lim.min_h == 208);

    // App explicitly defines PMinSize (even smaller than MUZU default) -> honor app limit
    client_resolve_size_limits_ex(PMinSize, 50, 40, 0, 0, 0, 0, 0, 0, 1366, 740, 0, 240, 180, &lim);
    assert(lim.min_w == 50 && lim.min_h == 40);
    client_resolve_size_limits_ex(PMinSize, 50, 40, 0, 0, 0, 0, 0, 0, 1366, 740, 28, 240, 180, &lim);
    assert(lim.min_w == 50 && lim.min_h == 68);

    // App explicitly defines PMinSize + PMaxSize (50x50) -> honor app limit
    client_resolve_size_limits(PMinSize | PMaxSize, 20, 20, 50, 50, 0, 0, 0, 0, 1366, 740, 0, &lim);
    assert(lim.min_w == 20 && lim.max_w == 50);
    assert(lim.min_h == 20 && lim.max_h == 50);

    // App PMinSize + PMaxSize larger than MUZU default + top frame inset
    client_resolve_size_limits(PMinSize | PMaxSize, 400, 300, 800, 500, 0, 0, 0, 0, 1366, 740, 28, &lim);
    assert(lim.min_w == 400 && lim.min_h == 328);
    assert(lim.max_w == 800 && lim.max_h == 528);

    // App PMaxSize larger than screen -> clamped to monitor workarea
    client_resolve_size_limits(PMinSize | PMaxSize, 200, 150, 5000, 4000, 0, 0, 0, 0, 1280, 720, 24, &lim);
    assert(lim.min_w == 200 && lim.min_h == 174);
    assert(lim.max_w == 1280 && lim.max_h == 720);

    // Contradictory app hint (min > screen) -> clamped safely to workarea
    client_resolve_size_limits(PMinSize, 2000, 1500, 0, 0, 0, 0, 0, 0, 1280, 720, 0, &lim);
    assert(lim.min_w == 1280 && lim.max_w == 1280);
    assert(lim.min_h == 720 && lim.max_h == 720);

    // Terminal PBaseSize + PResizeInc (with PMinSize omitted -> uses MUZU default)
    client_resolve_size_limits(PBaseSize | PResizeInc, 0, 0, 0, 0, 20, 16, 10, 20, 1280, 720, 28, &lim);
    assert(lim.base_w == 20 && lim.base_h == 44);
    assert(lim.min_w == 100 && lim.min_h == 128);
    assert(lim.inc_w == 10 && lim.inc_h == 20);

    // NULL display safe fallback
    client_get_size_limits_ex(NULL, None, 1024, 600, 0, 100, 100, &lim);
    assert(lim.min_w == 100 && lim.min_h == 100 && lim.max_w == 1024 && lim.max_h == 600);

    // Test 13: Popup window type suppression & resize capability vs fullscreen capability
    assert(client_should_manage_as_normal(WIN_TYPE_POPUP) == 0);
    assert(client_size_hints_allow_resize(0, 0, 0, 0, 0) == 1);
    assert(client_size_hints_allow_resize(PMinSize | PMaxSize, 300, 200, 300, 200) == 0);
    assert(client_size_hints_allow_resize(PMinSize | PMaxSize, 300, 200, 500, 200) == 1);
    assert(client_size_hints_allow_resize(PMaxSize, 0, 0, 400, 300) == 1);
    assert(client_supports_resize(NULL, None) == 1);

    // Test 14: PAspect parsing and bounds guards
    SizeLimits alim;
    memset(&alim, 0, sizeof(alim));
    client_resolve_aspect_hints(PAspect, 16, 9, 16, 9, &alim);
    assert(alim.has_aspect == 1);
    assert(alim.min_aspect_num == 16 && alim.min_aspect_den == 9);
    assert(alim.max_aspect_num == 16 && alim.max_aspect_den == 9);

    // Inverted min > max swaps safely using 64-bit cross product
    client_resolve_aspect_hints(PAspect, 21, 9, 4, 3, &alim);
    assert(alim.has_aspect == 1);
    assert(alim.min_aspect_num == 4 && alim.min_aspect_den == 3);
    assert(alim.max_aspect_num == 21 && alim.max_aspect_den == 9);

    // Zero, negative, or huge (> 16384) entries rejected individually
    client_resolve_aspect_hints(PAspect, 16, 0, 16, 9, &alim);
    assert(alim.has_aspect == 1 && alim.min_aspect_num == 0 && alim.max_aspect_num == 16 && alim.max_aspect_den == 9);
    client_resolve_aspect_hints(PAspect, -4, 3, 16, 9, &alim);
    assert(alim.has_aspect == 1 && alim.min_aspect_num == 0 && alim.max_aspect_num == 16 && alim.max_aspect_den == 9);
    client_resolve_aspect_hints(PAspect, 100000, 50000, 16, 9, &alim);
    assert(alim.has_aspect == 1 && alim.min_aspect_num == 0 && alim.max_aspect_num == 16 && alim.max_aspect_den == 9);
    client_resolve_aspect_hints(PAspect, 16, 0, -4, 3, &alim);
    assert(alim.has_aspect == 0);
    client_resolve_aspect_hints(0, 16, 9, 16, 9, &alim);
    assert(alim.has_aspect == 0);
    // Single valid bound clamped cleanly
    client_resolve_aspect_hints(PAspect, 4, 3, 0, 0, &alim);
    assert(alim.has_aspect == 1 && alim.min_aspect_num == 4 && alim.min_aspect_den == 3 &&
           alim.max_aspect_num == 0 && alim.max_aspect_den == 0);

    // Test 15: _MOTIF_WM_HINTS functions parsing (MWM_HINTS_FUNCTIONS = 1)
    assert(client_parse_motif_functions(NULL, 0) == MWM_ALLOW_ALL);
    unsigned long mwm_no_funcs[5] = { 2, 0, 0, 0, 0 }; // only DECORATIONS flag set
    assert(client_parse_motif_functions(mwm_no_funcs, 5) == MWM_ALLOW_ALL);
    unsigned long mwm_only_close_move[5] = { 1, (1UL << 2) | (1UL << 5), 0, 0, 0 }; // MOVE | CLOSE
    assert(client_parse_motif_functions(mwm_only_close_move, 5) == (MWM_ALLOW_MOVE | MWM_ALLOW_CLOSE));
    unsigned long mwm_all_except_max[5] = { 1, (1UL << 0) | (1UL << 4), 0, 0, 0 }; // ALL except MAXIMIZE
    assert(client_parse_motif_functions(mwm_all_except_max, 5) == (MWM_ALLOW_ALL & ~MWM_ALLOW_MAX));
    assert(client_get_motif_functions(NULL, None) == MWM_ALLOW_ALL);

    // Test 16: Motif decorations & client_should_decorate()
    assert(client_get_motif_decorations(NULL, None) == 1);
    assert(client_should_decorate(0, 0, 0, 1, 0) == 1);
    assert(client_should_decorate(1, 0, 0, 1, 0) == 0); // CSD
    assert(client_should_decorate(0, 1, 0, 1, 0) == 0); // splash
    assert(client_should_decorate(0, 0, 1, 1, 0) == 0); // borderless rule
    assert(client_should_decorate(0, 0, 0, 0, 0) == 0); // MWM decor=0
    assert(client_should_decorate(0, 0, 0, 1, 1) == 0); // shaped

    // Test 17: UTF-8-safe title truncation (Review Focus #1: Thai 3-byte codepoints)
    unsigned char thai_150[150];
    for (size_t i = 0; i < 50; i++) {
        thai_150[i * 3 + 0] = 0xE0;
        thai_150[i * 3 + 1] = 0xB8;
        thai_150[i * 3 + 2] = 0x81; /* U+0E01 ก */
    }
    assert(client_utf8_truncate_len((const char *)thai_150, 127) == 126);
    assert(client_utf8_truncate_len((const char *)thai_150, 128) == 126);
    assert(client_utf8_truncate_len((const char *)thai_150, 126) == 126);
    assert(client_utf8_truncate_len(NULL, 127) == 0);
    assert(client_utf8_truncate_len((const char *)thai_150, 0) == 0);
    assert(client_utf8_truncate_len("Hello", 10) == 5);
    assert(client_utf8_truncate_len("\xF0\x9F\x98\x80", 3) == 0); /* 4-byte emoji cut */
    assert(client_utf8_truncate_len("\xC3\xA9", 1) == 0);         /* 2-byte latin cut */

    char thai_out[128];
    memset(thai_out, 0xAA, sizeof(thai_out));
    assert(client_copy_utf8_prop(thai_out, sizeof(thai_out), thai_150, 150, A_UTF8, 8, A_UTF8) == 1);
    size_t thai_len = strlen(thai_out);
    assert(thai_len == 126);
    for (size_t i = 0; i < thai_len; ) {
        unsigned char b = (unsigned char)thai_out[i];
        assert(b == 0xE0);
        assert((unsigned char)thai_out[i + 1] == 0xB8);
        assert((unsigned char)thai_out[i + 2] == 0x81);
        i += 3;
    }

    // Tiny buffer smaller than first 3-byte codepoint falls back safely
    char tiny_out[2];
    assert(client_copy_utf8_prop(tiny_out, sizeof(tiny_out), thai_150, 3, A_UTF8, 8, A_UTF8) == 1);
    assert(tiny_out[0] != (char)0xE0);

    printf("test_client_props passed!\n");
    return 0;
}
