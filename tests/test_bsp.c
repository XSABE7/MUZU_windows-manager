// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "bsp.h"

static void assert_rect_eq(BspRect a, int x, int y, int w, int h) {
    assert(a.x == x && a.y == y && a.width == w && a.height == h);
}

static int find_win_rect(const Window *wins, const BspRect *rects, int count, Window target, BspRect *out) {
    for (int i = 0; i < count; i++) {
        if (wins[i] == target) {
            *out = rects[i];
            return 1;
        }
    }
    return 0;
}

static void assert_win_rect(const Window *wins, const BspRect *rects, int count,
                            Window target, int x, int y, int w, int h) {
    BspRect r = {0, 0, 0, 0};
    assert(find_win_rect(wins, rects, count, target, &r) == 1);
    assert_rect_eq(r, x, y, w, h);
}

static void assert_exact_partition(const BspRect *rects, int count, BspRect bounds) {
    long long area_sum = 0;
    for (int i = 0; i < count; i++) {
        assert(rects[i].width >= 0 && rects[i].height >= 0);
        assert(rects[i].x >= bounds.x);
        assert(rects[i].y >= bounds.y);
        assert(rects[i].x + rects[i].width <= bounds.x + bounds.width);
        assert(rects[i].y + rects[i].height <= bounds.y + bounds.height);
        area_sum += (long long)rects[i].width * (long long)rects[i].height;
        for (int j = i + 1; j < count; j++) {
            int ox = (rects[i].x < rects[j].x + rects[j].width) &&
                     (rects[j].x < rects[i].x + rects[i].width);
            int oy = (rects[i].y < rects[j].y + rects[j].height) &&
                     (rects[j].y < rects[i].y + rects[i].height);
            assert(!(ox && oy));
        }
    }
    assert(area_sum == (long long)bounds.width * (long long)bounds.height);
}

static void test_empty_tree(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[4];
    BspRect rects[4];
    BspRect preview = {0, 0, 0, 0};

    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(tree.root == NULL);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 4) == 0);
    assert(bsp_tree_preview_next_rect(&tree, screen, None, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 0, 0, 1920, 1080);
    assert(bsp_tree_remove(&tree, 101) == 0);
    assert(bsp_tree_insert(&tree, None, None, BSP_PRESEL_NONE, 0.5) == 0);
    bsp_tree_free(&tree);
    bsp_tree_free(&tree);
}

static void test_longest_side_and_preview(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[8];
    BspRect rects[8];
    BspRect preview = {0, 0, 0, 0};

    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);

    /* Window 1 fills 1920x1080 */
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 1);
    assert_win_rect(wins, rects, n, 1, 0, 0, 1920, 1080);

    /* Preview window 2 without modifying tree */
    assert(bsp_tree_preview_next_rect(&tree, screen, 1, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 960, 0, 960, 1080);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 1);
    assert_win_rect(wins, rects, n, 1, 0, 0, 1920, 1080);

    /* Window 2 splits vertically */
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 2);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 2, 960, 0, 960, 1080);
    assert_exact_partition(rects, n, screen);

    /* Preview window 3 on window 2 without modifying tree */
    assert(bsp_tree_preview_next_rect(&tree, screen, 2, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 960, 540, 960, 540);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 2);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 2, 960, 0, 960, 1080);

    /* Window 3 splits window 2 horizontally */
    assert(bsp_tree_insert(&tree, 3, 2, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 3);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 2, 960, 0, 960, 540);
    assert_win_rect(wins, rects, n, 3, 960, 540, 960, 540);
    assert_exact_partition(rects, n, screen);

    /* Window 4 on window 3 (960x540 -> wide -> vertical) */
    assert(bsp_tree_preview_next_rect(&tree, screen, 3, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 1440, 540, 480, 540);
    assert(bsp_tree_insert(&tree, 4, 3, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 4);
    assert_win_rect(wins, rects, n, 3, 960, 540, 480, 540);
    assert_win_rect(wins, rects, n, 4, 1440, 540, 480, 540);
    assert_exact_partition(rects, n, screen);

    /* max_out truncation */
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 2) == 2);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 0) == 0);

    bsp_tree_free(&tree);

    /* Preview consistency on portrait bounds */
    BspRect portrait = {0, 0, 1080, 1920};
    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_preview_next_rect(&tree, portrait, 1, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, portrait, wins, rects, 8);
    assert(n == 2);
    assert_win_rect(wins, rects, n, 2, preview.x, preview.y, preview.width, preview.height);
    assert_exact_partition(rects, n, portrait);
    bsp_tree_free(&tree);
}

