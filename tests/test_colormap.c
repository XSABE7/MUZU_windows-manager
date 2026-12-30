#include <assert.h>
#include <stdio.h>
#include "colormap.h"

int main(void) {
    Window raw[80];
    raw[0] = None;
    raw[1] = 100;
    raw[2] = 200;
    raw[3] = 200;
    raw[4] = 300;
    raw[5] = 100;
    raw[6] = None;
    raw[7] = 400;

    Window out[MAX_COLORMAP_WINDOWS];
    int n = colormap_dedup_windows(100, raw, 8, out, MAX_COLORMAP_WINDOWS);
    /* ICCCM 4.1.8: keep client_win in priority order, drop only None and duplicates */
    assert(n == 4);
    assert(out[0] == 100 && out[1] == 200 && out[2] == 300 && out[3] == 400);

    /* Cap at MAX_COLORMAP_WINDOWS = 64 */
    for (int i = 0; i < 80; i++) raw[i] = (Window)(1000 + i);
    n = colormap_dedup_windows(999, raw, 80, out, MAX_COLORMAP_WINDOWS);
    assert(n == MAX_COLORMAP_WINDOWS);
    assert(out[0] == 1000 && out[MAX_COLORMAP_WINDOWS - 1] == 1063);

    /* NULL / empty guards */
    assert(colormap_dedup_windows(100, NULL, 5, out, 64) == 0);
    assert(colormap_dedup_windows(100, raw, 0, out, 64) == 0);
    assert(colormap_dedup_windows(100, raw, 5, NULL, 64) == 0);
    assert(colormap_dedup_windows(100, raw, 5, out, 0) == 0);

    Client c = {0};
    wm_colormap_free_client(&c);
    wm_colormap_free_client(NULL);
    wm_colormap_read_client(NULL, NULL);
    wm_colormap_install_for_client(NULL, NULL);
    wm_colormap_handle_notify(NULL, NULL);

    printf("test_colormap passed!\n");
    return 0;
}
