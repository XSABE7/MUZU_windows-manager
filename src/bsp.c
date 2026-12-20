// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <math.h>
#include <stdlib.h>
#include "bsp.h"

#define BSP_RATIO_DEFAULT 0.5
#define BSP_RATIO_MIN 0.05
#define BSP_RATIO_MAX 0.95

/* Canonical 16:9 aspect dimensions used so insert() and preview_next_rect()
 * make identical BSP_SCHEME_LONGEST_SIDE decisions for any caller bounds. */
#define BSP_CANON_W 16.0
#define BSP_CANON_H 9.0

typedef struct {
    double width;
    double height;
} BspCanonSize;

static double bsp_clamp_ratio(double ratio) {
    if (isnan(ratio) || ratio <= 0.0) {
        return BSP_RATIO_DEFAULT;
    }
    if (ratio < BSP_RATIO_MIN) {
        return BSP_RATIO_MIN;
    }
    if (ratio > BSP_RATIO_MAX) {
        return BSP_RATIO_MAX;
    }
    return ratio;
}

static BspRect bsp_normalize_bounds(BspRect bounds) {
    if (bounds.width < 0) bounds.width = 0;
    if (bounds.height < 0) bounds.height = 0;
    return bounds;
}

static int bsp_is_leaf(const BspNode *node) {
    return node->first_child == NULL && node->second_child == NULL;
}

static void bsp_split_rect(BspRect rect, BspSplitType type, double ratio,
                           BspRect *first_out, BspRect *second_out) {
    if (type == BSP_SPLIT_VERTICAL) {
        int w1 = (int)(rect.width * ratio + 0.5);
        if (w1 < 0) w1 = 0;
        if (w1 > rect.width) w1 = rect.width;
        *first_out = (BspRect){ rect.x, rect.y, w1, rect.height };
        *second_out = (BspRect){ rect.x + w1, rect.y, rect.width - w1, rect.height };
    } else {
        int h1 = (int)(rect.height * ratio + 0.5);
        if (h1 < 0) h1 = 0;
        if (h1 > rect.height) h1 = rect.height;
        *first_out = (BspRect){ rect.x, rect.y, rect.width, h1 };
        *second_out = (BspRect){ rect.x, rect.y + h1, rect.width, rect.height - h1 };
    }
}

static void bsp_split_canon(BspCanonSize size, BspSplitType type, double ratio,
                            BspCanonSize *first_out, BspCanonSize *second_out) {
    if (type == BSP_SPLIT_VERTICAL) {
        double w1 = size.width * ratio;
        *first_out = (BspCanonSize){ w1, size.height };
        *second_out = (BspCanonSize){ size.width - w1, size.height };
    } else {
        double h1 = size.height * ratio;
        *first_out = (BspCanonSize){ size.width, h1 };
        *second_out = (BspCanonSize){ size.width, size.height - h1 };
    }
}

static BspNode *bsp_find_leaf(BspNode *node, Window win) {
    if (!node || win == None) {
        return NULL;
    }
    if (bsp_is_leaf(node)) {
        return (node->win == win) ? node : NULL;
    }
    BspNode *found = bsp_find_leaf(node->first_child, win);
    if (found) {
        return found;
    }
    return bsp_find_leaf(node->second_child, win);
}

static BspNode *bsp_rightmost_leaf(BspNode *node) {
    while (node && !bsp_is_leaf(node)) {
        node = node->second_child ? node->second_child : node->first_child;
    }
    return node;
}

static BspNode *bsp_find_insertion_node(const BspTree *tree, Window insertion_win) {
    BspNode *target = bsp_find_leaf(tree->root, insertion_win);
    if (!target) {
        target = bsp_rightmost_leaf(tree->root);
    }
    return target;
}

static int bsp_locate_node(const BspNode *node, const BspNode *target,
                           BspRect rect, BspCanonSize canon,
                           BspRect *out_rect, BspCanonSize *out_canon) {
    if (!node) {
        return 0;
    }
    if (node == target) {
        if (out_rect) *out_rect = rect;
        if (out_canon) *out_canon = canon;
        return 1;
    }
    if (bsp_is_leaf(node)) {
        return 0;
    }
    BspRect first_r, second_r;
    BspCanonSize first_c, second_c;
    bsp_split_rect(rect, node->split_type, node->split_ratio, &first_r, &second_r);
    bsp_split_canon(canon, node->split_type, node->split_ratio, &first_c, &second_c);
    if (bsp_locate_node(node->first_child, target, first_r, first_c, out_rect, out_canon)) {
        return 1;
    }
    return bsp_locate_node(node->second_child, target, second_r, second_c, out_rect, out_canon);
}