static void test_manual_presel(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[8];
    BspRect rects[8];
    BspRect preview = {0, 0, 0, 0};

    /* Reproduce bspwm.md manual mode scenario: X -> Y -> Z */
    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_EAST, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 3, 2, BSP_PRESEL_SOUTH, 0.5) == 1);

    /* Preview and insert 4 with BSP_PRESEL_NORTH on 1 */
    assert(bsp_tree_preview_next_rect(&tree, screen, 1, BSP_PRESEL_NORTH, 0.5, &preview) == 1);
    assert_rect_eq(preview, 0, 0, 960, 540);
    assert(bsp_tree_insert(&tree, 4, 1, BSP_PRESEL_NORTH, 0.5) == 1);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 4);
    assert_win_rect(wins, rects, n, 4, 0, 0, 960, 540);
    assert_win_rect(wins, rects, n, 1, 0, 540, 960, 540);
    assert_win_rect(wins, rects, n, 2, 960, 0, 960, 540);
    assert_win_rect(wins, rects, n, 3, 960, 540, 960, 540);

    /* Preview and insert 5 with BSP_PRESEL_WEST on 4 */
    assert(bsp_tree_preview_next_rect(&tree, screen, 4, BSP_PRESEL_WEST, 0.5, &preview) == 1);
    assert_rect_eq(preview, 0, 0, 480, 540);
    assert(bsp_tree_insert(&tree, 5, 4, BSP_PRESEL_WEST, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 5);
    assert_win_rect(wins, rects, n, 5, 0, 0, 480, 540);
    assert_win_rect(wins, rects, n, 4, 480, 0, 480, 540);
    assert_win_rect(wins, rects, n, 1, 0, 540, 960, 540);
    assert_exact_partition(rects, n, screen);

    /* Confirm 4 is first child of horizontal split above 1 via root->first_child */
    assert(tree.root->first_child->split_type == BSP_SPLIT_HORIZONTAL);
    assert(tree.root->first_child->second_child->win == 1);
    assert(tree.root->first_child->first_child->split_type == BSP_SPLIT_VERTICAL);
    assert(tree.root->first_child->first_child->first_child->win == 5);
    assert(tree.root->first_child->first_child->second_child->win == 4);

    bsp_tree_free(&tree);
}

static void test_alternate_scheme(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[8];
    BspRect rects[8];
    BspRect preview = {0, 0, 0, 0};

    bsp_tree_init(&tree, BSP_SCHEME_ALTERNATE);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);

    /* At root, alternate falls back to longest_side (vertical for 16:9).
     * Use ratio 0.25 so w2 is 1440x1080 (still wide!) to distinguish alternate from longest_side. */
    assert(bsp_tree_preview_next_rect(&tree, screen, 1, BSP_PRESEL_NONE, 0.25, &preview) == 1);
    assert_rect_eq(preview, 480, 0, 1440, 1080);
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, 0.25) == 1);

    /* Parent is VERTICAL -> alternate MUST flip to HORIZONTAL even though w2 is 1440x1080 (wide) */
    assert(bsp_tree_preview_next_rect(&tree, screen, 2, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 480, 540, 1440, 540);
    assert(bsp_tree_insert(&tree, 3, 2, BSP_PRESEL_NONE, 0.5) == 1);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 3);
    assert_win_rect(wins, rects, n, 1, 0, 0, 480, 1080);
    assert_win_rect(wins, rects, n, 2, 480, 0, 1440, 540);
    assert_win_rect(wins, rects, n, 3, 480, 540, 1440, 540);

    /* Parent is HORIZONTAL -> alternate flips back to VERTICAL */
    assert(bsp_tree_preview_next_rect(&tree, screen, 3, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 1200, 540, 720, 540);
    assert(bsp_tree_insert(&tree, 4, 3, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 4);
    assert_win_rect(wins, rects, n, 3, 480, 540, 720, 540);
    assert_win_rect(wins, rects, n, 4, 1200, 540, 720, 540);
    assert_exact_partition(rects, n, screen);

    bsp_tree_free(&tree);
}

static void test_spiral_scheme(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[8];
    BspRect rects[8];
    BspRect preview = {0, 0, 0, 0};

    /* Reproduce bspwm.md spiral diagram: X -> Y -> Z (first_child => clockwise) */
    bsp_tree_init(&tree, BSP_SCHEME_SPIRAL);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    /* Root fallback splits vertically */
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, 0.5) == 1);
    /* Build state X with manual presel so w2 is top-right and w3 is bottom-right */
    assert(bsp_tree_insert(&tree, 3, 2, BSP_PRESEL_SOUTH, 0.5) == 1);

    /* State Y: insert 4 on 2 (first child of horizontal split b) */
    assert(bsp_tree_preview_next_rect(&tree, screen, 2, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 960, 0, 960, 540);
    assert(bsp_tree_insert(&tree, 4, 2, BSP_PRESEL_NONE, 0.5) == 1);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 4);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 4, 960, 0, 960, 540);
    assert_win_rect(wins, rects, n, 3, 960, 540, 480, 540);
    assert_win_rect(wins, rects, n, 2, 1440, 540, 480, 540);
    assert_exact_partition(rects, n, screen);

    /* State Z: insert 5 on 4 (first child of horizontal split c) */
    assert(bsp_tree_preview_next_rect(&tree, screen, 4, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 960, 0, 960, 540);
    assert(bsp_tree_insert(&tree, 5, 4, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 5);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 5, 960, 0, 960, 540);
    assert_win_rect(wins, rects, n, 3, 960, 540, 480, 270);
    assert_win_rect(wins, rects, n, 2, 960, 810, 480, 270);
    assert_win_rect(wins, rects, n, 4, 1440, 540, 480, 540);
    assert_exact_partition(rects, n, screen);

    bsp_tree_free(&tree);

    /* Second-child insertion rotates anti-clockwise and preserves asymmetric ratio */
    bsp_tree_init(&tree, BSP_SCHEME_SPIRAL);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 3, 2, BSP_PRESEL_SOUTH, 0.3) == 1);
    /* w2 = {960, 0, 960, 324}, w3 = {960, 324, 960, 756} */
    assert(bsp_tree_preview_next_rect(&tree, screen, 3, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 960, 324, 960, 756);
    assert(bsp_tree_insert(&tree, 4, 3, BSP_PRESEL_NONE, 0.5) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 4);
    assert_win_rect(wins, rects, n, 1, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 2, 960, 0, 288, 324);
    assert_win_rect(wins, rects, n, 3, 1248, 0, 672, 324);
    assert_win_rect(wins, rects, n, 4, 960, 324, 960, 756);
    assert_exact_partition(rects, n, screen);

    bsp_tree_free(&tree);
}

