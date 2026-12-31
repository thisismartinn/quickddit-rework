#!/bin/bash
# Run with a test X11 display, window manager and xdotool.
set -eu
export XDG_CACHE_HOME=$(mktemp -d)
exe=$1
trap 'kill "$primary" 2>/dev/null || true; rm -rf "$XDG_CACHE_HOME"' EXIT
"$exe" &
primary=$!
for i in {1..50}; do
    [[ -S "$XDG_CACHE_HOME/QuickdditLauncherTest/launcher" ]] && break
    sleep .02
done
for i in {1..4}; do timeout 4 "$exe"; done
id=$(timeout 5 xdotool search --sync --onlyvisible --name '^Quickddit test thread$')
test "$(xdotool getwindowpid "$id")" = "$primary"
for i in {1..3}; do
    timeout 5 xdotool windowminimize --sync "$id"
    timeout 4 "$exe"
    for j in {1..50}; do
        [[ $(xdotool getactivewindow 2>/dev/null || true) == "$id" ]] && break
        sleep .05
    done
    test "$(xdotool getactivewindow)" = "$id"
    test "$(xdotool search --onlyvisible --name '^Quickddit test thread$')" = "$id"
    test "$(xdotool getwindowpid "$id")" = "$primary"
done
echo "Rapid launches and three minimize/resume cycles retained window $id and PID $primary"
kill -KILL "$primary"
wait "$primary" 2>/dev/null || true
"$exe" &
primary=$!
new=$(timeout 5 xdotool search --sync --onlyvisible --all --pid "$primary" --name '^Quickddit test thread$' 2>/dev/null || true)
test -n "$new"
echo "Crash recovery started PID $primary"
