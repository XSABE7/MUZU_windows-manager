// this for MUZU made in 2026-12-22 by peachyx86SABE7
// Unit tests for xfwm4-ported move helpers in moveresize.h

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "moveresize.h"

int main(void) {
    /* 1. NULL client must never snap */
    assert(muzu_move_should_snap(NULL) == 0);

    /* 2. Floating client with can_fullscreen == 1 should snap on edge drag */
    Client c_float;
    memset(&c_float, 0, sizeof(c_float));
    c_float.mode = CLIENT_FLOATING;
    c_float.can_fullscreen = 1;
    assert(muzu_move_should_snap(&c_float) == 1);

    /* 3. Floating client with can_fullscreen == 0 must not snap */
    c_float.can_fullscreen = 0;
    assert(muzu_move_should_snap(&c_float) == 0);

    /* 4. Tiled client with can_fullscreen == 1 should snap */
    Client c_tiled;
    memset(&c_tiled, 0, sizeof(c_tiled));
    c_tiled.mode = CLIENT_TILED;
    c_tiled.can_fullscreen = 1;
    assert(muzu_move_should_snap(&c_tiled) == 1);

    /* 5. Tiled client with can_fullscreen == 0 must not snap */
    c_tiled.can_fullscreen = 0;
    assert(muzu_move_should_snap(&c_tiled) == 0);

    printf("test_moveresize: all assertions passed\n");
    return 0;
}
