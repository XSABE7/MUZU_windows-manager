// this for MUZU made in 2026-12-28 by peachyx86SABE7, Fix and verify by Gemini 4 Helium and peachyX86SABE7
// MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "startup_notify.h"

static void test_parse_message(void) {
    SnParsedMsg m;

    /* Valid new with escaped quotes in NAME and SILENT=0 */
    assert(sn_parse_message("new: ID=app-123 NAME=\"My \\\"App\\\"\" SILENT=0", &m) == 1);
    assert(m.action == SN_ACT_NEW);
    assert(strcmp(m.id, "app-123") == 0);
    assert(m.has_silent == 1);
    assert(m.silent == 0);

    /* Valid new with SILENT=1 */
    assert(sn_parse_message("new: ID=bg SILENT=1", &m) == 1);
    assert(m.action == SN_ACT_NEW);
    assert(strcmp(m.id, "bg") == 0);
    assert(m.has_silent == 1);
    assert(m.silent == 1);

    /* Valid new with quoted/escaped ID */
    assert(sn_parse_message("new: ID=\"a b\\\\c\\\"d\"", &m) == 1);
    assert(m.action == SN_ACT_NEW);
    assert(strcmp(m.id, "a b\\c\"d") == 0);
    assert(m.has_silent == 0);

    /* Valid change */
    assert(sn_parse_message("change: ID=app-123 SILENT=1", &m) == 1);
    assert(m.action == SN_ACT_CHANGE);
    assert(strcmp(m.id, "app-123") == 0);
    assert(m.has_silent == 1);
    assert(m.silent == 1);

    /* Valid remove */
    assert(sn_parse_message("remove: ID=app-123", &m) == 1);
    assert(m.action == SN_ACT_REMOVE);
    assert(strcmp(m.id, "app-123") == 0);
    assert(m.has_silent == 0);

    /* Reject missing ID */
    assert(sn_parse_message("new: NAME=Foo SILENT=0", &m) == 0);

    /* Reject empty ID */
    assert(sn_parse_message("new: ID= SILENT=0", &m) == 0);
    assert(sn_parse_message("new: ID=\"\" SILENT=0", &m) == 0);

    /* Reject unknown prefix */
    assert(sn_parse_message("bogus: ID=app-1", &m) == 0);
    assert(sn_parse_message("ID=app-1", &m) == 0);

    /* Reject NULL args */
    assert(sn_parse_message(NULL, &m) == 0);
    assert(sn_parse_message("new: ID=app-1", NULL) == 0);

    /* Reject overlong ID (>= STARTUP_MAX_ID_LEN) */
    char long_msg[STARTUP_MAX_ID_LEN + 64];
    strcpy(long_msg, "new: ID=");
    size_t prefix_len = strlen(long_msg);
    memset(long_msg + prefix_len, 'x', STARTUP_MAX_ID_LEN);
    long_msg[prefix_len + STARTUP_MAX_ID_LEN] = '\0';
    assert(sn_parse_message(long_msg, &m) == 0);

    /* Accept max valid ID (STARTUP_MAX_ID_LEN - 1) */
    long_msg[prefix_len + STARTUP_MAX_ID_LEN - 1] = '\0';
    assert(sn_parse_message(long_msg, &m) == 1);
    assert(strlen(m.id) == STARTUP_MAX_ID_LEN - 1);
}

