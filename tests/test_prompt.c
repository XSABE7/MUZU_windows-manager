#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "prompt.h"
#include "ping.h"
#include "i18n.h"

typedef struct {
    int called;
    Window target_win;
    PromptChoice choice;
    Client *client;
    int kill_called;
} TestCbCtx;

static void record_cb(Window target_win, PromptChoice choice, void *userdata) {
    TestCbCtx *ctx = (TestCbCtx *)userdata;
    ctx->called++;
    ctx->target_win = target_win;
    ctx->choice = choice;
}

static void wait_policy_cb(Window target_win, PromptChoice choice, void *userdata) {
    TestCbCtx *ctx = (TestCbCtx *)userdata;
    ctx->called++;
    ctx->target_win = target_win;
    ctx->choice = choice;
    if (choice == PROMPT_WAIT) {
        if (ctx->client && ctx->client->win == target_win) {
            ctx->client->is_hung = 0U;
            ctx->client->close_prompt_pending = 0U;
        }
    } else if (choice == PROMPT_KILL) {
        ctx->kill_called++;
        if (ctx->client && ctx->client->win == target_win) {
            ctx->client->close_prompt_pending = 0U;
        }
    }
}

static void test_prompt_show_and_keyboard_toggle(Display *dpy, RrTheme *ob_theme) {
    TestCbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));

    PromptDialog p;
    prompt_init(&p, ob_theme, record_cb, &ctx);
    assert(p.is_visible == 0);
    assert(p.has_kbd_grab == 0);
    assert(p.selected == PROMPT_WAIT);

    Window fake_target = 0x12345UL;
    int ok = prompt_show(dpy, &p, fake_target, "Hung Thai Window ทดสอบ", 1280, 720);
    assert(ok == 1);
    assert(p.is_visible == 1);
    assert(p.has_kbd_grab == 0);
    assert(p.win != None);
    assert(p.target_win == fake_target);
    assert(p.selected == PROMPT_WAIT);

    /* Step +1 switches to PROMPT_KILL */
    prompt_select_step(dpy, &p, 1);
    assert(p.selected == PROMPT_KILL);

    /* Activate fires callback with (target_win, PROMPT_KILL) and hides dialog */
    prompt_activate_selected(dpy, &p);
    assert(p.is_visible == 0);
    assert(p.win == None);
    assert(ctx.called == 1);
    assert(ctx.target_win == fake_target);
    assert(ctx.choice == PROMPT_KILL);

    /* Also verify KeyPress events drive selection & activation */
    memset(&ctx, 0, sizeof(ctx));
    assert(prompt_show(dpy, &p, fake_target, "Key Test", 1280, 720) == 1);
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = KeyPress;
    ev.xkey.display = dpy;
    ev.xkey.window = p.win;
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Right);
    assert(prompt_handle_event(dpy, &p, &ev) == 1);
    assert(p.selected == PROMPT_KILL);

    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Left);
    assert(prompt_handle_event(dpy, &p, &ev) == 1);
    assert(p.selected == PROMPT_WAIT);

    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Tab);
    assert(prompt_handle_event(dpy, &p, &ev) == 1);
    assert(p.selected == PROMPT_KILL);

    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Return);
    assert(prompt_handle_event(dpy, &p, &ev) == 1);
    assert(p.is_visible == 0);
    assert(ctx.called == 1 && ctx.choice == PROMPT_KILL);

    /* Escape chooses Wait and hides */
    memset(&ctx, 0, sizeof(ctx));
    assert(prompt_show(dpy, &p, fake_target, "Esc Test", 1280, 720) == 1);
    prompt_select_step(dpy, &p, 1);
    assert(p.selected == PROMPT_KILL);
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Escape);
    assert(prompt_handle_event(dpy, &p, &ev) == 1);
    assert(p.is_visible == 0);
    assert(ctx.called == 1 && ctx.choice == PROMPT_WAIT);

    prompt_hide(dpy, &p);
}

static void test_prompt_wait_clears_hung_and_pending(Display *dpy, RrTheme *ob_theme) {
    Client c;
    memset(&c, 0, sizeof(c));
    c.win = 0x5555UL;
    c.is_hung = 1U;
    c.close_prompt_pending = 1U;

    TestCbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.client = &c;

    PromptDialog p;
    prompt_init(&p, ob_theme, wait_policy_cb, &ctx);
    assert(prompt_show(dpy, &p, c.win, "Frozen App", 1024, 768) == 1);
    assert(p.selected == PROMPT_WAIT);

    prompt_activate_selected(dpy, &p);
    assert(p.is_visible == 0);
    assert(ctx.called == 1);
    assert(ctx.choice == PROMPT_WAIT);
    assert(ctx.kill_called == 0);
    assert(c.is_hung == 0U);
    assert(c.close_prompt_pending == 0U);
}

static void test_prompt_background_ipc_ping_timeout_no_popup(void) {
    WmState st;
    memset(&st, 0, sizeof(st));
    Client bg, closing;
    memset(&bg, 0, sizeof(bg));
    memset(&closing, 0, sizeof(closing));

    bg.win = 0xA01UL;
    bg.ping_serial = 11UL;
    bg.ping_sent_ms = 1000ULL;
    bg.close_prompt_pending = 0U;
    bg.next = &closing;

    closing.win = 0xA02UL;
    closing.ping_serial = 12UL;
    closing.ping_sent_ms = 1000ULL;
    closing.close_prompt_pending = 1U;

    st.clients = &bg;
    wm_ping_check_timeouts(&st, 1000ULL + PING_TIMEOUT_MS);

    assert(bg.is_hung == 1U);
    assert(wm_ping_should_open_prompt(&bg) == 0);

    assert(closing.is_hung == 1U);
    assert(wm_ping_should_open_prompt(&closing) == 1);

    assert(wm_ping_should_open_prompt(NULL) == 0);
}

