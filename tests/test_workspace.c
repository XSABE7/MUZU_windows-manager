// this for MUZU made in 2026-11-15 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "wm.h"
#include "workspace.h"

static void free_clients(Client **head) {
    while (*head) {
        client_remove(head, (*head)->win);
    }
}

int main(void) {
    // Test 1: Workspace index bounds check
    assert(workspace_clamp_index(-1, 4) == -1);
    assert(workspace_clamp_index(4, 4) == -1);
    assert(workspace_clamp_index(0, 4) == 0);
    assert(workspace_clamp_index(3, 4) == 3);

    // Test 2 (Review Focus #1 & #5): Workspace switching marks inactive clients ws_hidden
    LayoutConfig cfg = {
        .mon_x = 0,
        .mon_y = 0,
        .screen_width = 1920,
        .screen_height = 1080,
        .current_workspace = 0
    };
    Client *head = NULL;
    client_add(&head, 101, CLIENT_TILED);
    client_add(&head, 102, CLIENT_FLOATING);
    client_add(&head, 103, CLIENT_TILED);

    Client *c1 = client_find(head, 101);
    Client *c2 = client_find(head, 102);
    Client *c3 = client_find(head, 103);
    c1->workspace = 0;
    c2->workspace = 1;
    c2->is_minimized = 1;
    c2->ws_hidden = 1;
    c3->workspace = 1;
    c3->ws_hidden = 1;

    Client *next_focus = NULL;
    assert(workspace_switch(NULL, None, head, &cfg, 1, 4, &next_focus) == 1);
    assert(cfg.current_workspace == 1);
    assert(c1->ws_hidden == 1);
    assert(c3->ws_hidden == 0);
    assert(c2->ws_hidden == 0);
    assert(c2->is_minimized == 1);
    assert(next_focus == c3);

    // Out-of-bounds and no-op same-workspace switches return 0 cleanly
    assert(workspace_switch(NULL, None, head, &cfg, 99, 4, &next_focus) == 0);
    assert(cfg.current_workspace == 1);
    assert(workspace_switch(NULL, None, head, &cfg, -1, 4, &next_focus) == 0);
    assert(cfg.current_workspace == 1);
    assert(workspace_switch(NULL, None, head, &cfg, 1, 4, &next_focus) == 0);

    // Test 3: Moving client to another workspace marks ws_hidden and rejects invalid target
    assert(workspace_move_client(NULL, c3, head, &cfg, 2, 4, &next_focus) == 1);
    assert(c3->workspace == 2);
    assert(c3->ws_hidden == 1);

    assert(workspace_move_client(NULL, c3, head, &cfg, -1, 4, &next_focus) == 0);
    assert(c3->workspace == 2);
    assert(workspace_move_client(NULL, c3, head, &cfg, 4, 4, &next_focus) == 0);
    assert(c3->workspace == 2);

    // Test 4: Sticky clients stay visible across workspace switches and moves
    assert(WORKSPACE_ALL == 0xFFFFFFFFUL);
    client_add(&head, 104, CLIENT_FLOATING);
    client_add(&head, 105, CLIENT_FLOATING);
    Client *cs = client_find(head, 104);
    Client *csm = client_find(head, 105);
    cs->workspace = 0;
    cs->is_sticky = 1;
    cs->ws_hidden = 0;
    csm->workspace = 0;
    csm->is_sticky = 1;
    csm->is_minimized = 1;
    csm->ws_hidden = 1;

    cfg.current_workspace = 0;
    assert(workspace_switch(NULL, None, head, &cfg, 1, 4, &next_focus) == 1);
    assert(cs->ws_hidden == 0);
    assert(csm->is_minimized == 1);
    assert(csm->ws_hidden == 0);

    // Switching back to 0 should prefer non-sticky c1 over sticky cs for focus
    assert(workspace_switch(NULL, None, head, &cfg, 0, 4, &next_focus) == 1);
    assert(cs->ws_hidden == 0);
    assert(next_focus == c1);

    // Switching to empty workspace 3 falls back to visible sticky cs
    assert(workspace_switch(NULL, None, head, &cfg, 3, 4, &next_focus) == 1);
    assert(cs->ws_hidden == 0);
    assert(next_focus == cs);

    // Moving a sticky client updates workspace without hiding it
    assert(workspace_move_client(NULL, cs, head, &cfg, 2, 4, &next_focus) == 1);
    assert(cs->workspace == 2);
    assert(cs->ws_hidden == 0);

    // Moving a non-sticky client away must skip minimized clients for next_focus
    cfg.current_workspace = 0;
    c1->workspace = 0; c1->is_minimized = 0; c1->ws_hidden = 0;
    c2->workspace = 0; c2->is_minimized = 1; c2->ws_hidden = 0;
    cs->is_sticky = 0; cs->workspace = 1; cs->ws_hidden = 1;
    next_focus = c2;
    assert(workspace_move_client(NULL, c1, head, &cfg, 2, 4, &next_focus) == 1);
    assert(next_focus == NULL);

    workspace_set_client_sticky(NULL, None, 1, 0);
    workspace_set_client_sticky(NULL, None, 0, 2);

    // Test 5: _MUZU_WS_SLIDE direction mapping and null safety
    assert(strcmp(workspace_slide_hint(0, 1, 0), "slide_out_left") == 0);
    assert(strcmp(workspace_slide_hint(0, 1, 1), "slide_in_right") == 0);
    assert(strcmp(workspace_slide_hint(2, 1, 0), "slide_out_right") == 0);
    assert(strcmp(workspace_slide_hint(2, 1, 1), "slide_in_left") == 0);
    assert(workspace_slide_hint(1, 1, 0) == NULL);
    assert(workspace_slide_hint(1, 1, 1) == NULL);
    assert(workspace_slide_hint(-1, 1, 0) == NULL);
    assert(workspace_slide_hint(1, -1, 1) == NULL);
    workspace_set_slide_hint(NULL, None, "slide_out_left");
    workspace_set_slide_hint(NULL, None, NULL);
    workspace_set_anim_hint(NULL, None, "minimize");
    workspace_set_anim_hint(NULL, None, NULL);

    // Test 6: _NET_DESKTOP_NAMES formatting
    char names_buf[64];
    int nlen = workspace_format_desktop_names(4, names_buf, (int)sizeof(names_buf));
    assert(nlen == 8);
    assert(memcmp(names_buf, "1\0" "2\0" "3\0" "4\0", 8) == 0);
    assert(workspace_format_desktop_names(0, names_buf, (int)sizeof(names_buf)) == 0);
    assert(workspace_format_desktop_names(4, NULL, 64) == 0);
    assert(workspace_format_desktop_names(4, names_buf, 0) == 0);

    free_clients(&head);
    printf("test_workspace passed!\n");
    return 0;
}