static void test_feed_chunk(void) {
    SnState sn;
    sn_state_reset(&sn);

    char out[STARTUP_MAX_MSG_LEN];
    const char *full = "new: ID=multi-123 NAME=\"Chunked App\" SILENT=0";
    size_t total = strlen(full) + 1; /* include NUL */

    /* Feed 20-byte chunks */
    int done = 0;
    size_t off = 0;
    while (off < total) {
        char chunk[20];
        memset(chunk, 0, sizeof(chunk));
        size_t n = total - off;
        if (n > 20) n = 20;
        memcpy(chunk, full + off, n);
        int is_begin = (off == 0) ? 1 : 0;
        int rc = sn_feed_chunk(&sn, (Window)0x1234, chunk, is_begin, out, sizeof(out));
        off += n;
        if (off < total) {
            assert(rc == 0);
        } else {
            assert(rc == 1);
            done = 1;
        }
    }
    assert(done == 1);
    assert(strcmp(out, full) == 0);

    /* Orphan continuation with no active slot must be ignored */
    char cont[20];
    memset(cont, 'a', sizeof(cont));
    cont[19] = '\0';
    assert(sn_feed_chunk(&sn, (Window)0x9999, cont, 0, out, sizeof(out)) == 0);

    /* Overflow (> STARTUP_MAX_MSG_LEN bytes without NUL) must discard safely */
    char fill[20];
    memset(fill, 'A', sizeof(fill));
    int got_msg = 0;
    int num_chunks = (STARTUP_MAX_MSG_LEN / 20) + 5;
    for (int i = 0; i < num_chunks; i++) {
        int rc = sn_feed_chunk(&sn, (Window)0x5555, fill, (i == 0), out, sizeof(out));
        if (rc) got_msg = 1;
    }
    assert(got_msg == 0);

    /* Trailing NUL chunk after overflow must be ignored (slot was discarded) */
    char end[20];
    memset(end, 0, sizeof(end));
    assert(sn_feed_chunk(&sn, (Window)0x5555, end, 0, out, sizeof(out)) == 0);

    /* Subsequent begin on same sender works cleanly */
    const char *short_msg = "remove: ID=ok";
    char sbuf[20];
    memset(sbuf, 0, sizeof(sbuf));
    memcpy(sbuf, short_msg, strlen(short_msg) + 1);
    assert(sn_feed_chunk(&sn, (Window)0x5555, sbuf, 1, out, sizeof(out)) == 1);
    assert(strcmp(out, short_msg) == 0);
}

static void test_apply_and_pending(void) {
    SnState sn;
    SnParsedMsg m;
    sn_state_reset(&sn);

    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 1000ULL) == -1);

    /* remove: before new: is a safe no-op */
    assert(sn_parse_message("remove: ID=early", &m) == 1);
    sn_apply_message(&sn, &m, 1000ULL);
    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 1000ULL) == -1);

    /* change: for unseen ID must NOT create an entry */
    assert(sn_parse_message("change: ID=ghost SILENT=0", &m) == 1);
    sn_apply_message(&sn, &m, 1000ULL);
    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 1000ULL) == -1);

    /* new: non-silent -> visible pending = 1 */
    assert(sn_parse_message("new: ID=app-1 SILENT=0", &m) == 1);
    sn_apply_message(&sn, &m, 1000ULL);
    assert(sn_has_visible_pending(&sn) == 1);
    assert(sn_next_timeout_ms(&sn, 1000ULL) == (int)STARTUP_TIMEOUT_MS);

    /* Duplicate new: with SILENT=1 drops visible pending to 0 */
    assert(sn_parse_message("new: ID=app-1 SILENT=1", &m) == 1);
    sn_apply_message(&sn, &m, 2000ULL);
    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 2000ULL) == (int)STARTUP_TIMEOUT_MS);

    /* Duplicate new: with SILENT=0 raises visible pending back to 1 */
    assert(sn_parse_message("new: ID=app-1 SILENT=0", &m) == 1);
    sn_apply_message(&sn, &m, 3000ULL);
    assert(sn_has_visible_pending(&sn) == 1);
    assert(sn_next_timeout_ms(&sn, 3000ULL) == (int)STARTUP_TIMEOUT_MS);

    /* change: without SILENT refreshes deadline and keeps silent=0 */
    assert(sn_parse_message("change: ID=app-1", &m) == 1);
    sn_apply_message(&sn, &m, 5000ULL);
    assert(sn_has_visible_pending(&sn) == 1);
    assert(sn_next_timeout_ms(&sn, 6000ULL) == (int)(STARTUP_TIMEOUT_MS - 1000ULL));

    /* change: with SILENT=1 updates silent and refreshes deadline */
    assert(sn_parse_message("change: ID=app-1 SILENT=1", &m) == 1);
    sn_apply_message(&sn, &m, 7000ULL);
    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 7000ULL) == (int)STARTUP_TIMEOUT_MS);

    /* new: SILENT=1 keeps visible pending 0 */
    sn_state_reset(&sn);
    assert(sn_parse_message("new: ID=bg SILENT=1", &m) == 1);
    sn_apply_message(&sn, &m, 1000ULL);
    assert(sn_has_visible_pending(&sn) == 0);

    /* Inserting STARTUP_MAX_PENDING + 5 distinct entries never overflows and evicts oldest */
    sn_state_reset(&sn);
    for (int i = 0; i < STARTUP_MAX_PENDING + 5; i++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "new: ID=id-%d SILENT=0", i);
        assert(sn_parse_message(buf, &m) == 1);
        sn_apply_message(&sn, &m, 1000ULL + (unsigned long long)i * 100ULL);
    }
    int active_count = 0;
    int found_oldest = 0;
    int found_newest = 0;
    for (int i = 0; i < STARTUP_MAX_PENDING; i++) {
        if (sn.entries[i].active) {
            active_count++;
            if (strcmp(sn.entries[i].id, "id-0") == 0) found_oldest = 1;
            if (strcmp(sn.entries[i].id, "id-36") == 0) found_newest = 1;
        }
    }
    assert(active_count == STARTUP_MAX_PENDING);
    assert(found_oldest == 0);
    assert(found_newest == 1);
}

