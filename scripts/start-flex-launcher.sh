#!/bin/sh
set -eu
# Avoid stale per-session Fontconfig overrides breaking SDL_ttf.
unset FONTCONFIG_FILE FONTCONFIG_PATH || true
USER_CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher/config.ini"
if [ -f "$USER_CONFIG" ]; then
    exec /usr/bin/flex-launcher -c "$USER_CONFIG"
fi
exec /usr/bin/flex-launcher -c /usr/share/flex-launcher/config.ini
