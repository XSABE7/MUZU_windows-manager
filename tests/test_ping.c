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

    printf("test_ping passed!\n");
    return 0;
}
