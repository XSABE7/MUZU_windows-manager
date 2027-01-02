# Localization (GNU `gettext`)

MUZUwm uses GNU `gettext` with a shared `"muzuwm"` textdomain covering both `muzuwm` and `muzuwm-settings`. **Thai (`po/th.po`)** is the first bundled translation.

Text rendering uses `pangoxft` and `xft` (with HarfBuzz/libthai shaping), and window title truncation is **UTF-8 codepoint-boundary safe** so Thai combining vowels and tone marks are never split mid-character.

## Previewing & Building Translations

```sh
LANGUAGE=th muzuwm-settings   # Preview Thai UI
make pot                      # Extract po/muzuwm.pot
make update-po                # Merge po/muzuwm.pot into po/*.po
make po                       # Compile po/<lang>/LC_MESSAGES/muzuwm.mo
```

## Adding a New Language

1. Add the ISO language code (e.g., `ja`, `de`) to `po/LINGUAS`.
2. Copy `po/muzuwm.pot` to `po/<lang>.po`.
3. Translate the `msgstr` entries in `po/<lang>.po`.
4. Run `make po` to compile `po/<lang>/LC_MESSAGES/muzuwm.mo`.
5. Test with `LANGUAGE=<lang> muzuwm-settings` and run `make all tests po` (`test_i18n`).
