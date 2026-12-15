#!/bin/sh
set -eu
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
CITY_FILE="$CONFIG_DIR/weather.city"
mkdir -p "$CONFIG_DIR"
CURRENT=""
[ -f "$CITY_FILE" ] && CURRENT="$(cat "$CITY_FILE")"
CITY="$(zenity --entry --title="Weather location" --text="Введи город (например, Samara или Berlin). Оставь пустым для автоматической геолокации по IP." --entry-text="$CURRENT" 2>/dev/null)" || exit 0
CITY="$(printf '%s' "$CITY" | tr -d '\r\n')"
case "$CITY" in *';'*|*'|'*|*'"'*|*'\\'* ) zenity --error --text="Недопустимые символы в названии города." 2>/dev/null || true; exit 1 ;; esac
if [ -n "$CITY" ]; then printf '%s\n' "$CITY" > "$CITY_FILE"; else rm -f "$CITY_FILE"; fi
zenity --info --title="Weather location" --text="$(if [ -n "$CITY" ]; then printf 'Погода для: %s' "$CITY"; else printf 'Включена автоматическая геолокация по IP'; fi)" 2>/dev/null || true
nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh' >/dev/null 2>&1 &
