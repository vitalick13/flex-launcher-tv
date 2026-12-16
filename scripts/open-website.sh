#!/bin/sh
set -eu
URL="${1:?URL is required}"
if command -v falkon >/dev/null 2>&1; then
  falkon --new-window "$URL" >/dev/null 2>&1 &
  CLASS=falkon
elif command -v chromium >/dev/null 2>&1; then chromium --kiosk --app="$URL" >/dev/null 2>&1 & exit 0
elif command -v chromium-browser >/dev/null 2>&1; then chromium-browser --kiosk --app="$URL" >/dev/null 2>&1 & exit 0
elif command -v google-chrome >/dev/null 2>&1; then google-chrome --kiosk --app="$URL" >/dev/null 2>&1 & exit 0
elif command -v firefox >/dev/null 2>&1; then firefox --kiosk "$URL" >/dev/null 2>&1 & exit 0
else xdg-open "$URL" >/dev/null 2>&1 & exit 0
fi
# Apply EWMH fullscreen to Falkon's actual window, including an existing process.
if command -v xdotool >/dev/null 2>&1 && command -v wmctrl >/dev/null 2>&1; then
  i=0
  while [ "$i" -lt 40 ]; do
    WID="$(xdotool search --onlyvisible --class "$CLASS" 2>/dev/null | tail -n 1 || true)"
    if [ -n "$WID" ]; then wmctrl -i -r "$WID" -b add,fullscreen; exit 0; fi
    i=$((i + 1)); sleep 0.25
  done
fi
