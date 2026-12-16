#!/bin/sh
set -eu
DESKTOP_FILE="${1:?Desktop file path is required}"
[ -r "$DESKTOP_FILE" ] || { printf 'Desktop file not found: %s\\n' "$DESKTOP_FILE" >&2; exit 1; }
exec gio launch "$DESKTOP_FILE"
