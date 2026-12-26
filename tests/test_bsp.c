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

static void build_three_leaf_tree(BspTree *tree, Window a, Window b, Window c) {
    /* A left, B top-right, C bottom-right */
    bsp_tree_init(tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(tree, a, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(tree, b, a, BSP_PRESEL_EAST, 0.5) == 1);
    assert(bsp_tree_insert(tree, c, b, BSP_PRESEL_SOUTH, 0.5) == 1);
}

static void test_bsp_find_neighbor(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    build_three_leaf_tree(&tree, 1, 2, 3);

    Window east_of_a = bsp_tree_find_neighbor(&tree, screen, 1, BSP_DIR_EAST);
    assert(east_of_a == 2 || east_of_a == 3);
    assert(bsp_tree_find_neighbor(&tree, screen, 3, BSP_DIR_NORTH) == 2);
    assert(bsp_tree_find_neighbor(&tree, screen, 2, BSP_DIR_SOUTH) == 3);
    assert(bsp_tree_find_neighbor(&tree, screen, 2, BSP_DIR_WEST) == 1);
    assert(bsp_tree_find_neighbor(&tree, screen, 3, BSP_DIR_WEST) == 1);
    assert(bsp_tree_find_neighbor(&tree, screen, 1, BSP_DIR_WEST) == None);
    assert(bsp_tree_find_neighbor(&tree, screen, 1, BSP_DIR_NORTH) == None);
    assert(bsp_tree_find_neighbor(&tree, screen, 1, BSP_DIR_SOUTH) == None);
    assert(bsp_tree_find_neighbor(&tree, screen, 2, BSP_DIR_EAST) == None);
    assert(bsp_tree_find_neighbor(&tree, screen, 999, BSP_DIR_EAST) == None);

    bsp_tree_free(&tree);
}

static void test_bsp_swap_nodes(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    Window wins[4];
    BspRect rects[4];
    BspRect a_before, c_before, b_before;
    BspRect a_after, c_after, b_after;

    build_three_leaf_tree(&tree, 1, 2, 3);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 4);
    assert(n == 3);
    assert(find_win_rect(wins, rects, n, 1, &a_before) == 1);
    assert(find_win_rect(wins, rects, n, 2, &b_before) == 1);
    assert(find_win_rect(wins, rects, n, 3, &c_before) == 1);

    assert(bsp_tree_swap_nodes(&tree, 1, 3) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 4);
    assert(n == 3);
    assert(find_win_rect(wins, rects, n, 1, &a_after) == 1);
    assert(find_win_rect(wins, rects, n, 2, &b_after) == 1);
    assert(find_win_rect(wins, rects, n, 3, &c_after) == 1);
    assert_rect_eq(a_after, c_before.x, c_before.y, c_before.width, c_before.height);
    assert_rect_eq(c_after, a_before.x, a_before.y, a_before.width, a_before.height);
    assert_rect_eq(b_after, b_before.x, b_before.y, b_before.width, b_before.height);
    assert_exact_partition(rects, n, screen);

    /* Non-existent / identical / None rejected cleanly */
    assert(bsp_tree_swap_nodes(&tree, 1, 1) == 0);
    assert(bsp_tree_swap_nodes(&tree, 1, 999) == 0);
    assert(bsp_tree_swap_nodes(&tree, None, 2) == 0);

    bsp_tree_free(&tree);
}

