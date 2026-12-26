// this for MUZU made in 2026-11-29 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#ifndef MUZU_ACTIONS_INTERNAL_H
#define MUZU_ACTIONS_INTERNAL_H

#include "actions.h"

static inline int bsp_ws_valid(int ws) {
    return (ws >= 0 && ws < MAX_WORKSPACE_COUNT);
}

void wm_apply_bsp_rect_to_client(const WmState *st, Client *c, BspRect r);
void wm_bsp_insert_on_monitor(WmState *st, Client *c, int mon_idx);
void wm_bsp_insert_if_eligible(WmState *st, Client *c);
int wm_bsp_preview_float_slot(WmState *st, int ws, const LayoutConfig *mon_cfg,
                              int mon_idx, const Client *exclude, BspRect *out_rect);

#endif
