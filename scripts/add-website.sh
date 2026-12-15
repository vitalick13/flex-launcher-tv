#!/bin/sh
set -eu

SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
USER_CONFIG="$USER_DIR/config.ini"
ICON="/usr/share/flex-launcher/assets/icons/system.png"

mkdir -p "$USER_DIR"
if [ ! -f "$USER_CONFIG" ]; then
    cp "$SYSTEM_CONFIG" "$USER_CONFIG"
fi

FORM="$(zenity --forms --title="Add website" --text="Add a website to the TV home screen" --add-entry="Website name" --add-entry="Website URL" --separator="|" 2>/dev/null)" || exit 0
NAME=${FORM%%|*}
URL=${FORM#*|}
[ -n "$NAME" ] && [ -n "$URL" ] || exit 0

case "$URL" in
    https://*|http://*) ;;
    *) zenity --error --text="URL must start with http:// or https://" 2>/dev/null || true; exit 1 ;;
esac

# Keep INI and shell command syntax safe.
case "$NAME$URL" in
    *';'*|*'|'*|*'['*|*']'*|*'"'*|*'\\'*|*'
'*) zenity --error --text="Please remove quotes, semicolons and brackets." 2>/dev/null || true; exit 1 ;;
esac

python3 - "$USER_CONFIG" "$NAME" "$URL" <<'PY'
import re, sys
path, name, url = sys.argv[1:]
with open(path, encoding="utf-8") as f:
    lines = f.readlines()
section = "[Main]"
try:
    start = next(i for i, line in enumerate(lines) if line.strip() == section)
except StopIteration:
    raise SystemExit("Main menu section not found in config")
end = next((i for i in range(start + 1, len(lines)) if lines[i].lstrip().startswith("[")), len(lines))
entries = [line for line in lines[start+1:end] if re.match(r"\s*Entry\d+\s*=", line)]
system_entry = next((line for line in entries if re.search(r";\s*:submenu\s+System\s*$", line)), None)
entries = [line for line in entries if line != system_entry]
n = len(entries) + 1
entries.append(f'Entry{n}={name.strip()};/usr/share/flex-launcher/assets/icons/system.png;chromium --kiosk --app="{url.strip()}"\n')
if system_entry:
    entries.append(f'Entry{len(entries)+1}={system_entry.split("=",1)[1]}')
lines[start+1:end] = entries
with open(path, "w", encoding="utf-8") as f:
    f.writelines(lines)
PY

zenity --info --title="Website added" --text="Website saved. The launcher will restart to show the new tile." 2>/dev/null || true
# Relaunch with the per-user config, preserving package-owned files.
nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/bin/flex-launcher -c "$1"' sh "$USER_CONFIG" >/dev/null 2>&1 &
exit 0
