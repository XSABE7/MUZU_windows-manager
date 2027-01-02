#ifndef MUZU_STR_UTIL_H
#define MUZU_STR_UTIL_H

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static inline char *str_trim_inplace(char *s) {
    if (!s) return NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static inline void file_discard_rest_of_line(FILE *f, const char *buf) {
    if (!f || !buf || strchr(buf, '\n') != NULL || feof(f) || ferror(f)) return;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {}
}

#endif /* MUZU_STR_UTIL_H */
