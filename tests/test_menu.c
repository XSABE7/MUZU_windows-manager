// this for MUZU made in 2026-10-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "theme.h"

static int last_action = -1;
static void test_callback(int action_id, void *userdata) {
    (void)userdata;
    last_action = action_id;
}

int main(void) {
    Menu menu = {0};
    menu_init(NULL, &menu, NULL, test_callback, NULL);

    // Test 1: Add items
    menu_add_item(&menu, "Option 1", 101);
    menu_add_item(&menu, "Option 2", 102);
    menu_add_separator(&menu);
    menu_add_item(&menu, "Option 3", 103);

    assert(menu.item_count == 4);
    assert(strcmp(menu.items[0].label, "Option 1") == 0);
    assert(menu.items[2].is_separator == 1);

    // Test 2: Geometry calculation
    menu_calculate_geometry(&menu, 100, 200, 1920, 1080);
    assert(menu.x == 100);
    assert(menu.y == 200);
    assert(menu.width >= 160);
    assert(menu.height > 0);

    // Test 3: Screen clamping at bottom-right edge
    menu_calculate_geometry(&menu, 1900, 1050, 1920, 1080);
    assert(menu.x + menu.width <= 1920);
    assert(menu.y + menu.height <= 1080);

    // Test 4: Hit testing (window-relative coordinates)
    menu_calculate_geometry(&menu, 100, 100, 1920, 1080);
    int hit = menu_get_item_at(&menu, 10, MENU_PADDING_Y + 10);
    assert(hit == 0);

    // Separator hit should return -1
    int sep_y = MENU_PADDING_Y + 2 * MENU_ROW_HEIGHT + MENU_SEP_HEIGHT / 2;
    int sep_hit = menu_get_item_at(&menu, 10, sep_y);
    assert(sep_hit == -1);

    // Test 5: Action dispatch
    menu_select_item(&menu, 0);
    assert(last_action == 101);
    assert(menu.is_visible == 0); // Dismisses on select

    // Test 6: Dock settings menu positioned above bottom dock (dock_y = 1012)
    int dock_y = 1012;
    menu_calculate_geometry(&menu, 960, 1040, 1920, dock_y - 2);
    assert(menu.y + menu.height < dock_y);

    // Test 7: Verify new Dock context menu actions
    menu_clear(&menu);
    menu_add_item(&menu, "Launch", DOCK_ACTION_LAUNCH_APP);
    menu_add_item(&menu, "Close App", DOCK_ACTION_CLOSE_APP);
    menu_add_item(&menu, "Force Kill", DOCK_ACTION_KILL_APP);
    menu_add_item(&menu, "Close All", DOCK_ACTION_CLOSE_ALL_WINDOWS);
    menu_add_item(&menu, "Detach All", DOCK_ACTION_DETACH_ALL_WINDOWS);
    assert(menu.item_count == 5);

    menu_select_item(&menu, 1);
    assert(last_action == DOCK_ACTION_CLOSE_APP);
    menu_select_item(&menu, 2);
    assert(last_action == DOCK_ACTION_KILL_APP);
    menu_select_item(&menu, 4);
    assert(last_action == DOCK_ACTION_DETACH_ALL_WINDOWS);

    // Test 8: Desktop right-click menu items (Terminal, Internet, App)
    menu_clear(&menu);
    menu_add_item(&menu, "Terminal", DESKTOP_ACTION_TERMINAL);
    menu_add_item(&menu, "Internet", DESKTOP_ACTION_INTERNET);
    menu_add_item(&menu, "App", DESKTOP_ACTION_APPLICATIONS);
    assert(menu.item_count == 3);

    menu_select_item(&menu, 0);
    assert(last_action == DESKTOP_ACTION_TERMINAL);
    menu_select_item(&menu, 1);
    assert(last_action == DESKTOP_ACTION_INTERNET);
    menu_select_item(&menu, 2);
    assert(last_action == DESKTOP_ACTION_APPLICATIONS);

    // Test 9: Theme wiring, NULL fallback (neutral light), and flat rendering
    GtkTheme light_theme = {0};
    GtkTheme dark_theme = {0};
    theme_load_with_ini(&light_theme, "light", "cairo", NULL);
    theme_load_with_ini(&dark_theme, "dark", "cairo", NULL);

    menu_init(NULL, &menu, &light_theme, test_callback, NULL);
    assert(menu.theme == &light_theme);
    menu_set_theme(&menu, &dark_theme);
    assert(menu.theme == &dark_theme);
    menu_set_theme(&menu, NULL);
    assert(menu.theme == NULL);

    menu_add_item(&menu, "Flat Item", 201);
    menu_add_separator(&menu);
    menu_add_item(&menu, "Second Item", 202);
    menu_calculate_geometry(&menu, 10, 10, 1920, 1080);

    menu.surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, menu.width, menu.height);
    assert(menu.surface != NULL);
    menu.hover_idx = 0;
    menu_render(NULL, &menu);
    cairo_surface_flush(menu.surface);

    /* Square corners: pixel (0,0) should be opaque border (#d0d0d0), not transparent */
    unsigned char *data = cairo_image_surface_get_data(menu.surface);
    int stride = cairo_image_surface_get_stride(menu.surface);
    unsigned int corner_px = ((unsigned int *)data)[0];
    unsigned int border_r = (corner_px >> 16) & 0xFFu;
    unsigned int border_g = (corner_px >> 8) & 0xFFu;
    unsigned int border_b = corner_px & 0xFFu;
    assert((corner_px >> 24) == 0xFFu);
    assert(border_r == 0xd0 && border_g == 0xd0 && border_b == 0xd0);

    /* Interior padding pixel (2,2) should be neutral light bg (#f5f5f5) */
    unsigned int bg_px = ((unsigned int *)(data + 2 * stride))[2];
    assert(((bg_px >> 16) & 0xFFu) == 0xf5);
    assert(((bg_px >> 8) & 0xFFu) == 0xf5);
    assert((bg_px & 0xFFu) == 0xf5);

    /* Switch to dark theme and re-render */
    menu_set_theme(&menu, &dark_theme);
    assert(menu.theme == &dark_theme);
    menu_render(NULL, &menu);
    cairo_surface_flush(menu.surface);
    bg_px = ((unsigned int *)(data + 2 * stride))[2];
    assert(((bg_px >> 16) & 0xFFu) == 0x22);
    assert(((bg_px >> 8) & 0xFFu) == 0x22);
    assert((bg_px & 0xFFu) == 0x22);

    menu_cleanup(&menu);
    printf("test_menu passed!\n");
    return 0;
}
