// this for MUZU made in 2026-10-22 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alttab.h"
#include "theme.h"
#include "wm.h"

int main(void) {
    AltTab at = {0};
    alttab_init(NULL, &at, NULL);

    // Test 1: Empty window list handling (Review Focus 1)
    alttab_populate(NULL, &at, NULL);
    assert(at.app_count == 0);
    assert(alttab_get_selected_window(&at) == None);

    // Test 2: Populate multiple clients from different apps
    // App 1: Terminal (3 windows)
    Client c1 = {.win = 101, .next = NULL};
    strncpy(c1.title, "Terminal 1", sizeof(c1.title) - 1);
    Client c2 = {.win = 102, .next = NULL};
    strncpy(c2.title, "Terminal 2", sizeof(c2.title) - 1);
    Client c3 = {.win = 103, .next = NULL};
    strncpy(c3.title, "Terminal 3", sizeof(c3.title) - 1);

    // App 2: Browser (1 window)
    Client c4 = {.win = 201, .next = NULL};
    strncpy(c4.title, "Mozilla Firefox", sizeof(c4.title) - 1);

    // App 3: Editor (12 windows - Review Focus 2: dots capping test)
    Client editor_clients[12] = {0};
    for (int i = 0; i < 12; i++) {
        editor_clients[i].win = 300 + i;
        snprintf(editor_clients[i].title, sizeof(editor_clients[i].title), "VS Code %d", i + 1);
        editor_clients[i].next = (i < 11) ? &editor_clients[i + 1] : NULL;
    }

    // Link all together: c1 -> c2 -> c3 -> c4 -> editor_clients[0]
    c1.next = &c2;
    c2.next = &c3;
    c3.next = &c4;
    c4.next = &editor_clients[0];

    alttab_populate(NULL, &at, &c1);

    assert(at.app_count == 3);
    assert(at.apps[0].win_count == 3);
    assert(at.apps[1].win_count == 1);
    assert(at.apps[2].win_count == 12);

    // Window retrieval
    assert(at.selected_idx == 0);
    assert(alttab_get_selected_window(&at) == 101);
    assert(strcmp(at.apps[0].win_titles[1], "Terminal 2") == 0);

    // Same-app window cycling (Alt+` behavior)
    alttab_select_next_win(&at);
    assert(alttab_get_selected_window(&at) == 102);
    alttab_select_next_win(&at);
    assert(alttab_get_selected_window(&at) == 103);
    alttab_select_next_win(&at);
    assert(alttab_get_selected_window(&at) == 101);
    alttab_select_prev_win(&at);
    assert(alttab_get_selected_window(&at) == 103);

    // Selecting a specific window focuses its app & slot
    alttab_select_window(&at, 102);
    assert(at.selected_idx == 0);
    assert(alttab_get_selected_window(&at) == 102);
    alttab_select_next_win(&at);
    assert(alttab_get_selected_window(&at) == 103);

    alttab_select_window(&at, 201);
    assert(at.selected_idx == 1);
    assert(alttab_get_selected_window(&at) == 201);
    alttab_select_next_win(&at);
    assert(alttab_get_selected_window(&at) == 201);
    alttab_select_prev_win(&at);
    assert(alttab_get_selected_window(&at) == 201);

    // Reset back to app 0 before App-level navigation tests
    alttab_select_window(&at, 101);
    assert(at.selected_idx == 0);

    // Test 3: Navigation and wrapping
    alttab_select_next(&at);
    assert(at.selected_idx == 1);
    assert(alttab_get_selected_window(&at) == 201);

    alttab_select_next(&at);
    assert(at.selected_idx == 2);
    assert(alttab_get_selected_window(&at) == 300);

    // Wrap around forward
    alttab_select_next(&at);
    assert(at.selected_idx == 0);
    assert(alttab_get_selected_window(&at) == 101);

    // Wrap around backward
    alttab_select_prev(&at);
    assert(at.selected_idx == 2);
    alttab_select_prev(&at);
    assert(at.selected_idx == 1);

    // Test 4: Geometry calculation
    alttab_calculate_geometry(&at, 1920, 1080);
    assert(at.width >= 3 * ALTTAB_ITEM_WIDTH + ALTTAB_PADDING_X * 2);
    assert(at.height >= ALTTAB_ITEM_HEIGHT + ALTTAB_PADDING_Y * 2);
    assert(at.x == (1920 - at.width) / 2);
    assert(at.y == (1080 - at.height) / 2);

    alttab_cleanup(&at);

    // Test 5: Workspace-filtered Alt+Tab population
    Client ws0 = {.win = 401, .workspace = 0};
    strncpy(ws0.title, "Browser", sizeof(ws0.title) - 1);
    Client ws1 = {.win = 402, .workspace = 1};
    strncpy(ws1.title, "Music", sizeof(ws1.title) - 1);
    ws0.next = &ws1;
    alttab_populate_workspace(NULL, &at, &ws0, 0);
    assert(at.app_count == 1);
    assert(alttab_get_selected_window(&at) == 401);
    alttab_cleanup(&at);

    // Test 6: Multi-row grid wrapping stays within ALTTAB_MAX_RATIO of screen width
    const char *distinct_names[12] = {
        "Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot",
        "Golf", "Hotel", "India", "Juliet", "Kilo", "Lima"
    };
    Client many[12] = {0};
    for (int i = 0; i < 12; i++) {
        many[i].win = 500 + i;
        snprintf(many[i].title, sizeof(many[i].title), "%s", distinct_names[i]);
        many[i].next = (i < 11) ? &many[i + 1] : NULL;
    }
    alttab_populate(NULL, &at, &many[0]);
    assert(at.app_count == 12);
    alttab_calculate_geometry(&at, 800, 600);
    assert(at.rows >= 2);
    assert(at.width <= 800);
    assert(at.height == at.rows * ALTTAB_ITEM_HEIGHT + ALTTAB_LABEL_HEIGHT + ALTTAB_PADDING_Y * 2);
    alttab_cleanup(&at);

    // Test 7: Theme initialization, setter, and themed rendering
    GtkTheme light_theme = {0};
    GtkTheme dark_theme = {0};
    assert(theme_load_with_ini(&light_theme, "light", NULL) == 1);
    assert(theme_load_with_ini(&dark_theme, "dark", NULL) == 1);

    alttab_init(NULL, &at, &light_theme);
    assert(at.theme == &light_theme);
    alttab_set_theme(&at, &dark_theme);
    assert(at.theme == &dark_theme);

    Client tc = {.win = 601, .workspace = 0};
    strncpy(tc.title, "Terminal", sizeof(tc.title) - 1);
    alttab_populate(NULL, &at, &tc);
    alttab_calculate_geometry(&at, 1920, 1080);
    at.surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, at.width, at.height);
    assert(at.surface != NULL);

    alttab_render(NULL, &at);
    cairo_surface_flush(at.surface);
    unsigned char *at_data = cairo_image_surface_get_data(at.surface);
    int at_stride = cairo_image_surface_get_stride(at.surface);
    unsigned int center_px = ((unsigned int *)(at_data + (at.height / 2) * at_stride))[at.width - 6];
    assert(((center_px >> 16) & 0xFFu) == (unsigned int)(dark_theme.bg_surface.r * 255.0 + 0.5));
    assert(((center_px >> 8) & 0xFFu) == (unsigned int)(dark_theme.bg_surface.g * 255.0 + 0.5));
    assert((center_px & 0xFFu) == (unsigned int)(dark_theme.bg_surface.b * 255.0 + 0.5));

    alttab_set_theme(&at, &light_theme);
    assert(at.theme == &light_theme);
    alttab_render(NULL, &at);
    cairo_surface_flush(at.surface);
    center_px = ((unsigned int *)(at_data + (at.height / 2) * at_stride))[at.width - 6];
    assert(((center_px >> 16) & 0xFFu) == (unsigned int)(light_theme.bg_surface.r * 255.0 + 0.5));
    assert(((center_px >> 8) & 0xFFu) == (unsigned int)(light_theme.bg_surface.g * 255.0 + 0.5));
    assert((center_px & 0xFFu) == (unsigned int)(light_theme.bg_surface.b * 255.0 + 0.5));

    alttab_set_theme(&at, NULL);
    assert(at.theme == NULL);
    alttab_render(NULL, &at);
    cairo_surface_flush(at.surface);
    center_px = ((unsigned int *)(at_data + (at.height / 2) * at_stride))[at.width - 6];
    assert(((center_px >> 16) & 0xFFu) == (unsigned int)(light_theme.bg_surface.r * 255.0 + 0.5));
    assert(((center_px >> 8) & 0xFFu) == (unsigned int)(light_theme.bg_surface.g * 255.0 + 0.5));
    assert((center_px & 0xFFu) == (unsigned int)(light_theme.bg_surface.b * 255.0 + 0.5));

    alttab_cleanup(&at);

    printf("test_alttab passed!\n");
    return 0;
}
