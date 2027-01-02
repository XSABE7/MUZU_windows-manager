#ifndef MUZUWM_I18N_H
#define MUZUWM_I18N_H

#define MUZUWM_TEXTDOMAIN "muzuwm"
#ifndef MUZUWM_LOCALE_DIR
#define MUZUWM_LOCALE_DIR "/usr/share/locale"
#endif

void muzu_i18n_init(const char *locale_dir);
const char *muzu_i18n_gettext(const char *msgid);

#define _(s) muzu_i18n_gettext(s)
#define N_(s) (s)

#endif /* MUZUWM_I18N_H */
