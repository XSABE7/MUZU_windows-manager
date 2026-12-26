// Add in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY
/*
 * Tree and geometry algorithms adapted from bspwm (src/tree.c, src/geometry.c):
 *
 * Copyright (c) 2012, Bastien Dejean
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <limits.h>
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

static double bsp_clamp_ratio_strict(double ratio) {
    if (isnan(ratio)) {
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

static void bsp_update_node_units(BspNode *node) {
    if (!node) return;
    if (bsp_is_leaf(node)) {
        node->w_units = 1;
        node->h_units = 1;
        return;
    }
    int w1 = node->first_child ? node->first_child->w_units : 0;
    int h1 = node->first_child ? node->first_child->h_units : 0;
    int w2 = node->second_child ? node->second_child->w_units : 0;
    int h2 = node->second_child ? node->second_child->h_units : 0;
    if (node->split_type == BSP_SPLIT_VERTICAL) {
        node->w_units = w1 + w2;
        node->h_units = (h1 > h2) ? h1 : h2;
    } else {
        node->w_units = (w1 > w2) ? w1 : w2;
        node->h_units = h1 + h2;
    }
}

static void bsp_update_units_up(BspNode *node) {
    while (node) {
        bsp_update_node_units(node);
        node = node->parent;
    }
}

static BspNode *bsp_find_leaf(BspNode *root, Window win) {
    if (!root || win == None) {
        return NULL;
    }
    BspNode *cur = root;
    BspNode *prev = NULL;
    while (cur) {
        if (prev == cur->parent) {
            if (bsp_is_leaf(cur)) {
                if (cur->win == win) return cur;
                prev = cur;
                cur = cur->parent;
            } else if (cur->first_child) {
                prev = cur;
                cur = cur->first_child;
            } else if (cur->second_child) {
                prev = cur;
                cur = cur->second_child;
            } else {
                prev = cur;
                cur = cur->parent;
            }
        } else if (prev == cur->first_child) {
            if (cur->second_child) {
                prev = cur;
                cur = cur->second_child;
            } else {
                prev = cur;
                cur = cur->parent;
            }
        } else {
            prev = cur;
            cur = cur->parent;
        }
    }
    return NULL;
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

static void bsp_rotate_tree_rec(BspNode *node, int deg) {
    if (!node || bsp_is_leaf(node) || deg == 0) {
        return;
    }
    if ((deg == 90 && node->split_type == BSP_SPLIT_HORIZONTAL) ||
        (deg == 270 && node->split_type == BSP_SPLIT_VERTICAL) ||
        deg == 180) {
        BspNode *tmp = node->first_child;
        node->first_child = node->second_child;
        node->second_child = tmp;
        node->split_ratio = bsp_clamp_ratio_strict(1.0 - node->split_ratio);
    }
    if (deg != 180) {
        node->split_type = (node->split_type == BSP_SPLIT_VERTICAL)
                               ? BSP_SPLIT_HORIZONTAL
                               : BSP_SPLIT_VERTICAL;
    }
    bsp_rotate_tree_rec(node->first_child, deg);
    bsp_rotate_tree_rec(node->second_child, deg);
    bsp_update_node_units(node);
}

static void bsp_rotate_subtree(BspNode *node, int clockwise) {
    bsp_rotate_tree_rec(node, clockwise ? 90 : 270);
}

static void bsp_flip_tree_rec(BspNode *node, BspFlipAxis axis) {
    if (!node || bsp_is_leaf(node)) {
        return;
    }
    /* Note: unlike bspwm (where FLIP_HORIZONTAL names the reflection axis and
     * swaps top/bottom), MUZUwm defines BSP_FLIP_HORIZONTAL as swapping left/right
     * (BSP_SPLIT_VERTICAL nodes) and BSP_FLIP_VERTICAL as swapping top/bottom
     * (BSP_SPLIT_HORIZONTAL nodes). */
    if ((axis == BSP_FLIP_HORIZONTAL && node->split_type == BSP_SPLIT_VERTICAL) ||
        (axis == BSP_FLIP_VERTICAL && node->split_type == BSP_SPLIT_HORIZONTAL)) {
        BspNode *tmp = node->first_child;
        node->first_child = node->second_child;
        node->second_child = tmp;
        node->split_ratio = bsp_clamp_ratio_strict(1.0 - node->split_ratio);
    }
    bsp_flip_tree_rec(node->first_child, axis);
    bsp_flip_tree_rec(node->second_child, axis);
}