static void test_bsp_find_and_resize_fence(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1000, 500};
    Window wins[4];
    BspRect rects[4];
    BspRect ra, rb, rc;

    build_three_leaf_tree(&tree, 1, 2, 3);
    assert(bsp_tree_find_fence(&tree, 1, BSP_DIR_EAST) == tree.root);
    assert(bsp_tree_find_fence(&tree, 1, BSP_DIR_WEST) == NULL);
    assert(bsp_tree_find_fence(&tree, 2, BSP_DIR_WEST) == tree.root);
    assert(bsp_tree_find_fence(&tree, 2, BSP_DIR_EAST) == NULL);
    assert(bsp_tree_find_fence(&tree, 2, BSP_DIR_SOUTH) == tree.root->second_child);
    assert(bsp_tree_find_fence(&tree, 3, BSP_DIR_NORTH) == tree.root->second_child);

    /* Increase ratio East from A (+0.1): A widens 500->600, B and C narrow 500->400 identically */
    assert(bsp_tree_resize_fence(&tree, 1, BSP_DIR_EAST, 0.1) == 1);
    assert(fabs(tree.root->split_ratio - 0.6) < 1e-9);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 4);
    assert(n == 3);
    assert(find_win_rect(wins, rects, n, 1, &ra) == 1);
    assert(find_win_rect(wins, rects, n, 2, &rb) == 1);
    assert(find_win_rect(wins, rects, n, 3, &rc) == 1);
    assert_rect_eq(ra, 0, 0, 600, 500);
    assert_rect_eq(rb, 600, 0, 400, 250);
    assert_rect_eq(rc, 600, 250, 400, 250);
    assert(rb.width == rc.width);

    /* Resize West from B (+0.1) widens B and C identically (ratio 0.6 -> 0.5) */
    assert(bsp_tree_resize_fence(&tree, 2, BSP_DIR_WEST, 0.1) == 1);
    assert(fabs(tree.root->split_ratio - 0.5) < 1e-9);

    /* Strict clamping to [0.05, 0.95] (must NOT wrap negative to 0.5!) */
    assert(bsp_tree_resize_fence(&tree, 1, BSP_DIR_EAST, 0.9) == 1);
    assert(fabs(tree.root->split_ratio - 0.95) < 1e-9);
    assert(bsp_tree_resize_fence(&tree, 1, BSP_DIR_EAST, -2.0) == 1);
    assert(fabs(tree.root->split_ratio - 0.05) < 1e-9);

    /* NaN delta rejected without corrupting split ratio */
    assert(bsp_tree_resize_fence(&tree, 1, BSP_DIR_EAST, NAN) == 0);
    assert(fabs(tree.root->split_ratio - 0.05) < 1e-9);

    /* Missing fence returns 0 */
    assert(bsp_tree_resize_fence(&tree, 1, BSP_DIR_WEST, 0.1) == 0);

    /* Walking up past ancestor where node is second child */
    assert(bsp_tree_insert(&tree, 4, 1, BSP_PRESEL_EAST, 0.5) == 1);
    assert(bsp_tree_find_fence(&tree, 4, BSP_DIR_EAST) == tree.root);
    assert(bsp_tree_resize_fence(&tree, 4, BSP_DIR_EAST, 0.25) == 1);
    assert(fabs(tree.root->split_ratio - 0.30) < 1e-9);

    bsp_tree_free(&tree);
}

static void test_bsp_rotate_and_flip(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1000, 500};
    Window wins[4];
    BspRect rects[4];

    /* rotate(90) converts vertical split into horizontal split and updates child ordering */
    build_three_leaf_tree(&tree, 1, 2, 3);
    assert(tree.root->split_type == BSP_SPLIT_VERTICAL);
    assert(bsp_tree_rotate(&tree, None, 90) == 1);
    assert(tree.root->split_type == BSP_SPLIT_HORIZONTAL);
    assert(tree.root->first_child->win == 1);
    assert(tree.root->second_child->split_type == BSP_SPLIT_VERTICAL);
    assert(tree.root->second_child->first_child->win == 3);
    assert(tree.root->second_child->second_child->win == 2);
    int n = bsp_tree_compute_rects(&tree, screen, wins, rects, 4);
    assert(n == 3);
    assert_win_rect(wins, rects, n, 1, 0, 0, 1000, 250);
    assert_win_rect(wins, rects, n, 3, 0, 250, 500, 250);
    assert_win_rect(wins, rects, n, 2, 500, 250, 500, 250);
    assert_exact_partition(rects, n, screen);
    /* Invalid rotation angle rejected cleanly */
    assert(bsp_tree_rotate(&tree, None, 45) == 0);
    bsp_tree_free(&tree);

    /* flip(HORIZONTAL) swaps left/right rects (mirroring asymmetric ratio as well) */
    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(&tree, 1, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_insert(&tree, 2, 1, BSP_PRESEL_EAST, 0.3) == 1);
    assert(bsp_tree_flip(&tree, None, BSP_FLIP_HORIZONTAL) == 1);
    n = bsp_tree_compute_rects(&tree, screen, wins, rects, 4);
    assert(n == 2);
    assert_win_rect(wins, rects, n, 2, 0, 0, 700, 500);
    assert_win_rect(wins, rects, n, 1, 700, 0, 300, 500);
    assert_exact_partition(rects, n, screen);
    bsp_tree_free(&tree);
}

