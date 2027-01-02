#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "i18n.h"

static int is_valid_utf8(const char *s) {
    if (!s) return 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0x80) {
            p++;
        } else if ((*p & 0xE0) == 0xC0) {
            if ((p[1] & 0xC0) != 0x80) return 0;
            p += 2;
        } else if ((*p & 0xF0) == 0xE0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) return 0;
            p += 3;
        } else if ((*p & 0xF8) == 0xF0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 || (p[3] & 0xC0) != 0x80) return 0;
            p += 4;
        } else {
            return 0;
        }
    }
    return 1;
}

static void test_i18n_fallback_english(void) {
    setenv("LC_ALL", "C", 1);
    setenv("LANGUAGE", "C", 1);
    muzu_i18n_init("/nonexistent/muzuwm/locale");
    assert(strcmp(_("Settings"), "Settings") == 0);
    assert(strcmp(muzu_i18n_gettext(NULL), "") == 0);
    static const char *const sample = N_("Settings");
    assert(strcmp(sample, "Settings") == 0);
    printf("PASS: test_i18n_fallback_english\n");
}

static void test_i18n_loads_thai_mo(void) {
    setenv("LC_ALL", "en_US.UTF-8", 1);
    setenv("LANGUAGE", "th", 1);
    muzu_i18n_init("./po");
    const char *s = _("Settings");
    assert(s != NULL && s[0] != '\0');
    assert(is_valid_utf8(s));
    assert(strcmp(s, "Settings") != 0);
    assert(strcmp(s, "การตั้งค่า") == 0);
    printf("PASS: test_i18n_loads_thai_mo (%s)\n", s);
}

static void test_i18n_unknown_key_passthrough(void) {
    assert(strcmp(_("__no_such_key__"), "__no_such_key__") == 0);
    printf("PASS: test_i18n_unknown_key_passthrough\n");
}

int main(void) {
    test_i18n_fallback_english();
    test_i18n_loads_thai_mo();
    test_i18n_unknown_key_passthrough();
    printf("test_i18n passed!\n");
    return 0;
}
