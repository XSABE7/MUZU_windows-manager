#!/bin/bash
# this for MUZU made in 2026-11-06 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -e

echo "Testing session script syntax..."
sh -n bin/muzu-session
bash -n bin/muzu-session

echo "Testing session script handles missing optional tools without legacy warnings..."
EMPTY_HOME=$(mktemp -d)
ERR_OUT=$(HOME="$EMPTY_HOME" DISPLAY="" PATH="/nonexistent" /bin/sh -c "bin/muzu-session 2>&1" || true)
rm -rf "$EMPTY_HOME"
! echo "$ERR_OUT" | grep -qE "tint2|picom|rofi|plank"

echo "Checking config existence..."
test -f config/muzuwm.conf
grep -q "enable_alttab" config/muzuwm.conf
test -f config/picom.conf
test ! -e config/rofi/config.rasi
test ! -e config/panel/tint2rc
! grep -qE "tint2|rofi|plank" bin/muzu-session
python3 -B -c "import py_compile; py_compile.compile('Python/muzuwm_settings.py', '/tmp/muzuwm_settings_check.pyc', doraise=True); py_compile.compile('Python/muzuwm_updater.py', '/tmp/muzuwm_updater_check.pyc', doraise=True); py_compile.compile('bin/muzu', '/tmp/muzu_cli_check.pyc', doraise=True)"
rm -f /tmp/muzuwm_settings_check.pyc /tmp/muzuwm_updater_check.pyc /tmp/muzu_cli_check.pyc
test -f desktop/muzuwm.desktop

echo "Testing DESTDIR install (including stale legacy mzml cleanup)..."
DEST="/tmp/muzu_test_install"
rm -rf "$DEST"
mkdir -p "$DEST/usr/bin"
printf '#!/bin/sh\n' > "$DEST/usr/bin/mzml"
chmod +x "$DEST/usr/bin/mzml"
make install DESTDIR="$DEST" PREFIX=/usr

test -x "$DEST/usr/bin/muzuwm"
test ! -e "$DEST/usr/bin/mzml"
test -x "$DEST/usr/bin/muzu-session"
test -x "$DEST/usr/bin/muzu"
test -x "$DEST/usr/bin/muzu-s"
test -x "$DEST/usr/bin/muzuwm-settings"
test -x "$DEST/usr/bin/muzuwm-updater"
test -f "$DEST/usr/share/xsessions/muzuwm.desktop"
test -d "$DEST/etc/muzuwm"
test -f "$DEST/etc/muzuwm/picom.conf"
test ! -e "$DEST/etc/muzuwm/tint2rc"
test ! -e "$DEST/etc/muzuwm/rofi"

"$DEST/usr/bin/muzu" --help >/dev/null
! grep -q "5\.2\.445720" bin/muzu
VER_OUT=$("$DEST/usr/bin/muzu" -v)
echo "$VER_OUT" | grep -qF "MUZUwm 0.5.11(12-20-2026)"
printf '#!/bin/sh\n' > "$DEST/usr/bin/mzml"
chmod +x "$DEST/usr/bin/mzml"
"$DEST/usr/bin/muzu" --uninstall --yes --prefix "$DEST/usr" >/dev/null
test ! -e "$DEST/usr/bin/muzuwm"
test ! -e "$DEST/usr/bin/mzml"
test ! -e "$DEST/usr/bin/muzu"
test ! -e "$DEST/usr/bin/muzu-s"
test ! -e "$DEST/usr/bin/muzuwm-updater"
test ! -e "$DEST/usr/share/xsessions/muzuwm.desktop"
test ! -e "$DEST/etc/muzuwm"

mkdir -p "$DEST/usr/bin"
printf '#!/bin/sh\n' > "$DEST/usr/bin/mzml"
chmod +x "$DEST/usr/bin/mzml"
make uninstall DESTDIR="$DEST" PREFIX=/usr
test ! -e "$DEST/usr/bin/mzml"

echo "Testing session script compositor launch, toggle, override, and duplicate guard..."
STUB_DIR=$(mktemp -d)
trap 'rm -rf "$STUB_DIR"' EXIT
mkdir -p "$STUB_DIR/bin" "$STUB_DIR/home/.config/muzuwm"
printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/bin/muzuwm"
printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/bin/id"
printf '#!/bin/sh\n[ "${STUB_PGREP_MATCH:-0}" = "1" ] && exit 0 || exit 1\n' > "$STUB_DIR/bin/pgrep"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/picom.log"\n' "$STUB_DIR" > "$STUB_DIR/bin/picom"
chmod +x "$STUB_DIR/bin/"*
printf '# stub picom.conf\n' > "$STUB_DIR/home/.config/muzuwm/picom.conf"
# (a) Default enabled launches picom once with user config
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/picom.log")" -eq 1
grep -q -- "--config $STUB_DIR/home/.config/muzuwm/picom.conf" "$STUB_DIR/picom.log"
# (b) enable_compositor=0 in muzuwm.conf suppresses launch
: > "$STUB_DIR/picom.log"
printf 'enable_compositor = 0\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/picom.log"
# (c) settings.conf overrides muzuwm.conf
printf 'enable_compositor = 1\n' > "$STUB_DIR/home/.config/muzuwm/settings.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/picom.log")" -eq 1
# (d) Existing picom process suppresses duplicate launch
: > "$STUB_DIR/picom.log"
STUB_PGREP_MATCH=1 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/picom.log"
# (e) MUZU_ENABLE_COMPOSITOR=0 env override suppresses launch even when settings.conf enables it
: > "$STUB_DIR/picom.log"
MUZU_ENABLE_COMPOSITOR=0 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/picom.log"
rm -rf "$STUB_DIR"
trap - EXIT

rm -rf "$DEST"
echo "test_session_install passed!"