static void bsp_equalize_rec(BspNode *node) {
    if (!node || bsp_is_leaf(node)) {
        return;
    }
    node->split_ratio = BSP_RATIO_DEFAULT;
    bsp_equalize_rec(node->first_child);
    bsp_equalize_rec(node->second_child);
}

static int bsp_balance_rec(BspNode *node) {
    if (!node) {
        return 0;
    }
    if (bsp_is_leaf(node)) {
        return 1;
    }
    int b1 = bsp_balance_rec(node->first_child);
    int b2 = bsp_balance_rec(node->second_child);
    int total = b1 + b2;
    if (b1 > 0 && b2 > 0) {
        node->split_ratio = bsp_clamp_ratio_strict((double)b1 / (double)total);
    }
    return total;
}

static int bsp_is_inside(int x, int y, BspRect r) {
    if (r.width <= 0 || r.height <= 0) {
        return 0;
    }
    return (x >= r.x && (long long)x < (long long)r.x + r.width &&
            y >= r.y && (long long)y < (long long)r.y + r.height);
}

static int bsp_is_adjacent(BspRect a, BspRect b, BspDir dir) {
    switch (dir) {
        case BSP_DIR_EAST:
            return ((long long)a.x + a.width) == (long long)b.x;
        case BSP_DIR_SOUTH:
            return ((long long)a.y + a.height) == (long long)b.y;
        case BSP_DIR_WEST:
            return ((long long)b.x + b.width) == (long long)a.x;
        case BSP_DIR_NORTH:
            return ((long long)b.y + b.height) == (long long)a.y;
        default:
            return 0;
    }
}

static unsigned long long bsp_boundary_distance(BspRect r1, BspRect r2, BspDir dir) {
    long long r1_max_x = (long long)r1.x + r1.width - 1;
    long long r1_max_y = (long long)r1.y + r1.height - 1;
    long long r2_max_x = (long long)r2.x + r2.width - 1;
    long long r2_max_y = (long long)r2.y + r2.height - 1;
    long long diff;
    switch (dir) {
        case BSP_DIR_NORTH:
            diff = r2_max_y - (long long)r1.y;
            return (unsigned long long)(diff > 0 ? diff : -diff);
        case BSP_DIR_WEST:
            diff = r2_max_x - (long long)r1.x;
            return (unsigned long long)(diff > 0 ? diff : -diff);
        case BSP_DIR_SOUTH:
            diff = (long long)r2.y - r1_max_y;
            return (unsigned long long)(diff > 0 ? diff : -diff);
        case BSP_DIR_EAST:
            diff = (long long)r2.x - r1_max_x;
            return (unsigned long long)(diff > 0 ? diff : -diff);
        default:
            return ULLONG_MAX;
    }
}

/* Adapted from bspwm geometry.c on_dir_side() using TIGHTNESS_HIGH. */
static int bsp_on_dir_side(BspRect r1, BspRect r2, BspDir dir) {
    if (r1.width <= 0 || r1.height <= 0 || r2.width <= 0 || r2.height <= 0) {
        return 0;
    }
    long long r1_max_x = (long long)r1.x + r1.width - 1;
    long long r1_max_y = (long long)r1.y + r1.height - 1;
    long long r2_max_x = (long long)r2.x + r2.width - 1;
    long long r2_max_y = (long long)r2.y + r2.height - 1;

    switch (dir) {
        case BSP_DIR_NORTH:
            if (r2.y >= r1.y) return 0;
            break;
        case BSP_DIR_WEST:
            if (r2.x >= r1.x) return 0;
            break;
        case BSP_DIR_SOUTH:
            if (r2_max_y <= r1_max_y) return 0;
            break;
        case BSP_DIR_EAST:
            if (r2_max_x <= r1_max_x) return 0;
            break;
        default:
            return 0;
    }

    switch (dir) {
        case BSP_DIR_NORTH:
        case BSP_DIR_SOUTH:
            return ((r2.x >= r1.x && r2.x <= r1_max_x) ||
                    (r2_max_x >= r1.x && r2_max_x <= r1_max_x) ||
                    (r1.x > r2.x && r1.x < r2_max_x));
        case BSP_DIR_WEST:
        case BSP_DIR_EAST:
            return ((r2.y >= r1.y && r2.y <= r1_max_y) ||
                    (r2_max_y >= r1.y && r2_max_y <= r1_max_y) ||
                    (r1.y > r2.y && r1_max_y < r2_max_y));
        default:
            return 0;
    }
}

