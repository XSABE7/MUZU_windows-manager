#!/usr/bin/env bash
# Launch MUZUwm in a separate real Xorg root session on a TTY (default: :1 vt3).
# Run this after logging in directly on that TTY (e.g. Ctrl+Alt+F3).

set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DISP_NUM="1"
VT_NUM="3"

usage() {
    echo "Usage: ./run-tty.sh [--no-picom] [display_num] [vt_num]"
    echo "  Default: display :1 on vt3 (switch back with Ctrl+Alt+F7, exit with Super+Shift+e)"
}

POS_ARGS=()
for arg in "$@"; do
    case "$arg" in
        -h|--help)
            usage
            exit 0
            ;;
        --no-picom)
            export MUZU_ENABLE_COMPOSITOR=0
            ;;
        -*)
            echo "Unknown option: $arg" >&2
            usage >&2
            exit 2
            ;;
        *)
            POS_ARGS+=("$arg")
            ;;
    esac
done

if [ "${#POS_ARGS[@]}" -ge 1 ]; then
    DISP_NUM="${POS_ARGS[0]#:}"
fi
if [ "${#POS_ARGS[@]}" -ge 2 ]; then
    VT_NUM="${POS_ARGS[1]#vt}"
fi
if [ "${#POS_ARGS[@]}" -gt 2 ]; then
    usage >&2
    exit 2
fi

if ! [[ "$DISP_NUM" =~ ^[0-9]+$ ]] || ! [[ "$VT_NUM" =~ ^[0-9]+$ ]]; then
    echo "Error: display_num and vt_num must be non-negative integers." >&2
    usage >&2
    exit 2
fi

if ! command -v xinit >/dev/null 2>&1; then
    echo "Error: xinit is not installed." >&2
    exit 1
fi

if [ -e "/tmp/.X${DISP_NUM}-lock" ]; then
    echo "Error: display :${DISP_NUM} is already in use (/tmp/.X${DISP_NUM}-lock exists)." >&2
    exit 1
fi

if [ -n "${DISPLAY:-}" ]; then
    echo "Warning: DISPLAY=${DISPLAY} is set. For a real TTY root session, switch to TTY${VT_NUM} (Ctrl+Alt+F${VT_NUM}) first." >&2
fi

make -C "$REPO_DIR" muzuwm

PICOM_LOG="$(mktemp "${XDG_RUNTIME_DIR:-/tmp}/muzu-tty${VT_NUM}-picom.XXXXXX.log")"
echo "Starting MUZUwm on :${DISP_NUM} (vt${VT_NUM})"
echo "  picom log: $PICOM_LOG"
echo "  exit WM:   Super+Shift+e (or Ctrl+C on TTY${VT_NUM})"

PATH="$REPO_DIR:$REPO_DIR/bin:$PATH" \
MUZU_PICOM_LOG="$PICOM_LOG" \
xinit "$REPO_DIR/bin/muzu-session" -- ":$DISP_NUM" "vt$VT_NUM" -keeptty

if [ ! -s "$PICOM_LOG" ]; then
    rm -f -- "$PICOM_LOG"
else
    echo "picom log kept at: $PICOM_LOG"
fi
