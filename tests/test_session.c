#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "session.h"

int main(void) {
    /* 1. Client ID validation */
    assert(session_validate_client_id("10c8b2c4e1000170000000000000001") == 1);
    assert(session_validate_client_id("abc-123_XYZ.0") == 1);
    assert(session_validate_client_id("") == 0);
    assert(session_validate_client_id(NULL) == 0);
    assert(session_validate_client_id("has space") == 0);
    assert(session_validate_client_id("bad\nline") == 0);
    assert(session_validate_client_id("bad\x01id") == 0);
    assert(session_validate_client_id("bad\x7fid") == 0);

    char max_id[SESSION_MAX_CLIENT_ID + 1];
    memset(max_id, 'a', SESSION_MAX_CLIENT_ID);
    max_id[SESSION_MAX_CLIENT_ID] = '\0';
    assert(session_validate_client_id(max_id) == 1);

    char too_long[SESSION_MAX_CLIENT_ID + 2];
    memset(too_long, 'a', SESSION_MAX_CLIENT_ID + 1);
    too_long[SESSION_MAX_CLIENT_ID + 1] = '\0';
    assert(session_validate_client_id(too_long) == 0);

    /* 2. Init with SESSION_MANAGER unset stays cleanly disconnected (fd == -1) */
    unsetenv("SESSION_MANAGER");
    SessionState ss;
    memset(&ss, 0x5A, sizeof(ss));
    assert(session_init(&ss, "test-id-1", "muzuwm", NULL) == 0);
    assert(ss.fd == -1);
    assert(ss.connected == 0);
    assert(strcmp(ss.client_id, "test-id-1") == 0);
    assert(session_process_events(&ss) == 0);
    session_publish_client_id(NULL, None, None, None, &ss);
    session_shutdown(&ss);
    session_shutdown(NULL);

    printf("test_session passed!\n");
    return 0;
}
