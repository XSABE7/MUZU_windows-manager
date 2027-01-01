#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "wm_selection.h"

int main(void) {
    char buf[32];
    assert(wm_selection_format_atom_name(0, buf, sizeof(buf)) == 1);
    assert(strcmp(buf, "WM_S0") == 0);
    assert(wm_selection_format_atom_name(2, buf, sizeof(buf)) == 1);
    assert(strcmp(buf, "WM_S2") == 0);
    assert(wm_selection_format_atom_name(-1, buf, sizeof(buf)) == 0);
    assert(wm_selection_format_atom_name(0, buf, 5) == 0);
    assert(wm_selection_format_atom_name(0, NULL, sizeof(buf)) == 0);

    /* Decision matrix: 0=conflict, 1=acquire directly, 2=replace */
    assert(wm_selection_should_replace(None, 0) == 1);
    assert(wm_selection_should_replace(None, 1) == 1);
    assert(wm_selection_should_replace(0x1234UL, 0) == 0);
    assert(wm_selection_should_replace(0x1234UL, 1) == 2);

    /* NULL display safe */
    assert(wm_selection_acquire_timestamp(NULL, None, None) == CurrentTime);
    assert(wm_selection_acquire_ex(NULL, None, None, None, 0, WM_REPLACE_TIMEOUT_MS, NULL) == -1);
    wm_selection_broadcast_manager(NULL, None, None, None, CurrentTime);

    printf("test_wm_selection passed!\n");
    return 0;
}