typedef struct {
    Window target_win;
    BspRect target_rect;
    BspDir dir;
    Window best_win;
    unsigned long long best_dist;
    int best_adj;
} BspNeighborSearch;

static void bsp_find_neighbor_rec(const BspNode *node, BspRect rect,
                                  BspNeighborSearch *ctx) {
    if (!node) {
        return;
    }
    if (bsp_is_leaf(node)) {
        if (node->win == ctx->target_win ||
            !bsp_on_dir_side(ctx->target_rect, rect, ctx->dir)) {
            return;
        }
        unsigned long long dist = bsp_boundary_distance(ctx->target_rect, rect, ctx->dir);
        int adj = bsp_is_adjacent(ctx->target_rect, rect, ctx->dir);
        if (dist < ctx->best_dist || (dist == ctx->best_dist && adj && !ctx->best_adj)) {
            ctx->best_dist = dist;
            ctx->best_adj = adj;
            ctx->best_win = node->win;
        }
        return;
    }
    BspRect first_r, second_r;
    bsp_split_rect(rect, node->split_type, node->split_ratio, &first_r, &second_r);
    bsp_find_neighbor_rec(node->first_child, first_r, ctx);
    bsp_find_neighbor_rec(node->second_child, second_r, ctx);
}

static BspNode *bsp_resolve_subtree_target(const BspTree *tree, Window win) {
    if (!tree || !tree->root) {
        return NULL;
    }
    if (win == None) {
        return tree->root;
    }
    BspNode *leaf = bsp_find_leaf(tree->root, win);
    if (!leaf) {
        return NULL;
    }
    return leaf->parent;
}

static long long bsp_mul_sat_ll(int units, int dim) {
    if (units <= 0 || dim <= 0) return 0;
    if ((long long)units > LLONG_MAX / (long long)dim) return LLONG_MAX;
    return (long long)units * (long long)dim;
}

static void bsp_split_rect_min(const BspNode *node, BspRect rect, int min_w, int min_h,
                               BspRect *first_out, BspRect *second_out) {
    long long w1 = node->first_child ? bsp_mul_sat_ll(node->first_child->w_units, min_w) : 0;
    long long h1 = node->first_child ? bsp_mul_sat_ll(node->first_child->h_units, min_h) : 0;
    long long w2 = node->second_child ? bsp_mul_sat_ll(node->second_child->w_units, min_w) : 0;
    long long h2 = node->second_child ? bsp_mul_sat_ll(node->second_child->h_units, min_h) : 0;

    if (node->split_type == BSP_SPLIT_VERTICAL) {
        int fence = (int)(rect.width * node->split_ratio + 0.5);
        if (w1 <= (long long)rect.width - w2) {
            if (fence < (int)w1) {
                fence = (int)w1;
            } else if (fence > rect.width - (int)w2) {
                fence = rect.width - (int)w2;
            }
        }
        if (fence < 0) fence = 0;
        if (fence > rect.width) fence = rect.width;
        *first_out = (BspRect){ rect.x, rect.y, fence, rect.height };
        *second_out = (BspRect){ rect.x + fence, rect.y, rect.width - fence, rect.height };
    } else {
        int fence = (int)(rect.height * node->split_ratio + 0.5);
        if (h1 <= (long long)rect.height - h2) {
            if (fence < (int)h1) {
                fence = (int)h1;
            } else if (fence > rect.height - (int)h2) {
                fence = rect.height - (int)h2;
            }
        }
        if (fence < 0) fence = 0;
        if (fence > rect.height) fence = rect.height;
        *first_out = (BspRect){ rect.x, rect.y, rect.width, fence };
        *second_out = (BspRect){ rect.x, rect.y + fence, rect.width, rect.height - fence };
    }
}

