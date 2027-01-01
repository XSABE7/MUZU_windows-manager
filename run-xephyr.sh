#!/usr/bin/env bash
# this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -e

# Support resolution argument: default to 1280x700 (fits cleanly inside 1366x768 host screens), allow 800x600, 1366x768, 1920x1080, etc.
# Optional flags: --no-picom (disable compositor inside Xephyr), --no-glamor (disable Xephyr glamor acceleration)
RES="1280x700"
USE_GLAMOR="${MUZU_XEPHYR_GLAMOR:-1}"
export MUZU_ENABLE_COMPOSITOR="${MUZU_ENABLE_COMPOSITOR:-0}"
for _arg in "$@"; do
    case "$_arg" in
        --no-picom) export MUZU_ENABLE_COMPOSITOR=0 ;;
        --no-glamor) USE_GLAMOR=0 ;;
        800) RES="800x600" ;;
        1366) RES="1366x768" ;;
        1080|1920) RES="1920x1080" ;;
        *x*) RES="$_arg" ;;
    esac
done

# Build the window manager
make muzuwm

XEPHYR_ARGS="-br -noreset -screen $RES"
if [ "$USE_GLAMOR" = "1" ] && Xephyr -help 2>&1 | grep -q -- "-glamor"; then
    XEPHYR_ARGS="$XEPHYR_ARGS -glamor"
fi

PICOM_LOG=$(mktemp "${XDG_RUNTIME_DIR:-/tmp}/muzu-xephyr-picom.XXXXXX.log")
echo "========================================================"
echo " Starting nested X11 server (Xephyr $XEPHYR_ARGS) on DISPLAY=:2..."
echo " Usage: ./run-xephyr.sh [resolution] [--no-picom] [--no-glamor]"
echo "========================================================"
# shellcheck disable=SC2086
Xephyr $XEPHYR_ARGS :2 &
XEPHYR_PID=$!
sleep 1

echo "Starting MUZUwm Session on DISPLAY=:2 (picom log: $PICOM_LOG)..."
DISPLAY=:2 PATH="$PWD/bin:$PWD:$PATH" MUZU_PICOM_LOG="$PICOM_LOG" setsid bin/muzu-session &
WM_PID=$!
sleep 0.5

echo ""
echo "========================================================"
echo " MUZUwm is now running inside the Xephyr window ($RES)!"
echo " Things you can test with your mouse and keyboard:"
echo " 1. Windows open floating; mouse-snapping preview when dragged to edges"
echo " 2. Super+Left / Super+Right tile 50/50, Super+Up maximize, Super+Down float"
echo " 3. Super+Return opens terminal, Super+q/x closes, Super+z minimizes"
echo " 4. Right-click desktop opens menu (Terminal, Internet, Settings)"
echo " 5. Dynamic EWMH Struts support for external bars/shells (e.g. MZshell)"
echo "========================================================"
echo "Press Ctrl+C to close test environment."

cleanup() {
    echo "Stopping test environment..."
    kill -- "-$WM_PID" 2>/dev/null || kill "$WM_PID" 2>/dev/null || true
    kill "$XEPHYR_PID" 2>/dev/null || true
    wait "$WM_PID" 2>/dev/null || true
    wait "$XEPHYR_PID" 2>/dev/null || true
    rm -f -- "$PICOM_LOG"
}
trap cleanup EXIT INT TERM

wait $XEPHYR_PID 2>/dev/null || true
