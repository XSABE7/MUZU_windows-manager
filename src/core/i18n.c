#include "i18n.h"

#if defined(ENABLE_NLS) && ENABLE_NLS
#include <libintl.h>
#include <locale.h>

void muzu_i18n_init(const char *locale_dir) {
    setlocale(LC_ALL, "");
    if (locale_dir && locale_dir[0] != '\0') {
        bindtextdomain(MUZUWM_TEXTDOMAIN, locale_dir);
    }
#ifdef MUZUWM_LOCALE_DIR
    else {
        bindtextdomain(MUZUWM_TEXTDOMAIN, MUZUWM_LOCALE_DIR);
    }
#endif
    bind_textdomain_codeset(MUZUWM_TEXTDOMAIN, "UTF-8");
    textdomain(MUZUWM_TEXTDOMAIN);
}

const char *muzu_i18n_gettext(const char *msgid) {
    if (!msgid) return "";
    return gettext(msgid);
}
#else
void muzu_i18n_init(const char *locale_dir) {
    (void)locale_dir;
}

const char *muzu_i18n_gettext(const char *msgid) {
    if (!msgid) return "";
    return msgid;
}
#endif