static void test_prompt_auto_dismiss_on_ping_reply(Display *dpy, RrTheme *ob_theme) {
    WmState st;
    memset(&st, 0, sizeof(st));
    st.root = 1;
    st.atoms.wm_protocols = 10;
    st.atoms.net_wm_ping = 11;

    Client c;
    memset(&c, 0, sizeof(c));
    c.win = 0xB01UL;
    c.ping_serial = 77UL;
    c.ping_sent_ms = 2000ULL;
    c.is_hung = 1U;
    c.close_prompt_pending = 1U;
    st.clients = &c;

    TestCbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    PromptDialog p;
    prompt_init(&p, ob_theme, record_cb, &ctx);
    assert(prompt_show(dpy, &p, c.win, "Recovering App", 1280, 720) == 1);
    assert(p.is_visible == 1);

    XClientMessageEvent cm;
    memset(&cm, 0, sizeof(cm));
    cm.window = st.root;
    cm.message_type = st.atoms.wm_protocols;
    cm.format = 32;
    cm.data.l[0] = (long)st.atoms.net_wm_ping;
    cm.data.l[1] = 77L;
    cm.data.l[2] = (long)c.win;

    assert(wm_ping_handle_reply(&st, &cm) == 1);
    assert(c.is_hung == 0U);
    assert(c.close_prompt_pending == 0U);
    assert(wm_ping_should_open_prompt(&c) == 0);

    if (p.is_visible && p.target_win == (Window)cm.data.l[2]) {
        prompt_hide(dpy, &p);
    }
    assert(p.is_visible == 0);
    assert(p.win == None);
    assert(ctx.called == 0);
}

static void test_prompt_ignores_modified_shortcuts(Display *dpy, RrTheme *ob_theme) {
    TestCbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));

    PromptDialog p;
    prompt_init(&p, ob_theme, record_cb, &ctx);
    assert(prompt_show(dpy, &p, 0xC01UL, "Shortcut Test", 1280, 720) == 1);
    assert(p.is_visible == 1);
    assert(p.selected == PROMPT_WAIT);

    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = KeyPress;
    ev.xkey.display = dpy;
    ev.xkey.window = p.win;

    /* Alt+Tab must not toggle selection */
    ev.xkey.state = Mod1Mask;
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Tab);
    assert(prompt_handle_event(dpy, &p, &ev) == 0);
    assert(p.is_visible == 1 && p.selected == PROMPT_WAIT && ctx.called == 0);

    /* Move selection to PROMPT_KILL and verify modified activate/escape keys are ignored */
    prompt_select_step(dpy, &p, 1);
    assert(p.selected == PROMPT_KILL);

    ev.xkey.state = Mod4Mask;
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Return);
    assert(prompt_handle_event(dpy, &p, &ev) == 0);
    assert(p.is_visible == 1 && p.selected == PROMPT_KILL && ctx.called == 0);

    ev.xkey.state = ControlMask;
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_space);
    assert(prompt_handle_event(dpy, &p, &ev) == 0);
    assert(p.is_visible == 1 && p.selected == PROMPT_KILL && ctx.called == 0);

    ev.xkey.state = Mod1Mask;
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Escape);
    assert(prompt_handle_event(dpy, &p, &ev) == 0);
    assert(p.is_visible == 1 && p.selected == PROMPT_KILL && ctx.called == 0);

    prompt_hide(dpy, &p);
}

static void test_prompt_hide_clears_kbd_grab(Display *dpy, RrTheme *ob_theme) {
    TestCbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));

    PromptDialog p;
    prompt_init(&p, ob_theme, record_cb, &ctx);
    assert(p.has_kbd_grab == 0);
    assert(prompt_show(dpy, &p, 0xD01UL, "Grab Test", 1280, 720) == 1);
    assert(p.has_kbd_grab == 0);

    Window root = DefaultRootWindow(dpy);
    if (XGrabKeyboard(dpy, root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) {
        p.has_kbd_grab = 1;
    }
    prompt_hide(dpy, &p);
    assert(p.is_visible == 0);
    assert(p.has_kbd_grab == 0);
    assert(p.win == None);

    /* Clearing with NULL dpy must still reset has_kbd_grab */
    p.has_kbd_grab = 1;
    prompt_hide(NULL, &p);
    assert(p.has_kbd_grab == 0);
}

int main(void) {
    muzu_i18n_init("po");

    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    int screen = DefaultScreen(dpy);
    RrInstance *inst = RrInstanceNew(dpy, screen);
    assert(inst != NULL);
    RrFont *font = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    RrTheme *ob_theme = RrThemeNew(inst, "Clearlooks-3.4", TRUE, font, font, font, font, font, font);
    assert(ob_theme != NULL);

    test_prompt_show_and_keyboard_toggle(dpy, ob_theme);
    test_prompt_wait_clears_hung_and_pending(dpy, ob_theme);
    test_prompt_background_ipc_ping_timeout_no_popup();
    test_prompt_auto_dismiss_on_ping_reply(dpy, ob_theme);
    test_prompt_ignores_modified_shortcuts(dpy, ob_theme);
    test_prompt_hide_clears_kbd_grab(dpy, ob_theme);

    RrThemeFree(ob_theme);
    if (font) RrFontClose(font);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_prompt passed!\n");
    return 0;
}
