#!/bin/sh
# Renders the picker in an isolated, headless KWin with its own D-Bus session and saves a PNG.
# Nothing appears on the real desktop and the real session's service is left alone.
#
# usage: scripts/capture-overlay.sh <output.png> [memepick arguments, e.g. --mode emoji]
set -eu

if [ "${1:-}" = "--inside" ]; then
    shift
    out="$1"
    shift
    # Qt logs to the journal when stderr is not a terminal; force it into the log file instead.
    QT_FORCE_STDERR_LOGGING=1 "$MEMEPICK_BIN" "$@" >"$out.log" 2>&1 &
    app=$!
    sleep "${SETTLE:-3}"
    spectacle --background --nonotify --fullscreen --output "$out" >>"$out.log" 2>&1
    kill "$app"
    exit 0
fi

out="$(realpath "$1")"
shift
root="$(cd "$(dirname "$0")/.." && pwd)"
export MEMEPICK_BIN="${MEMEPICK_BIN:-$root/build/bin/memepick}"
# The isolated session's portal must never overwrite the real session's stored paste permission.
XDG_STATE_HOME="$(mktemp -d)"
export XDG_STATE_HOME
trap 'rm -rf "$XDG_STATE_HOME"' EXIT
# The permission overrides only affect the throwaway compositor started below.
export KWIN_WAYLAND_NO_PERMISSION_CHECKS=1 KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1

inner="$0 --inside $out $*"
timeout 60 dbus-run-session -- kwin_wayland --virtual --width 1600 --height 1000 --no-lockscreen \
    --socket "wayland-memepick-$$" --exit-with-session "$inner" >"$out.kwin.log" 2>&1 </dev/null
echo "$out"