static void test_expire_and_timeout(void) {
    SnState sn;
    SnParsedMsg m;
    sn_state_reset(&sn);

    assert(sn_next_timeout_ms(&sn, 100ULL) == -1);
    assert(sn_expire(&sn, 100ULL) == 0);

    assert(sn_parse_message("new: ID=early SILENT=0", &m) == 1);
    sn_apply_message(&sn, &m, 1000ULL); /* deadline 16000 */
    assert(sn_parse_message("new: ID=late SILENT=0", &m) == 1);
    sn_apply_message(&sn, &m, 5000ULL); /* deadline 20000 */

    assert(sn_next_timeout_ms(&sn, 11000ULL) == 5000);
    assert(sn_expire(&sn, 15999ULL) == 0);
    assert(sn_has_visible_pending(&sn) == 1);

    /* Exact deadline expires first entry */
    assert(sn_expire(&sn, 16000ULL) == 1);
    assert(sn_has_visible_pending(&sn) == 1);
    assert(sn_next_timeout_ms(&sn, 16000ULL) == 4000);

    /* Past second deadline expires remaining entry */
    assert(sn_expire(&sn, 20000ULL) == 1);
    assert(sn_has_visible_pending(&sn) == 0);
    assert(sn_next_timeout_ms(&sn, 20000ULL) == -1);
}

static void test_format_remove_msg(void) {
    char buf[256];

    assert(sn_format_remove_msg("abc", buf, sizeof(buf)) > 0);
    assert(strcmp(buf, "remove: ID=abc") == 0);

    assert(sn_format_remove_msg("a b\\c\"d", buf, sizeof(buf)) > 0);
    assert(strcmp(buf, "remove: ID=\"a b\\\\c\\\"d\"") == 0);

    /* Round-trip through parser */
    SnParsedMsg parsed;
    assert(sn_parse_message(buf, &parsed) == 1);
    assert(parsed.action == SN_ACT_REMOVE);
    assert(strcmp(parsed.id, "a b\\c\"d") == 0);

    /* Buffer too small fails cleanly */
    char tiny[8];
    assert(sn_format_remove_msg("abcdef", tiny, sizeof(tiny)) < 0);
    assert(tiny[0] == '\0');
}

int main(void) {
    test_parse_message();
    test_feed_chunk();
    test_apply_and_pending();
    test_expire_and_timeout();
    test_format_remove_msg();
    printf("test_startup_notify passed!\n");
    return 0;
}
