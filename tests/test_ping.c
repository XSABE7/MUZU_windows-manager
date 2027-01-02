#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ping.h"

int main(void) {
    /* 1. Serial allocation starts at 1 and skips 0 on wraparound */
    unsigned int counter = 0;
    assert(wm_ping_next_serial(&counter) == 1UL);
    assert(wm_ping_next_serial(&counter) == 2UL);
    counter = UINT_MAX;
    assert(wm_ping_next_serial(&counter) == 1UL);
    assert(wm_ping_next_serial(NULL) == 0UL);

    /* 2. Reply matching checks both window and non-zero serial */
    Client c;
    memset(&c, 0, sizeof(c));
    c.win = 0x1234UL;
    c.ping_serial = 42UL;
    c.ping_sent_ms = 1000ULL;
    assert(wm_ping_match_reply(&c, 0x1234UL, 42UL) == 1);
    assert(wm_ping_match_reply(&c, 0x9999UL, 42UL) == 0);
    assert(wm_ping_match_reply(&c, 0x1234UL, 43UL) == 0);
    assert(wm_ping_match_reply(&c, 0x1234UL, 0UL) == 0);
    c.ping_serial = 0UL;
    assert(wm_ping_match_reply(&c, 0x1234UL, 0UL) == 0);
    assert(wm_ping_match_reply(NULL, 0x1234UL, 42UL) == 0);

    /* 3. Timeout check */
    c.ping_serial = 7UL;
    c.ping_sent_ms = 5000ULL;
    assert(wm_ping_is_timed_out(&c, 7999ULL, PING_TIMEOUT_MS) == 0);
    assert(wm_ping_is_timed_out(&c, 8000ULL, PING_TIMEOUT_MS) == 1);
    assert(wm_ping_is_timed_out(&c, 4999ULL, PING_TIMEOUT_MS) == 0);
    c.ping_serial = 0UL;
    assert(wm_ping_is_timed_out(&c, 99999ULL, PING_TIMEOUT_MS) == 0);
    assert(wm_ping_is_timed_out(NULL, 99999ULL, PING_TIMEOUT_MS) == 0);

    /* 4. Next timeout calculation & NULL safety */
    assert(wm_ping_next_timeout_ms(NULL, 5000ULL) == -1);
    assert(wm_ping_send(NULL, NULL, 5000ULL) == 0);
    assert(wm_ping_handle_reply(NULL, NULL) == 0);
    wm_ping_check_timeouts(NULL, 5000ULL);

    /* 5. Real timeout expiry, reply clearing, and next_timeout_ms with WmState */
    WmState st;
    memset(&st, 0, sizeof(st));
    st.root = 1;
    st.atoms.wm_protocols = 10;
    st.atoms.net_wm_ping = 11;
    Client p1, p2;
    memset(&p1, 0, sizeof(p1));
    memset(&p2, 0, sizeof(p2));
    p1.win = 0x101UL;
    p1.ping_serial = 5UL;
    p1.ping_sent_ms = 1000ULL;
    p1.next = &p2;
    p2.win = 0x202UL;
    p2.ping_serial = 6UL;
    p2.ping_sent_ms = 2000ULL;
    st.clients = &p1;

    assert(wm_ping_next_timeout_ms(&st, 1500ULL) == 2500);
    /* Mismatched reply ignored */
    XClientMessageEvent cm;
    memset(&cm, 0, sizeof(cm));
    cm.window = st.root;
    cm.message_type = st.atoms.wm_protocols;
    cm.format = 32;
    cm.data.l[0] = (long)st.atoms.net_wm_ping;
    cm.data.l[1] = 999L;
    cm.data.l[2] = (long)p1.win;
    assert(wm_ping_handle_reply(&st, &cm) == 0);
    assert(p1.ping_serial == 5UL);
    /* Matching reply clears pending ping, hung flag, and close_prompt_pending */
    p1.is_hung = 1;
    p1.close_prompt_pending = 1;
    cm.data.l[1] = 5L;
    assert(wm_ping_handle_reply(&st, &cm) == 1);
    assert(p1.ping_serial == 0UL && p1.is_hung == 0 && p1.close_prompt_pending == 0);
    /* Timeout marks p2 hung; prompt only opens if close_prompt_pending is set */
    p2.close_prompt_pending = 0;
    wm_ping_check_timeouts(&st, 5000ULL);
    assert(p2.is_hung == 1 && p2.ping_serial == 0UL);
    assert(wm_ping_should_open_prompt(&p2) == 0);
    p2.close_prompt_pending = 1;
    assert(wm_ping_should_open_prompt(&p2) == 1);
    assert(wm_ping_should_open_prompt(NULL) == 0);
    assert(wm_ping_next_timeout_ms(&st, 5000ULL) == -1);

    /* Format != 32 reply rejected */
    p1.ping_serial = 0x80000005UL;
    p1.ping_sent_ms = 5000ULL;
    cm.format = 16;
    cm.data.l[1] = (long)(int)0x80000005U;
    cm.data.l[2] = (long)p1.win;
    assert(wm_ping_handle_reply(&st, &cm) == 0);
    assert(p1.ping_serial == 0x80000005UL);

    /* LP64 sign-extended high-bit format-32 serial masked to 32 bits matches */
    cm.format = 32;
    cm.data.l[1] = (long)(int)0x80000005U;
    assert(wm_ping_handle_reply(&st, &cm) == 1);
    assert(p1.ping_serial == 0UL);

    /* None atom guard prevents false match */
    st.atoms.wm_protocols = None;
    p1.ping_serial = 9UL;
    cm.message_type = None;
    cm.data.l[0] = None;
    st.atoms.net_wm_ping = None;
    assert(wm_ping_handle_reply(&st, &cm) == 0);
    assert(p1.ping_serial == 9UL);

    printf("test_ping passed!\n");
    return 0;
}
