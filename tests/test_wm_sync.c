// this for MUZU made in 2026-12-20 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "wm_sync.h"

int main(void) {
    // 1. Default timeout constant
    assert(WM_SYNC_TIMEOUT_MS == 120ULL);

    // 2. Timeout helper: deadline == 0 means not pending
    assert(wm_sync_is_timed_out(0ULL, 0ULL) == 0);
    assert(wm_sync_is_timed_out(1ULL, 0ULL) == 0);
    assert(wm_sync_is_timed_out(999999ULL, 0ULL) == 0);

    // Before deadline
    assert(wm_sync_is_timed_out(0ULL, 1ULL) == 0);
    assert(wm_sync_is_timed_out(119ULL, 120ULL) == 0);
    assert(wm_sync_is_timed_out(999ULL, 1000ULL) == 0);

    // At and after deadline
    assert(wm_sync_is_timed_out(100ULL, 100ULL) == 1);
    assert(wm_sync_is_timed_out(120ULL, 120ULL) == 1);
    assert(wm_sync_is_timed_out(121ULL, 120ULL) == 1);
    assert(wm_sync_is_timed_out(5000ULL, 120ULL) == 1);

    // 3. 64-bit XSyncValue increment helper across 32-bit rollover
    unsigned int hi = 0U, lo = 0U;
    wm_sync_value_increment(&hi, &lo);
    assert(hi == 0U && lo == 1U);

    wm_sync_value_increment(&hi, &lo);
    assert(hi == 0U && lo == 2U);

    hi = 0U;
    lo = 0xFFFFFFFEU;
    wm_sync_value_increment(&hi, &lo);
    assert(hi == 0U && lo == 0xFFFFFFFFU);

    // Rollover from (0, 0xFFFFFFFF) must land on (1, 0) without skipping low-word 0
    wm_sync_value_increment(&hi, &lo);
    assert(hi == 1U && lo == 0U);

    wm_sync_value_increment(&hi, &lo);
    assert(hi == 1U && lo == 1U);

    // Full 64-bit wrap avoids combined (0, 0)
    hi = 0xFFFFFFFFU;
    lo = 0xFFFFFFFFU;
    wm_sync_value_increment(&hi, &lo);
    assert(hi == 0U && lo == 1U);

    // NULL pointer safety
    wm_sync_value_increment(NULL, &lo);
    wm_sync_value_increment(&hi, NULL);
    wm_sync_value_increment(NULL, NULL);

    // 4. NULL / disabled guards
    int ev_base = 77, err_base = 88;
    assert(wm_sync_init(NULL, &ev_base, &err_base) == 0);
    assert(ev_base == 0 && err_base == 0);

    Client c;
    memset(&c, 0, sizeof(c));
    c.sync_counter = 123UL;
    c.sync_alarm = 456UL;
    c.sync_val_hi = 2U;
    c.sync_val_lo = 9U;
    c.sync_pending = 1;
    c.sync_deadline_ms = 500ULL;
    wm_sync_client_attach(NULL, &c, None);
    wm_sync_client_send_request(NULL, &c, None, None, 0, 100ULL, WM_SYNC_TIMEOUT_MS);
    wm_sync_client_detach(NULL, &c);
    assert(c.sync_counter == None);
    assert(c.sync_alarm == None);
    assert(c.sync_val_hi == 0U);
    assert(c.sync_val_lo == 0U);
    assert(c.sync_pending == 0);
    assert(c.sync_deadline_ms == 0ULL);

    WmState st;
    memset(&st, 0, sizeof(st));
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    assert(wm_sync_handle_alarm(NULL, &ev) == 0);
    assert(wm_sync_handle_alarm(&st, NULL) == 0);
    assert(wm_sync_handle_alarm(&st, &ev) == 0);

    printf("test_wm_sync passed!\n");
    return 0;
}