static void test_ratio_clamping(void) {
    BspRect screen = {0, 0, 1000, 500};
    struct {
        double raw;
        int expected_w1;
        int expected_w2;
    } cases[] = {
        {0.0, 500, 500},
        {-0.25, 500, 500},
        {0.01, 50, 950},
        {0.99, 950, 50},
        {NAN, 500, 500},
        {INFINITY, 950, 50},
        {-INFINITY, 500, 500},
        {0.2, 200, 800},
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        BspTree tree;
        Window wins[2];
        BspRect rects[2];
        BspRect preview = {0, 0, 0, 0};

        bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
        assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, cases[i].raw) == 1);
        assert(bsp_tree_preview_next_rect(&tree, screen, 1, BSP_PRESEL_NONE, cases[i].raw, &preview) == 1);
        assert_rect_eq(preview, cases[i].expected_w1, 0, cases[i].expected_w2, 500);
        assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_NONE, cases[i].raw) == 1);
        int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 2);
        assert(n == 2);
        assert_win_rect(wins, rects, n, 1, 0, 0, cases[i].expected_w1, 500);
        assert_win_rect(wins, rects, n, 2, cases[i].expected_w1, 0, cases[i].expected_w2, 500);
        bsp_tree_free(&tree);
    }
}

static void test_remove_and_duplicates(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[8];
    BspRect rects[8];
    BspRect preview = {0, 0, 0, 0};

    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(&tree, 10, None, BSP_PRESEL_NONE, 0.5) == 1);
    /* Duplicate insertion rejected safely */
    assert(bsp_tree_insert(&tree, 10, 10, BSP_PRESEL_NONE, 0.5) == 0);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 8) == 1);

    assert(bsp_tree_insert(&tree, 20, 10, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 30, 20, BSP_PRESEL_NONE, 0.5) == 1);
    /* Duplicate insertion into internal tree rejected safely */
    assert(bsp_tree_insert(&tree, 20, 30, BSP_PRESEL_WEST, 0.5) == 0);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 8) == 3);

    /* Removing non-existent window fails without modifying tree */
    assert(bsp_tree_remove(&tree, 999) == 0);
    assert(bsp_tree_remove(&tree, None) == 0);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 8) == 3);

    /* Remove 30 -> promotes sibling leaf 20 to replace parent internal node */
    assert(bsp_tree_remove(&tree, 30) == 1);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 2);
    assert_win_rect(wins, rects, n, 10, 0, 0, 960, 1080);
    assert_win_rect(wins, rects, n, 20, 960, 0, 960, 1080);

    /* Remove 10 -> promotes sibling 20 to root */
    assert(bsp_tree_remove(&tree, 10) == 1);
    assert(tree.root != NULL && tree.root->win == 20);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 8);
    assert(n == 1);
    assert_win_rect(wins, rects, n, 20, 0, 0, 1920, 1080);

    /* Remove root/last window */
    assert(bsp_tree_remove(&tree, 20) == 1);
    assert(tree.root == NULL);
    assert(bsp_tree_compute_rects(&tree, screen, wins, rects, 8) == 0);
    assert(bsp_tree_preview_next_rect(&tree, screen, 20, BSP_PRESEL_NONE, 0.5, &preview) == 1);
    assert_rect_eq(preview, 0, 0, 1920, 1080);

    bsp_tree_free(&tree);
}

int main(void) {
    test_empty_tree();
    test_longest_side_and_preview();
    test_manual_presel();
    test_alternate_scheme();
    test_spiral_scheme();
    test_ratio_clamping();
    test_remove_and_duplicates();
    printf("test_bsp passed!\n");
    return 0;
}