static void bsp_collect_rects_min(const BspNode *node, BspRect rect, int min_w, int min_h,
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
    bsp_split_rect_min(node, rect, min_w, min_h, &first_r, &second_r);
    bsp_collect_rects_min(node->first_child, first_r, min_w, min_h, out_wins, out_rects, max_out, count);
    bsp_collect_rects_min(node->second_child, second_r, min_w, min_h, out_wins, out_rects, max_out, count);
}

static void bsp_free_subtree(BspNode *root) {
    BspNode *cur = root;
    while (cur) {
        if (cur->first_child) {
            BspNode *next = cur->first_child;
            cur->first_child = NULL;
            cur = next;
        } else if (cur->second_child) {
            BspNode *next = cur->second_child;
            cur->second_child = NULL;
            cur = next;
        } else {
            BspNode *parent = cur->parent;
            free(cur);
            cur = parent;
        }
    }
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
    tree->leaf_count = 0;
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
    tree->leaf_count = 0;
}

int bsp_tree_insert(BspTree *tree, Window win, Window insertion_win,
                    BspPreselDir presel, double ratio) {
    if (!tree || win == None) {
        return 0;
    }
    if (tree->leaf_count >= BSP_MAX_LEAVES) {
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
    new_leaf->w_units = 1;
    new_leaf->h_units = 1;

    if (!tree->root) {
        tree->root = new_leaf;
        tree->leaf_count = 1;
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
        bsp_update_units_up(internal);
        tree->leaf_count++;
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
        bsp_update_units_up(internal);
        tree->leaf_count++;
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
    bsp_update_units_up(internal);
    tree->leaf_count++;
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
        tree->leaf_count = 0;
        return 1;
    }
    BspNode *parent = target->parent;
    BspNode *sibling = (parent->first_child == target)
                           ? parent->second_child
                           : parent->first_child;
    bsp_replace_node_in_parent(tree, parent, sibling);
    free(target);
    free(parent);
    bsp_update_units_up(sibling->parent);
    if (tree->leaf_count > 0) tree->leaf_count--;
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

Window bsp_tree_find_neighbor(const BspTree *tree, BspRect bounds, Window win, BspDir dir) {
    if (!tree || !tree->root || win == None) {
        return None;
    }
    if (dir != BSP_DIR_NORTH && dir != BSP_DIR_SOUTH &&
        dir != BSP_DIR_WEST && dir != BSP_DIR_EAST) {
        return None;
    }
    BspRect norm = bsp_normalize_bounds(bounds);
    if (norm.width <= 0 || norm.height <= 0) {
        return None;
    }
    BspNode *target = bsp_find_leaf(tree->root, win);
    if (!target) {
        return None;
    }
    BspRect target_rect = norm;
    BspCanonSize unused_canon = { BSP_CANON_W, BSP_CANON_H };
    if (!bsp_locate_node(tree->root, target, norm, unused_canon, &target_rect, NULL)) {
        return None;
    }
    if (target_rect.width <= 0 || target_rect.height <= 0) {
        return None;
    }
    BspNeighborSearch ctx;
    ctx.target_win = win;
    ctx.target_rect = target_rect;
    ctx.dir = dir;
    ctx.best_win = None;
    ctx.best_dist = ULLONG_MAX;
    ctx.best_adj = 0;
    bsp_find_neighbor_rec(tree->root, norm, &ctx);
    return ctx.best_win;
}

int bsp_tree_swap_nodes(BspTree *tree, Window a, Window b) {
    if (!tree || !tree->root || a == None || b == None || a == b) {
        return 0;
    }
    BspNode *na = bsp_find_leaf(tree->root, a);
    BspNode *nb = bsp_find_leaf(tree->root, b);
    if (!na || !nb) {
        return 0;
    }
    Window tmp = na->win;
    na->win = nb->win;
    nb->win = tmp;
    return 1;
}

BspNode *bsp_tree_find_fence(const BspTree *tree, Window win, BspDir dir) {
    if (!tree || !tree->root || win == None) {
        return NULL;
    }
    BspNode *cur = bsp_find_leaf(tree->root, win);
    if (!cur) {
        return NULL;
    }
    BspNode *p = cur->parent;
    while (p != NULL) {
        int is_first = (p->first_child == cur);
        if ((dir == BSP_DIR_NORTH && p->split_type == BSP_SPLIT_HORIZONTAL && !is_first) ||
            (dir == BSP_DIR_SOUTH && p->split_type == BSP_SPLIT_HORIZONTAL && is_first) ||
            (dir == BSP_DIR_WEST  && p->split_type == BSP_SPLIT_VERTICAL   && !is_first) ||
            (dir == BSP_DIR_EAST  && p->split_type == BSP_SPLIT_VERTICAL   && is_first)) {
            return p;
        }
        cur = p;
        p = p->parent;
    }
    return NULL;
}

int bsp_tree_resize_fence(BspTree *tree, Window win, BspDir dir, double delta_ratio) {
    if (!tree || !tree->root || win == None || isnan(delta_ratio)) {
        return 0;
    }
    double signed_delta;
    switch (dir) {
        case BSP_DIR_EAST:
        case BSP_DIR_SOUTH:
            signed_delta = delta_ratio;
            break;
        case BSP_DIR_WEST:
        case BSP_DIR_NORTH:
            signed_delta = -delta_ratio;
            break;
        default:
            return 0;
    }
    BspNode *fence = bsp_tree_find_fence(tree, win, dir);
    if (!fence) {
        return 0;
    }
    fence->split_ratio = bsp_clamp_ratio_strict(fence->split_ratio + signed_delta);
    return 1;
}

int bsp_tree_rotate(BspTree *tree, Window win, int degrees) {
    int norm = ((degrees % 360) + 360) % 360;
    if (norm != 0 && norm != 90 && norm != 180 && norm != 270) {
        return 0;
    }
    BspNode *target = bsp_resolve_subtree_target(tree, win);
    if (!target || bsp_is_leaf(target)) {
        return 0;
    }
    if (norm != 0) {
        bsp_rotate_tree_rec(target, norm);
        bsp_update_units_up(target->parent);
    }
    return 1;
}

int bsp_tree_flip(BspTree *tree, Window win, BspFlipAxis axis) {
    if (axis != BSP_FLIP_HORIZONTAL && axis != BSP_FLIP_VERTICAL) {
        return 0;
    }
    BspNode *target = bsp_resolve_subtree_target(tree, win);
    if (!target || bsp_is_leaf(target)) {
        return 0;
    }
    bsp_flip_tree_rec(target, axis);
    return 1;
}

int bsp_tree_balance(BspTree *tree) {
    if (!tree || !tree->root || bsp_is_leaf(tree->root)) {
        return 0;
    }
    bsp_balance_rec(tree->root);
    return 1;
}

int bsp_tree_equalize(BspTree *tree) {
    if (!tree || !tree->root || bsp_is_leaf(tree->root)) {
        return 0;
    }
    bsp_equalize_rec(tree->root);
    return 1;
}

Window bsp_tree_leaf_at_point(const BspTree *tree, BspRect bounds, int x, int y) {
    if (!tree || !tree->root) {
        return None;
    }
    BspRect rect = bsp_normalize_bounds(bounds);
    if (!bsp_is_inside(x, y, rect)) {
        return None;
    }
    const BspNode *node = tree->root;
    while (node && !bsp_is_leaf(node)) {
        BspRect first_r, second_r;
        bsp_split_rect(rect, node->split_type, node->split_ratio, &first_r, &second_r);
        if (bsp_is_inside(x, y, first_r)) {
            node = node->first_child;
            rect = first_r;
        } else if (bsp_is_inside(x, y, second_r)) {
            node = node->second_child;
            rect = second_r;
        } else {
            return None;
        }
    }
    return node ? node->win : None;
}

int bsp_tree_compute_rects_min(const BspTree *tree, BspRect bounds, int min_w, int min_h,
                               Window *out_wins, BspRect *out_rects, int max_out) {
    if (!tree || !tree->root || max_out <= 0) {
        return 0;
    }
    BspRect norm = bsp_normalize_bounds(bounds);
    if (norm.width <= 0 || norm.height <= 0) {
        return 0;
    }
    if (min_w < 0) min_w = 0;
    if (min_h < 0) min_h = 0;
    int count = 0;
    bsp_collect_rects_min(tree->root, norm, min_w, min_h,
                          out_wins, out_rects, max_out, &count);
    return count;
}
// too big but it work i like it