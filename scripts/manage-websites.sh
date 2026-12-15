#!/bin/sh
set -eu

USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_CONFIG="$USER_DIR/config.ini"
ICON="/usr/share/flex-launcher/assets/icons/system.png"
mkdir -p "$USER_DIR"

# The launcher is intentionally always-on-top. Lower it while Zenity dialogs
# are open so the management UI cannot appear hidden behind the fullscreen window.
WINDOW_TITLE="Flex Launcher"
wmctrl -r "$WINDOW_TITLE" -b remove,above 2>/dev/null || true
restore_launcher() {
    wmctrl -r "$WINDOW_TITLE" -b add,above 2>/dev/null || true
}
trap restore_launcher EXIT
[ -f "$USER_CONFIG" ] || cp "$SYSTEM_CONFIG" "$USER_CONFIG"

ACTION="$(zenity --list --title="Manage websites" --text="Choose what to do with website cards" --column="Action" "Edit website" "Remove website" 2>/dev/null)" || exit 0

ROWS="$(python3 - "$USER_CONFIG" <<'PY'
import re, sys
p=sys.argv[1]
lines=open(p,encoding="utf-8").readlines()
try: start=next(i for i,x in enumerate(lines) if x.strip()=="[Main]")
except StopIteration: raise SystemExit(0)
end=next((i for i in range(start+1,len(lines)) if lines[i].lstrip().startswith("[")),len(lines))
for line in lines[start+1:end]:
    m=re.match(r"\s*Entry(\d+)\s*=\s*([^;]+);([^;]*);.*?--app=\"(https?://[^\"]+)\"",line)
    if m: print("|".join((m.group(1),m.group(2).strip(),m.group(4))))
PY
)"
[ -n "$ROWS" ] || { zenity --info --text="No website cards found." 2>/dev/null || true; exit 0; }

SELECTED="$(printf '%s\n' "$ROWS" | while IFS='|' read -r id name url; do printf '%s\n' "$id|$name|$url"; done | zenity --list --title="Choose website" --text="Select a card" --column="ID" --column="Name" --column="URL" --hide-column=1 --print-column=1 2>/dev/null)" || exit 0
[ -n "$SELECTED" ] || exit 0

if [ "$ACTION" = "Edit website" ]; then
    CURRENT="$(printf '%s\n' "$ROWS" | awk -F'|' -v id="$SELECTED" '$1==id {print $2 "|" $3; exit}')"
    OLD_NAME=${CURRENT%%|*}
    OLD_URL=${CURRENT#*|}
    FORM="$(zenity --forms --title="Edit website card" --add-entry="Website name" --add-entry="Website URL" --separator="|" --text="Change the selected card" 2>/dev/null)" || exit 0
    [ -n "$FORM" ] || exit 0
    NEW_NAME=${FORM%%|*}
    NEW_URL=${FORM#*|}
    [ -n "$NEW_NAME" ] && [ -n "$NEW_URL" ] || exit 0
    case "$NEW_URL" in https://*|http://*) ;; *) zenity --error --text="URL must start with http:// or https://" 2>/dev/null || true; exit 1 ;; esac
    python3 - "$USER_CONFIG" "$SELECTED" "$NEW_NAME" "$NEW_URL" "$ICON" <<'PY'
import re,sys
p,ident,name,url,icon=sys.argv[1:]
if any(x in name+url for x in (';','|','[',']','"','\\','\n','\r')): raise SystemExit("Remove reserved characters from name or URL")
lines=open(p,encoding="utf-8").readlines()
for i,line in enumerate(lines):
    if re.match(r"\s*Entry"+re.escape(ident)+r"\s*=",line):
        lines[i]=f'Entry{ident}={name};{icon};chromium --kiosk --app="{url}"\n'
        break
else: raise SystemExit("Website card no longer exists")
open(p,"w",encoding="utf-8").writelines(lines)
PY
else
    zenity --question --title="Remove website" --text="Remove the selected website card?" || exit 0
    python3 - "$USER_CONFIG" "$SELECTED" <<'PY'
import re,sys
p,ident=sys.argv[1:]
lines=open(p,encoding="utf-8").readlines()
out=[x for x in lines if not re.match(r"\s*Entry"+re.escape(ident)+r"\s*=",x)]
if len(out)==len(lines): raise SystemExit("Website card no longer exists")
open(p,"w",encoding="utf-8").writelines(out)
PY
fi

nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/bin/flex-launcher -c "$1"' sh "$USER_CONFIG" >/dev/null 2>&1 &
exit 0
