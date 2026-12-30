#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "xi2.h"

int main(void) {
    /* 1. Version negotiation guard */
    assert(xi2_version_supported(2, 0) == 1);
    assert(xi2_version_supported(2, 2) == 1);
    assert(xi2_version_supported(2, 4) == 1);
    assert(xi2_version_supported(3, 0) == 1);
    assert(xi2_version_supported(1, 5) == 0);
    assert(xi2_version_supported(0, 0) == 0);
    assert(xi2_version_supported(-1, 2) == 0);
    assert(xi2_version_supported(2, -1) == 0);

    /* 2. NULL display init disables cleanly */
    Xi2State st;
    memset(&st, 0x5A, sizeof(st));
    assert(xi2_init(NULL, None, &st) == 0);
    assert(st.enabled == 0);
    assert(st.device_count == 0);
    assert(st.pointer_count == 0);
    assert(st.keyboard_count == 0);

    /* 3. Non-GenericEvent or mismatched opcode safely ignored */
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = KeyPress;
    assert(xi2_handle_event(NULL, &st, &ev) == 0);
    st.enabled = 1;
    st.opcode = 131;
    ev.type = GenericEvent;
    ev.xcookie.extension = 99;
    assert(xi2_handle_event(NULL, &st, &ev) == 0);
    assert(xi2_handle_event(NULL, NULL, &ev) == 0);

    printf("test_xi2 passed!\n");
    return 0;
}
