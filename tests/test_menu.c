#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "theme.h"

static int g_last_action = -1;

static void test_callback(int action_id, void *userdata) {
    (void)userdata;
    g_last_action = action_id;
}

int main(void) {
    Menu menu = {0};
    GtkTheme light_theme = {0};
    GtkTheme dark_theme = {0};
    assert(theme_load_with_ini(&light_theme, "light", NULL) == 1);
    assert(theme_load_with_ini(&dark_theme, "dark", NULL) == 1);

    menu_init(NULL, &menu, &light_theme, test_callback, NULL);
    assert(menu.theme == &light_theme);
    assert(menu.hovered_idx == -1);
    menu_set_theme(&menu, &dark_theme);
    assert(menu.theme == &dark_theme);
    menu_set_theme(&menu, NULL);
    assert(menu.theme == NULL);

    menu_add_item(&menu, "ภาษาไทย Thai Item", DESKTOP_ACTION_TERMINAL);
    menu_add_separator(&menu);
    menu_add_item(&menu, "Internet", DESKTOP_ACTION_INTERNET);
    assert(menu.item_count == 3);
    assert(strcmp(menu.items[0].label, "ภาษาไทย Thai Item") == 0);
    assert(menu.items[1].is_separator == 1);

    menu_set_theme(&menu, &light_theme);
    menu_show(NULL, &menu, 10, 10, 1920, 1080, CurrentTime);
    assert(menu.is_visible == 0 && menu.win == None);
    menu_hide(NULL, &menu);
    assert(menu.is_visible == 0 && menu.win == None);

    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    int screen = DefaultScreen(dpy);
    RrInstance *inst = RrInstanceNew(dpy, screen);
    assert(inst != NULL);
    RrFont *font = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    RrTheme *ob_theme = RrThemeNew(inst, "Clearlooks-3.4", TRUE, font, font, font, font, font, font);
    assert(ob_theme != NULL);

    menu_set_ob_theme(&menu, ob_theme);
    menu_show(dpy, &menu, 40, 40, 1280, 720, CurrentTime);
    assert(menu.win != None && menu.is_visible == 1);
    assert(menu_hit_test(&menu, 12, menu.item_y[0] + 2) == 0);
    assert(menu_hit_test(&menu, 12, menu.item_y[1] + 1) == -1);
    assert(menu_hit_test(&menu, 12, menu.item_y[2] + 2) == 2);
    assert(menu_hit_test(&menu, -5, 5) == -1);

    menu_select_step(dpy, &menu, 1);
    assert(menu.hovered_idx == 0);
    menu_select_step(dpy, &menu, 1);
    assert(menu.hovered_idx == 2);
    menu_select_step(dpy, &menu, -1);
    assert(menu.hovered_idx == 0);
    menu_activate_hovered(dpy, &menu);
    assert(menu.is_visible == 0 && menu.win == None);
    assert(g_last_action == DESKTOP_ACTION_TERMINAL);

    menu_clear(&menu);
    assert(menu.item_count == 0);
    menu_cleanup(&menu);
    assert(menu.win == None);

    RrThemeFree(ob_theme);
    if (font) RrFontClose(font);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_menu passed!\n");
    return 0;
}