static int bsp_presel_params(BspPreselDir presel, BspSplitType *out_type, int *out_new_is_first) {
    switch (presel) {
        case BSP_PRESEL_WEST:
            *out_type = BSP_SPLIT_VERTICAL;
            *out_new_is_first = 1;
            return 1;
        case BSP_PRESEL_EAST:
            *out_type = BSP_SPLIT_VERTICAL;
            *out_new_is_first = 0;
            return 1;
        case BSP_PRESEL_NORTH:
            *out_type = BSP_SPLIT_HORIZONTAL;
            *out_new_is_first = 1;
            return 1;
        case BSP_PRESEL_SOUTH:
            *out_type = BSP_SPLIT_HORIZONTAL;
            *out_new_is_first = 0;
            return 1;
        case BSP_PRESEL_NONE:
        default:
            return 0;
    }
}

static BspSplitType bsp_longest_side_split(BspCanonSize size) {
    return (size.width >= size.height) ? BSP_SPLIT_VERTICAL : BSP_SPLIT_HORIZONTAL;
}

static BspSplitType bsp_choose_auto_split(BspScheme scheme, const BspNode *target,
                                          BspCanonSize canon) {
    if (scheme == BSP_SCHEME_ALTERNATE && target->parent != NULL) {
        return (target->parent->split_type == BSP_SPLIT_VERTICAL)
                   ? BSP_SPLIT_HORIZONTAL
                   : BSP_SPLIT_VERTICAL;
    }
    return bsp_longest_side_split(canon);
}

static void bsp_replace_node_in_parent(BspTree *tree, BspNode *old_node, BspNode *new_node) {
    BspNode *parent = old_node->parent;
    new_node->parent = parent;
    if (!parent) {
        tree->root = new_node;
    } else if (parent->first_child == old_node) {
        parent->first_child = new_node;
    } else {
        parent->second_child = new_node;
    }
}

static void bsp_rotate_subtree(BspNode *node, int clockwise) {
    if (!node || bsp_is_leaf(node)) {
        return;
    }
    if ((clockwise && node->split_type == BSP_SPLIT_HORIZONTAL) ||
        (!clockwise && node->split_type == BSP_SPLIT_VERTICAL)) {
        BspNode *tmp = node->first_child;
        node->first_child = node->second_child;
        node->second_child = tmp;
        node->split_ratio = bsp_clamp_ratio(1.0 - node->split_ratio);
    }
    node->split_type = (node->split_type == BSP_SPLIT_VERTICAL)
                           ? BSP_SPLIT_HORIZONTAL
                           : BSP_SPLIT_VERTICAL;
    bsp_rotate_subtree(node->first_child, clockwise);
    bsp_rotate_subtree(node->second_child, clockwise);
}

static void bsp_free_subtree(BspNode *node) {
    if (!node) {
        return;
    }
    bsp_free_subtree(node->first_child);
    bsp_free_subtree(node->second_child);
    free(node);
}

static void bsp_collect_rects(const BspNode *node, BspRect rect,
                              Window *out_wins, BspRect *out_rects,
                              int max_out, int *count) {
    if (!node || *count >= max_out) {
        return;
    }
    if (bsp_is_leaf(node)) {
        if (out_wins) out_wins[*count] = node->win;
        if (out_rects) out_rects[*count] = rect;
        (*count)++;
        return;
    }
    BspRect first_r, second_r;
    bsp_split_rect(rect, node->split_type, node->split_ratio, &first_r, &second_r);
    bsp_collect_rects(node->first_child, first_r, out_wins, out_rects, max_out, count);
    bsp_collect_rects(node->second_child, second_r, out_wins, out_rects, max_out, count);
}

void bsp_tree_init(BspTree *tree, BspScheme scheme) {
    if (!tree) {
        return;
    }
    tree->root = NULL;
    if (scheme == BSP_SCHEME_LONGEST_SIDE ||
        scheme == BSP_SCHEME_ALTERNATE ||
        scheme == BSP_SCHEME_SPIRAL) {
        tree->scheme = scheme;
    } else {
        tree->scheme = BSP_SCHEME_LONGEST_SIDE;
    }
}

void bsp_tree_free(BspTree *tree) {
    if (!tree) {
        return;
    }
    bsp_free_subtree(tree->root);
    tree->root = NULL;
}

