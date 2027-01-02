#!/bin/bash
# this for MUZU made in 2026-11-06 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -e
unset XDG_CONFIG_HOME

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
if command -v picom >/dev/null 2>&1 && command -v Xvfb >/dev/null 2>&1 && command -v timeout >/dev/null 2>&1; then
    echo "Smoke-checking config/picom.conf syntax with picom..."
    Xvfb :95 -screen 0 640x480x24 >/dev/null 2>&1 &
    XVFB_PID=$!
    sleep 0.2
    PICOM_ERR=$(DISPLAY=:95 timeout 1 picom --config config/picom.conf --backend dummy --log-level warn 2>&1 || true)
    kill "$XVFB_PID" 2>/dev/null || true
    wait "$XVFB_PID" 2>/dev/null || true
    ! echo "$PICOM_ERR" | grep -qiE "parse_config|invalid option|failed to get configuration|unknown option|syntax error|unexpected"
fi
test ! -e config/rofi/config.rasi
test ! -e config/panel/tint2rc
! grep -qE "tint2|rofi|plank" bin/muzu-session
! grep -q "mzshell" bin/muzu-session
! grep -qE "desktop_shell|MUZU_DESKTOP_SHELL|fluid-session|fluid-bar" bin/muzu-session
grep -q "enable_clipboard" config/muzuwm.conf
grep -q "polkit-mate-authentication-agent-1" bin/muzu-session
python3 -B -c "import py_compile; py_compile.compile('bin/muzu', '/tmp/muzu_cli_check.pyc', doraise=True)"
rm -f /tmp/muzu_cli_check.pyc
test ! -e Python/muzuwm_updater.py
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
test ! -e "$DEST/usr/bin/muzuwm-updater"
test -f "$DEST/usr/share/xsessions/muzuwm.desktop"
test ! -e "$DEST/usr/share/xdg-desktop-portal/muzuwm-portals.conf"
test -d "$DEST/etc/muzuwm"
test -f "$DEST/etc/muzuwm/shortcuts.conf"
test -f "$DEST/etc/muzuwm/picom.conf"
test -f "$DEST/usr/share/muzuwm/themes/Clearlooks-3.4/openbox-3/themerc"
test "$(find "$DEST/usr/share/muzuwm/themes" -name themerc | wc -l)" -eq 11
test ! -e "$DEST/etc/muzuwm/tint2rc"
test ! -e "$DEST/etc/muzuwm/rofi"

"$DEST/usr/bin/muzu" --help >/dev/null
! "$DEST/usr/bin/muzu" -u >/dev/null 2>&1
! "$DEST/usr/bin/muzu" --update >/dev/null 2>&1
! "$DEST/usr/bin/muzu" -c >/dev/null 2>&1
! grep -q "5\.2\.445720" bin/muzu
EXPECTED_VERSION=$(tr -d '\r\n' < VERSION)
VER_OUT=$("$DEST/usr/bin/muzu" -v)
echo "$VER_OUT" | grep -qF "MUZUwm $EXPECTED_VERSION"
! echo "$VER_OUT" | grep -qF "0.5.12(12-20-2026)"
printf '#!/bin/sh\n' > "$DEST/usr/bin/mzml"
chmod +x "$DEST/usr/bin/mzml"
"$DEST/usr/bin/muzu" --uninstall --yes --prefix "$DEST/usr" >/dev/null
test ! -e "$DEST/usr/bin/muzuwm"
test ! -e "$DEST/usr/bin/mzml"
test ! -e "$DEST/usr/bin/muzu"
test ! -e "$DEST/usr/bin/muzu-s"
test ! -e "$DEST/usr/bin/muzuwm-settings"
test ! -e "$DEST/usr/bin/muzuwm-updater"
test ! -e "$DEST/usr/share/xsessions/muzuwm.desktop"
test ! -e "$DEST/etc/muzuwm"

mkdir -p "$DEST/usr/bin"
printf '#!/bin/sh\n' > "$DEST/usr/bin/mzml"
chmod +x "$DEST/usr/bin/mzml"
make uninstall DESTDIR="$DEST" PREFIX=/usr
test ! -e "$DEST/usr/bin/mzml"
test ! -e "$DEST/usr/bin/muzuwm-settings"
test ! -e "$DEST/usr/share/muzuwm/themes"