static void test_bsp_balance_and_equalize(void) {
    BspTree tree;
    build_three_leaf_tree(&tree, 1, 2, 3);

    /* Skew both internal split ratios */
    tree.root->split_ratio = 0.2;
    tree.root->second_child->split_ratio = 0.8;

    /* equalize sets all internal split ratios to 0.5 */
    assert(bsp_tree_equalize(&tree) == 1);
    assert(fabs(tree.root->split_ratio - 0.5) < 1e-9);
    assert(fabs(tree.root->second_child->split_ratio - 0.5) < 1e-9);

    /* balance sets ratios proportionally to leaf counts (1 vs 2 -> 1/3) */
    assert(bsp_tree_balance(&tree) == 1);
    assert(fabs(tree.root->split_ratio - (1.0 / 3.0)) < 1e-9);
    assert(fabs(tree.root->second_child->split_ratio - 0.5) < 1e-9);

    bsp_tree_free(&tree);
}

static void test_bsp_leaf_at_point(void) {
    BspTree tree;
    BspRect screen = {0, 0, 1920, 1080};
    build_three_leaf_tree(&tree, 1, 2, 3);

    assert(bsp_tree_leaf_at_point(&tree, screen, 100, 100) == 1);
    assert(bsp_tree_leaf_at_point(&tree, screen, 1200, 100) == 2);
    assert(bsp_tree_leaf_at_point(&tree, screen, 1200, 800) == 3);
    assert(bsp_tree_leaf_at_point(&tree, screen, -1, 100) == None);
    assert(bsp_tree_leaf_at_point(&tree, screen, 1920, 100) == None);
    assert(bsp_tree_leaf_at_point(&tree, screen, 100, 1080) == None);

    bsp_tree_free(&tree);
}

static void test_bsp_compute_rects_min(void) {
    BspTree tree;
    Window wins[4];
    BspRect rects[4];
    BspRect ra, rb, rc;

    build_three_leaf_tree(&tree, 1, 2, 3);
    tree.root->split_ratio = 0.05;
    tree.root->second_child->split_ratio = 0.95;

    /* Normal bounds: min_w=100, min_h=100 clamps both fences cleanly */
    BspRect normal = {0, 0, 400, 300};
    int n = bsp_tree_compute_rects_min(&tree, normal, 100, 100, wins, rects, 4);
    assert(n == 3);
    assert(find_win_rect(wins, rects, n, 1, &ra) == 1);
    assert(find_win_rect(wins, rects, n, 2, &rb) == 1);
    assert(find_win_rect(wins, rects, n, 3, &rc) == 1);
    assert(ra.width >= 100 && ra.height >= 100);
    assert(rb.width >= 100 && rb.height >= 100);
    assert(rc.width >= 100 && rc.height >= 100);
    assert_exact_partition(rects, n, normal);

    /* Tight degenerate bounds smaller than sum of minimums: no overlap, no overflow */
    BspRect tight = {10, 20, 150, 120};
    n = bsp_tree_compute_rects_min(&tree, tight, 100, 100, wins, rects, 4);
    assert(n == 3);
    assert_exact_partition(rects, n, tight);

    /* 0x0 bounds returns 0 safely */
    assert(bsp_tree_compute_rects_min(&tree, (BspRect){0, 0, 0, 0}, 100, 100, wins, rects, 4) == 0);

    bsp_tree_free(&tree);
}

