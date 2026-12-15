#!/bin/sh
set -eu

SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
USER_CONFIG="$USER_DIR/config.ini"
ICON="/usr/share/flex-launcher/assets/icons/pinterest.svg"

mkdir -p "$USER_DIR"
[ -f "$USER_CONFIG" ] || cp "$SYSTEM_CONFIG" "$USER_CONFIG"

FORM="$(zenity --forms --title="Add website" --text="Add a website to the TV home screen" --add-entry="Website name" --add-entry="Website URL" --separator="|" 2>/dev/null)" || exit 0
NAME=${FORM%%|*}
URL=${FORM#*|}
[ -n "$NAME" ] && [ -n "$URL" ] || exit 0

case "$URL" in
    https://*|http://*) ;;
    *) zenity --error --text="URL must start with http:// or https://" 2>/dev/null || true; exit 1 ;;
esac
case "$NAME$URL" in
    *';'*|*'|'*|*'['*|*']'*|*'"'*|*'\\'*|*'
'*|*"	"*) zenity --error --text="Please remove quotes, tabs, semicolons and brackets." 2>/dev/null || true; exit 1 ;;
esac

python3 - "$USER_CONFIG" "$NAME" "$URL" "$ICON" <<'PY'
import re, sys
path, name, url, icon = sys.argv[1:]
with open(path, encoding="utf-8") as f:
    lines = f.readlines()
try:
    start = next(i for i, line in enumerate(lines) if line.strip() == "[Main]")
except StopIteration:
    raise SystemExit("Main menu section not found in config")
end = next((i for i in range(start + 1, len(lines)) if re.match(r"^\s*\[", lines[i])), len(lines))
entries = [line for line in lines[start + 1:end] if re.match(r"\s*Entry\d+\s*=", line)]
system_entry = next((line for line in entries if re.search(r";\s*:submenu\s+System\s*$", line)), None)
values = [line.split("=", 1)[1].strip() for line in entries if line != system_entry]
values.append(f'{name.strip()};{icon};chromium --kiosk --app="{url.strip()}"')
if system_entry:
    values.append(system_entry.split("=", 1)[1].strip())
lines[start + 1:end] = [f"Entry{i}={value}\n" for i, value in enumerate(values, 1)]
with open(path, "w", encoding="utf-8") as f:
    f.writelines(lines)
PY

zenity --info --title="Website added" --text="Website saved. The launcher will restart." 2>/dev/null || true
# Use the migration-aware wrapper so System entries stay in the System submenu.
nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh' >/dev/null 2>&1 &
exit 0