echo "Testing session script compositor launch, toggle, override, and duplicate guard..."
STUB_DIR=$(mktemp -d)
trap 'rm -rf "$STUB_DIR"' EXIT
mkdir -p "$STUB_DIR/bin" "$STUB_DIR/home/.config/muzuwm"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/muzuwm.log"\nprintf "muzuwm %%s\\n" "$*" >> "%s/order.log"\nexit 0\n' "$STUB_DIR" "$STUB_DIR" > "$STUB_DIR/bin/muzuwm"
printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/bin/id"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/pgrep.log"\n[ "${STUB_PGREP_MATCH:-0}" = "1" ] && exit 0 || exit 1\n' "$STUB_DIR" > "$STUB_DIR/bin/pgrep"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/picom.log"\nprintf "picom %%s\\n" "$*" >> "%s/order.log"\n' "$STUB_DIR" "$STUB_DIR" > "$STUB_DIR/bin/picom"
chmod +x "$STUB_DIR/bin/"*
printf '# stub picom.conf\n' > "$STUB_DIR/home/.config/muzuwm/picom.conf"
# (a) Default enabled invokes muzuwm --gen-picom-config before launching picom once with user config
: > "$STUB_DIR/muzuwm.log"
: > "$STUB_DIR/order.log"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/picom.log")" -eq 1
grep -q -- "--config $STUB_DIR/home/.config/muzuwm/picom.conf" "$STUB_DIR/picom.log"
grep -qx -- "--gen-picom-config" "$STUB_DIR/muzuwm.log"
test "$(head -n 1 "$STUB_DIR/order.log")" = "muzuwm --gen-picom-config"
# (b) enable_compositor=0 in muzuwm.conf suppresses launch and --gen-picom-config
: > "$STUB_DIR/picom.log"
: > "$STUB_DIR/muzuwm.log"
printf 'enable_compositor = 0\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/picom.log"
! grep -qx -- "--gen-picom-config" "$STUB_DIR/muzuwm.log"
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
: > "$STUB_DIR/muzuwm.log"
MUZU_ENABLE_COMPOSITOR=0 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/picom.log"
! grep -qx -- "--gen-picom-config" "$STUB_DIR/muzuwm.log"
# (f) When both picom.conf and picom.generated.conf exist, picom.conf wins
: > "$STUB_DIR/picom.log"
: > "$STUB_DIR/muzuwm.log"
: > "$STUB_DIR/order.log"
printf '# stub picom.generated.conf\n' > "$STUB_DIR/home/.config/muzuwm/picom.generated.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/picom.log")" -eq 1
grep -q -- "--config $STUB_DIR/home/.config/muzuwm/picom.conf" "$STUB_DIR/picom.log"
# (g) When only picom.generated.conf exists, muzuwm --gen-picom-config runs before picom and picom.generated.conf is passed
rm -f "$STUB_DIR/home/.config/muzuwm/picom.conf"
: > "$STUB_DIR/picom.log"
: > "$STUB_DIR/muzuwm.log"
: > "$STUB_DIR/order.log"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/picom.log")" -eq 1
grep -q -- "--config $STUB_DIR/home/.config/muzuwm/picom.generated.conf" "$STUB_DIR/picom.log"
grep -qx -- "--gen-picom-config" "$STUB_DIR/muzuwm.log"
test "$(head -n 1 "$STUB_DIR/order.log")" = "muzuwm --gen-picom-config"
rm -rf "$STUB_DIR"
trap - EXIT

echo "Testing session script D-Bus env sync, polkit, clipboard daemon, and XDG autostart..."
STUB_DIR=$(mktemp -d)
trap 'rm -rf "$STUB_DIR"' EXIT
mkdir -p "$STUB_DIR/bin" "$STUB_DIR/home/.config/muzuwm"
printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/bin/muzuwm"
printf '#!/bin/sh\necho 1000\n' > "$STUB_DIR/bin/id"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/pgrep.log"\n[ "${STUB_PGREP_MATCH:-0}" = "1" ] && exit 0 || exit 1\n' "$STUB_DIR" > "$STUB_DIR/bin/pgrep"
cat << EOF > "$STUB_DIR/bin/dbus-update-activation-environment"
#!/bin/sh
printf "%s\n" "\$*" >> "$STUB_DIR/dbus.log"
if [ "\${STUB_DBUS_SYSTEMD_FAIL:-0}" = "1" ] && [ "\${1:-}" = "--systemd" ]; then
    exit 1
fi
exit 0
EOF
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/lxpolkit.log"\n' "$STUB_DIR" > "$STUB_DIR/bin/lxpolkit"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/copyq.log"\n' "$STUB_DIR" > "$STUB_DIR/bin/copyq"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/clipman.log"\n' "$STUB_DIR" > "$STUB_DIR/bin/xfce4-clipman"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> "%s/dex.log"\n' "$STUB_DIR" > "$STUB_DIR/bin/dex"
chmod +x "$STUB_DIR/bin/"*

