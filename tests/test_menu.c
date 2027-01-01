#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "theme.h"

static void test_callback(int action_id, void *userdata) {
    (void)action_id;
    (void)userdata;
}

int main(void) {
    Menu menu = {0};
    GtkTheme light_theme = {0};
    GtkTheme dark_theme = {0};
    assert(theme_load_with_ini(&light_theme, "light", NULL) == 1);
    assert(theme_load_with_ini(&dark_theme, "dark", NULL) == 1);

    menu_init(NULL, &menu, &light_theme, test_callback, NULL);
    assert(menu.theme == &light_theme);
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
    assert(menu.is_visible == 0 && menu.gtk_menu == NULL);
    menu_hide(NULL, &menu);
    assert(menu.is_visible == 0 && menu.gtk_menu == NULL);

    // Live GtkMenu lifecycle against the Xvfb display
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    menu_show(dpy, &menu, 40, 40, 1280, 720, CurrentTime);
    assert(menu.gtk_menu != NULL && menu.is_visible == 1);
    menu_hide(dpy, &menu);
    assert(menu.is_visible == 0 && menu.gtk_menu == NULL);

    // Simulate X11's implicit Button3 grab owned by the WM's Display* connection
    // while GDK uses a separate Display* connection for GtkMenu.
    assert(XGrabPointer(dpy, DefaultRootWindow(dpy), False,
                        ButtonPressMask | ButtonReleaseMask,
                        GrabModeAsync, GrabModeAsync, None, None, CurrentTime) == GrabSuccess);
    menu_show(dpy, &menu, 60, 60, 1280, 720, CurrentTime);
    assert(menu.gtk_menu != NULL && menu.is_visible == 1);
    menu_hide(dpy, &menu);
    assert(menu.is_visible == 0 && menu.gtk_menu == NULL);

    menu_clear(&menu);
    assert(menu.item_count == 0);
    menu_cleanup(&menu);
    assert(menu.gtk_menu == NULL);
    XCloseDisplay(dpy);

    printf("test_menu passed!\n");
    return 0;
}
