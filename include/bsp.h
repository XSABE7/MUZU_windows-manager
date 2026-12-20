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

typedef struct {
    int x, y, width, height;
} BspRect;

typedef struct BspNode {
    BspSplitType split_type;
    double split_ratio;
    struct BspNode *parent;
    struct BspNode *first_child;
    struct BspNode *second_child;
    Window win; /* None for internal nodes, client Window for leaves */
} BspNode;

typedef struct {
    BspNode *root;
    BspScheme scheme;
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

#endif /* MUZU_BSP_H */