# (1) Default: dbus sync, polkit=1 (lxpolkit once), clipboard=1 (copyq preferred over xfce4-clipman), xdg_autostart=0 (dex skipped)
: > "$STUB_DIR/pgrep.log"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/dbus.log")" -eq 1
grep -q -- "--systemd DISPLAY XAUTHORITY XDG_CURRENT_DESKTOP XDG_SESSION_DESKTOP" "$STUB_DIR/dbus.log"
test "$(wc -l < "$STUB_DIR/lxpolkit.log")" -eq 1
test "$(wc -l < "$STUB_DIR/copyq.log")" -eq 1
test ! -s "$STUB_DIR/clipman.log"
test ! -s "$STUB_DIR/dex.log"
grep -q -- "-u 1000 -f .*polkit-mate-authentication-agent-1" "$STUB_DIR/pgrep.log"
grep -qx -- "-u 1000 -x copyq" "$STUB_DIR/pgrep.log"
grep -qx -- "-u 1000 -x xfce4-clipman" "$STUB_DIR/pgrep.log"

# (2) dbus-update-activation-environment fallback when --systemd returns 1
: > "$STUB_DIR/dbus.log"
: > "$STUB_DIR/lxpolkit.log"
: > "$STUB_DIR/copyq.log"
STUB_DBUS_SYSTEMD_FAIL=1 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/dbus.log")" -eq 2
grep -qx -- "--systemd DISPLAY XAUTHORITY XDG_CURRENT_DESKTOP XDG_SESSION_DESKTOP" "$STUB_DIR/dbus.log"
grep -qx -- "DISPLAY XAUTHORITY XDG_CURRENT_DESKTOP XDG_SESSION_DESKTOP" "$STUB_DIR/dbus.log"

# (3) enable_polkit = 0 suppresses lxpolkit
: > "$STUB_DIR/lxpolkit.log"
printf 'enable_polkit = 0\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/lxpolkit.log"

# (4) STUB_PGREP_MATCH=1 suppresses duplicate lxpolkit and copyq launch
: > "$STUB_DIR/lxpolkit.log"
: > "$STUB_DIR/copyq.log"
printf 'enable_polkit = 1\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
STUB_PGREP_MATCH=1 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/lxpolkit.log"
test ! -s "$STUB_DIR/copyq.log"

# (5) MUZU_ENABLE_CLIPBOARD=0 suppresses clipboard launch even when config enables it
: > "$STUB_DIR/copyq.log"
: > "$STUB_DIR/clipman.log"
printf 'enable_clipboard = 1\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
MUZU_ENABLE_CLIPBOARD=0 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/copyq.log"
test ! -s "$STUB_DIR/clipman.log"

# (6) When copyq is absent and xfce4-clipman is present, xfce4-clipman launches once
rm -f "$STUB_DIR/bin/copyq"
: > "$STUB_DIR/clipman.log"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/clipman.log")" -eq 1

# (7) MUZU_ENABLE_XDG_AUTOSTART=1 launches dex --autostart --environment MUZUwm once
: > "$STUB_DIR/dex.log"
MUZU_ENABLE_XDG_AUTOSTART=1 HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test "$(wc -l < "$STUB_DIR/dex.log")" -eq 1
grep -qx -- "--autostart --environment MUZUwm" "$STUB_DIR/dex.log"

# (8) enable_clipboard = 0 in config file suppresses clipboard daemon launch
: > "$STUB_DIR/clipman.log"
printf 'enable_clipboard = 0\n' > "$STUB_DIR/home/.config/muzuwm/muzuwm.conf"
HOME="$STUB_DIR/home" PATH="$STUB_DIR/bin:/usr/bin:/bin" /bin/sh bin/muzu-session
sleep 0.1
test ! -s "$STUB_DIR/clipman.log"

rm -rf "$STUB_DIR"
trap - EXIT

echo "Testing wm_spawn_launcher fallback chain (rofi -> xfce4-appfinder -> dmenu_run)..."
LDIR=$(mktemp -d)
trap 'rm -rf "$LDIR"' EXIT
mkdir -p "$LDIR/bin"
cat << 'EOF' > "$LDIR/print_launcher.c"
#include <stdio.h>
#include "actions.h"
int main(void) {
    puts(WM_LAUNCHER_CMD);
    return 0;
}
EOF
${CC:-gcc} -Iinclude -Isrc $(pkg-config --cflags x11 xrandr xext glib-2.0 pangoxft xft) "$LDIR/print_launcher.c" -o "$LDIR/print_launcher"
LAUNCHER_CMD=$("$LDIR/print_launcher")
printf '#!/bin/sh\nprintf "rofi %%s\\n" "$*" >> "%s/launcher.log"\n' "$LDIR" > "$LDIR/bin/rofi"
printf '#!/bin/sh\nprintf "appfinder %%s\\n" "$*" >> "%s/launcher.log"\n' "$LDIR" > "$LDIR/bin/xfce4-appfinder"
printf '#!/bin/sh\nprintf "dmenu %%s\\n" "$*" >> "%s/launcher.log"\n' "$LDIR" > "$LDIR/bin/dmenu_run"
chmod +x "$LDIR/bin/"*