static void test_bsp_degenerate_ops(void) {
    BspTree tree;
    BspRect zero = {0, 0, 0, 0};
    BspRect normal = {0, 0, 800, 600};
    Window wins[2];
    BspRect rects[2];

    /* 1-node tree */
    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    assert(bsp_tree_insert(&tree, 42, None, BSP_PRESEL_NONE, 0.5) == 1);
    assert(bsp_tree_find_neighbor(&tree, normal, 42, BSP_DIR_EAST) == None);
    assert(bsp_tree_find_neighbor(&tree, zero, 42, BSP_DIR_EAST) == None);
    assert(bsp_tree_swap_nodes(&tree, 42, 42) == 0);
    assert(bsp_tree_swap_nodes(&tree, 42, 99) == 0);
    assert(bsp_tree_find_fence(&tree, 42, BSP_DIR_EAST) == NULL);
    assert(bsp_tree_resize_fence(&tree, 42, BSP_DIR_EAST, 0.1) == 0);
    assert(bsp_tree_rotate(&tree, 42, 90) == 0);
    assert(bsp_tree_rotate(&tree, None, 90) == 0);
    assert(bsp_tree_flip(&tree, 42, BSP_FLIP_HORIZONTAL) == 0);
    assert(bsp_tree_flip(&tree, None, BSP_FLIP_HORIZONTAL) == 0);
    assert(bsp_tree_balance(&tree) == 0);
    assert(bsp_tree_equalize(&tree) == 0);
    assert(bsp_tree_leaf_at_point(&tree, zero, 0, 0) == None);
    assert(bsp_tree_leaf_at_point(&tree, normal, 100, 100) == 42);
    assert(bsp_tree_compute_rects_min(&tree, zero, 50, 50, wins, rects, 2) == 0);
    assert(bsp_tree_compute_rects_min(&tree, normal, 50, 50, wins, rects, 2) == 1);
    assert_rect_eq(rects[0], 0, 0, 800, 600);
    bsp_tree_free(&tree);

    /* Multi-node tree with 0x0 bounds */
    build_three_leaf_tree(&tree, 1, 2, 3);
    assert(bsp_tree_find_neighbor(&tree, zero, 1, BSP_DIR_EAST) == None);
    assert(bsp_tree_leaf_at_point(&tree, zero, 0, 0) == None);
    assert(bsp_tree_compute_rects_min(&tree, zero, 50, 50, wins, rects, 2) == 0);
    bsp_tree_free(&tree);
}

static void test_bsp_max_leaves_cap(void) {
    BspTree tree;
    bsp_tree_init(&tree, BSP_SCHEME_LONGEST_SIDE);
    for (int i = 1; i <= BSP_MAX_LEAVES; i++) {
        assert(bsp_tree_insert(&tree, (Window)i, None, BSP_PRESEL_NONE, 0.5) == 1);
    }
    assert(tree.leaf_count == BSP_MAX_LEAVES);
    /* Inserting past BSP_MAX_LEAVES must fail cleanly instead of growing unboundedly */
    assert(bsp_tree_insert(&tree, (Window)(BSP_MAX_LEAVES + 1), None, BSP_PRESEL_NONE, 0.5) == 0);

    Window wins[BSP_MAX_LEAVES];
    BspRect rects[BSP_MAX_LEAVES];
    BspRect bounds = { 0, 0, 1920, 1080 };
    assert(bsp_tree_compute_rects_min(&tree, bounds, 32, 32, wins, rects, BSP_MAX_LEAVES) == BSP_MAX_LEAVES);

    assert(bsp_tree_remove(&tree, (Window)1) == 1);
    assert(tree.leaf_count == BSP_MAX_LEAVES - 1);
    assert(bsp_tree_insert(&tree, (Window)(BSP_MAX_LEAVES + 1), None, BSP_PRESEL_NONE, 0.5) == 1);
    bsp_tree_free(&tree);
    assert(tree.leaf_count == 0);
}

int main(void) {
    test_empty_tree();
    test_longest_side_and_preview();
    test_manual_presel();
    test_alternate_scheme();
    test_spiral_scheme();
    test_ratio_clamping();
    test_remove_and_duplicates();
    test_bsp_find_neighbor();
    test_bsp_swap_nodes();
    test_bsp_find_and_resize_fence();
    test_bsp_rotate_and_flip();
    test_bsp_balance_and_equalize();
    test_bsp_leaf_at_point();
    test_bsp_compute_rects_min();
    test_bsp_degenerate_ops();
    test_bsp_max_leaves_cap();
    printf("test_bsp passed!\n");
    return 0;
}
