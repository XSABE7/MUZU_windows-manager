// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_BSP_H
#define MUZU_BSP_H

#include <X11/X.h>

typedef enum {
    BSP_SPLIT_VERTICAL = 0,
    BSP_SPLIT_HORIZONTAL = 1
} BspSplitType;

typedef enum {
    BSP_SCHEME_LONGEST_SIDE = 0,
    BSP_SCHEME_ALTERNATE = 1,
    BSP_SCHEME_SPIRAL = 2
} BspScheme;

typedef enum {
    BSP_PRESEL_NONE = 0,
    BSP_PRESEL_WEST,
    BSP_PRESEL_EAST,
    BSP_PRESEL_NORTH,
    BSP_PRESEL_SOUTH
} BspPreselDir;

typedef enum {
    BSP_DIR_NORTH = 0,
    BSP_DIR_SOUTH,
    BSP_DIR_WEST,
    BSP_DIR_EAST
} BspDir;

typedef enum {
    BSP_FLIP_HORIZONTAL = 0,
    BSP_FLIP_VERTICAL
} BspFlipAxis;

typedef struct {
    int x, y, width, height;
} BspRect;

#define BSP_MAX_LEAVES 256

typedef struct BspNode {
    BspSplitType split_type;
    double split_ratio;
    struct BspNode *parent;
    struct BspNode *first_child;
    struct BspNode *second_child;
    Window win; /* None for internal nodes, client Window for leaves */
    int w_units;
    int h_units;
} BspNode;

typedef struct {
    BspNode *root;
    BspScheme scheme;
    int leaf_count;
} BspTree;

/* Initialize an empty BSP tree with the given automatic split scheme. */
void bsp_tree_init(BspTree *tree, BspScheme scheme);

/* Recursively free all nodes in the tree and reset root to NULL. */
void bsp_tree_free(BspTree *tree);

/*
 * Insert `win` at leaf `insertion_win` (falls back to rightmost leaf if None
 * or not found). Manual `presel` overrides `tree->scheme` for this insert.
 * `ratio` is clamped strictly to [0.05, 0.95] (0.5 if <= 0.0 or NaN).
 * Note: BSP_SCHEME_LONGEST_SIDE evaluates leaf aspect ratios in a canonical
 * 16:9 frame so insert and preview_next_rect always agree for any bounds.
 * Returns 1 on success, 0 on invalid input, duplicate window, or OOM.
 */
int bsp_tree_insert(BspTree *tree, Window win, Window insertion_win,
                    BspPreselDir presel, double ratio);

/*
 * Remove leaf `win`, promoting its sibling subtree to replace the parent
 * internal node. Returns 1 if removed, 0 if not found or invalid input.
 */
int bsp_tree_remove(BspTree *tree, Window win);

/*
 * Partition `bounds` across all leaves in DFS order, writing up to `max_out`
 * entries to non-NULL `out_wins` and `out_rects`. Returns count written.
 */
int bsp_tree_compute_rects(const BspTree *tree, BspRect bounds,
                           Window *out_wins, BspRect *out_rects, int max_out);

/*
 * Compute the rectangle a new window would occupy if inserted with the given
 * arguments, without modifying `tree`. Returns 1 on success, 0 on invalid args.
 */
int bsp_tree_preview_next_rect(const BspTree *tree, BspRect bounds,
                               Window insertion_win, BspPreselDir presel,
                               double ratio, BspRect *out_rect);

/*
 * Find the nearest leaf rectangle on the `dir` side of `win` within `bounds`
 * using strict (bspwm TIGHTNESS_HIGH) directional filtering and boundary
 * distance (preferring adjacent neighbors on ties). Returns None if unavailable
 * or if `bounds` is degenerate.
 */
Window bsp_tree_find_neighbor(const BspTree *tree, BspRect bounds, Window win, BspDir dir);

/*
 * Swap the window IDs of leaves `a` and `b`, preserving tree structure, parent
 * pointers, and split ratios. Returns 1 on success, 0 on invalid/missing input
 * or when `a == b`.
 */
int bsp_tree_swap_nodes(BspTree *tree, Window a, Window b);

/*
 * Walk up from leaf `win` to find the nearest ancestor internal node forming
 * its fence in direction `dir`. Returns NULL if not found.
 */
BspNode *bsp_tree_find_fence(const BspTree *tree, Window win, BspDir dir);

/*
 * Adjust the split ratio of leaf `win`'s fence in direction `dir` so that
 * positive `delta_ratio` expands `win` outward in `dir`. Strictly clamped to
 * [0.05, 0.95]. Returns 1 on success, 0 if invalid, NaN delta, or no fence.
 */
int bsp_tree_resize_fence(BspTree *tree, Window win, BspDir dir, double delta_ratio);

/*
 * Rotate the subtree rooted at `win`'s parent (or `tree->root` when `win` is
 * None) by `degrees` (multiples of 90). Returns 1 on success, 0 if invalid or
 * target is absent/leaf.
 */
int bsp_tree_rotate(BspTree *tree, Window win, int degrees);

/*
 * Flip the subtree rooted at `win`'s parent (or `tree->root` when `win` is
 * None). BSP_FLIP_HORIZONTAL swaps left/right (vertical splits);
 * BSP_FLIP_VERTICAL swaps top/bottom (horizontal splits).
 * Returns 1 on success, 0 if invalid or target is absent/leaf.
 */
int bsp_tree_flip(BspTree *tree, Window win, BspFlipAxis axis);

/*
 * Adjust all internal split ratios proportionally to the leaf counts of their
 * left and right subtrees. Returns 1 on success, 0 for empty/1-node trees.
 */
int bsp_tree_balance(BspTree *tree);

/*
 * Reset all internal split ratios to 0.5. Returns 1 on success, 0 for
 * empty/1-node trees.
 */
int bsp_tree_equalize(BspTree *tree);

/*
 * Return the leaf window containing point (x, y) within `bounds`, or None if
 * outside `bounds` or if `bounds` is degenerate.
 */
Window bsp_tree_leaf_at_point(const BspTree *tree, BspRect bounds, int x, int y);

/*
 * Partition `bounds` across all leaves in DFS order while enforcing per-leaf
 * minimum dimensions (`min_w`, `min_h`) whenever the subtree minimums fit
 * inside the available span. Never overlaps or overflows `bounds`; returns 0
 * for empty or 0-sized bounds.
 */
int bsp_tree_compute_rects_min(const BspTree *tree, BspRect bounds, int min_w, int min_h,
                               Window *out_wins, BspRect *out_rects, int max_out);

#endif /* MUZU_BSP_H */