# (a) All three present -> rofi -show drun
: > "$LDIR/launcher.log"
PATH="$LDIR/bin" /bin/sh -c "$LAUNCHER_CMD"
test "$(cat "$LDIR/launcher.log")" = "rofi -show drun"
# (b) No rofi -> xfce4-appfinder --collapsed
rm -f "$LDIR/bin/rofi"
: > "$LDIR/launcher.log"
PATH="$LDIR/bin" /bin/sh -c "$LAUNCHER_CMD"
test "$(cat "$LDIR/launcher.log")" = "appfinder --collapsed"
# (c) Only dmenu_run -> dmenu_run
rm -f "$LDIR/bin/xfce4-appfinder"
: > "$LDIR/launcher.log"
PATH="$LDIR/bin" /bin/sh -c "$LAUNCHER_CMD"
test "$(cat "$LDIR/launcher.log")" = "dmenu "
# (d) None present -> clean exit 0, nothing invoked
rm -f "$LDIR/bin/dmenu_run"
: > "$LDIR/launcher.log"
PATH="$LDIR/bin" /bin/sh -c "$LAUNCHER_CMD"
test ! -s "$LDIR/launcher.log"

rm -rf "$LDIR"
trap - EXIT

rm -rf "$DEST"

echo "Testing VERSION single source of truth..."
EXPECTED_VERSION=$(tr -d '\r\n' < VERSION)
test -n "$EXPECTED_VERSION"
test "$(./muzuwm --version)" = "MUZUwm $EXPECTED_VERSION"
test "$(./muzuwm -v)" = "MUZUwm $EXPECTED_VERSION"
MUZU_VER_OUT=$(python3 bin/muzu -v)
echo "$MUZU_VER_OUT" | grep -qF "$EXPECTED_VERSION"
! echo "$MUZU_VER_OUT" | grep -qF "0.5.12(12-20-2026)"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
make install DESTDIR="$TMP" >/dev/null
test -f "$TMP/etc/muzuwm/VERSION"
cmp -s VERSION "$TMP/etc/muzuwm/VERSION"
rm -rf "$TMP"
trap - EXIT

echo "Testing --gen-picom-config CLI and config/picom.conf rules..."
! grep -q "inactive-opacity" config/picom.conf
! grep -q "dim = 0.04;" config/picom.conf
grep -q "opacity = 0.94;" config/picom.conf
FULLSCREEN_LINE=$(grep -n 'match = "fullscreen";' config/picom.conf | cut -d: -f1)
LAST_SLIDE_LINE=$(grep -n '_MUZU_WS_SLIDE' config/picom.conf | tail -n 1 | cut -d: -f1)
test -n "$FULLSCREEN_LINE"
test -n "$LAST_SLIDE_LINE"
test "$FULLSCREEN_LINE" -gt "$LAST_SLIDE_LINE"
sed -n "${FULLSCREEN_LINE},\$p" config/picom.conf | grep -q 'animations = ();'

GEN_HOME=$(mktemp -d)
trap 'rm -rf "$GEN_HOME"' EXIT
HOME="$GEN_HOME" ./muzuwm --gen-picom-config
test -f "$GEN_HOME/.config/muzuwm/picom.generated.conf"
HOME="$GEN_HOME" ./muzuwm --gen-picom-config
if command -v picom >/dev/null 2>&1 && command -v Xvfb >/dev/null 2>&1 && command -v timeout >/dev/null 2>&1; then
    Xvfb :96 -screen 0 640x480x24 >/dev/null 2>&1 &
    XVFB_PID=$!
    sleep 0.2
    PICOM_GEN_ERR=$(DISPLAY=:96 timeout 1 picom --config "$GEN_HOME/.config/muzuwm/picom.generated.conf" --backend dummy --log-level warn 2>&1 || true)
    kill "$XVFB_PID" 2>/dev/null || true
    wait "$XVFB_PID" 2>/dev/null || true
    ! echo "$PICOM_GEN_ERR" | grep -qiE "parse_config|invalid option|failed to get configuration|unknown option|syntax error|unexpected"
fi
set +e
GEN_FAIL_ERR=$(env -u HOME -u XDG_CONFIG_HOME ./muzuwm --gen-picom-config 2>&1)
GEN_FAIL_RC=$?
set -e
test "$GEN_FAIL_RC" -eq 1
echo "$GEN_FAIL_ERR" | grep -qi "warning"
rm -rf "$GEN_HOME"
trap - EXIT

echo "test_session_install passed!"