int bsp_tree_insert(BspTree *tree, Window win, Window insertion_win,
                    BspPreselDir presel, double ratio) {
    if (!tree || win == None) {
        return 0;
    }
    if (bsp_find_leaf(tree->root, win) != NULL) {
        return 0;
    }

    double clamped = bsp_clamp_ratio(ratio);
    BspNode *new_leaf = calloc(1, sizeof(*new_leaf));
    if (!new_leaf) {
        return 0;
    }
    new_leaf->win = win;

    if (!tree->root) {
        tree->root = new_leaf;
        return 1;
    }

    BspNode *internal = calloc(1, sizeof(*internal));
    if (!internal) {
        free(new_leaf);
        return 0;
    }

    BspNode *target = bsp_find_insertion_node(tree, insertion_win);
    BspSplitType split_type = BSP_SPLIT_VERTICAL;
    int new_is_first = 0;

    if (bsp_presel_params(presel, &split_type, &new_is_first)) {
        internal->split_type = split_type;
        internal->split_ratio = clamped;
        bsp_replace_node_in_parent(tree, target, internal);
        if (new_is_first) {
            internal->first_child = new_leaf;
            internal->second_child = target;
        } else {
            internal->first_child = target;
            internal->second_child = new_leaf;
        }
        target->parent = internal;
        new_leaf->parent = internal;
        return 1;
    }

    if (tree->scheme == BSP_SCHEME_SPIRAL && target->parent != NULL) {
        BspNode *parent = target->parent;
        int is_first = (parent->first_child == target);
        internal->split_type = parent->split_type;
        internal->split_ratio = parent->split_ratio;
        bsp_replace_node_in_parent(tree, parent, internal);
        if (is_first) {
            internal->first_child = new_leaf;
            internal->second_child = parent;
        } else {
            internal->first_child = parent;
            internal->second_child = new_leaf;
        }
        parent->parent = internal;
        new_leaf->parent = internal;
        bsp_rotate_subtree(parent, is_first);
        return 1;
    }

    BspCanonSize canon = { BSP_CANON_W, BSP_CANON_H };
    bsp_locate_node(tree->root, target, (BspRect){0, 0, 0, 0}, canon, NULL, &canon);
    internal->split_type = bsp_choose_auto_split(tree->scheme, target, canon);
    internal->split_ratio = clamped;
    bsp_replace_node_in_parent(tree, target, internal);
    internal->first_child = target;
    internal->second_child = new_leaf;
    target->parent = internal;
    new_leaf->parent = internal;
    return 1;
}

int bsp_tree_remove(BspTree *tree, Window win) {
    if (!tree || !tree->root || win == None) {
        return 0;
    }
    BspNode *target = bsp_find_leaf(tree->root, win);
    if (!target) {
        return 0;
    }
    if (target == tree->root) {
        free(target);
        tree->root = NULL;
        return 1;
    }
    BspNode *parent = target->parent;
    BspNode *sibling = (parent->first_child == target)
                           ? parent->second_child
                           : parent->first_child;
    bsp_replace_node_in_parent(tree, parent, sibling);
    free(target);
    free(parent);
    return 1;
}

int bsp_tree_compute_rects(const BspTree *tree, BspRect bounds,
                           Window *out_wins, BspRect *out_rects, int max_out) {
    if (!tree || !tree->root || max_out <= 0) {
        return 0;
    }
    int count = 0;
    bsp_collect_rects(tree->root, bsp_normalize_bounds(bounds),
                      out_wins, out_rects, max_out, &count);
    return count;
}

int bsp_tree_preview_next_rect(const BspTree *tree, BspRect bounds,
                               Window insertion_win, BspPreselDir presel,
                               double ratio, BspRect *out_rect) {
    if (!tree || !out_rect) {
        return 0;
    }
    BspRect norm = bsp_normalize_bounds(bounds);
    if (!tree->root) {
        *out_rect = norm;
        return 1;
    }

    double clamped = bsp_clamp_ratio(ratio);
    BspNode *target = bsp_find_insertion_node(tree, insertion_win);
    BspRect target_rect = norm;
    BspCanonSize target_canon = { BSP_CANON_W, BSP_CANON_H };
    bsp_locate_node(tree->root, target, norm, target_canon, &target_rect, &target_canon);

    BspSplitType split_type = BSP_SPLIT_VERTICAL;
    int new_is_first = 0;
    BspRect first_r, second_r;

    if (bsp_presel_params(presel, &split_type, &new_is_first)) {
        bsp_split_rect(target_rect, split_type, clamped, &first_r, &second_r);
        *out_rect = new_is_first ? first_r : second_r;
        return 1;
    }

    if (tree->scheme == BSP_SCHEME_SPIRAL && target->parent != NULL) {
        *out_rect = target_rect;
        return 1;
    }

    split_type = bsp_choose_auto_split(tree->scheme, target, target_canon);
    bsp_split_rect(target_rect, split_type, clamped, &first_r, &second_r);
    *out_rect = second_r;
    return 1;
}
