#!/bin/sh
set -eu

USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_CONFIG="$USER_DIR/config.ini"
ICON="/usr/share/flex-launcher/assets/icons/pinterest.svg"
mkdir -p "$USER_DIR"
[ -f "$USER_CONFIG" ] || cp "$SYSTEM_CONFIG" "$USER_CONFIG"

ACTION="$(zenity --list --title="Manage websites" --text="Choose what to do with website cards" --column="Action" "Edit website" "Remove website" --width=520 --height=260 2>/dev/null)" || exit 0

# Zenity expects tab-separated rows on stdin. Keep a hidden ID so duplicate
# website names remain unambiguous and exactly one card can be acted on.
ROWS="$(python3 - "$USER_CONFIG" <<'PY'
import re, sys
p=sys.argv[1]
lines=open(p,encoding="utf-8").readlines()
try:
    start=next(i for i,x in enumerate(lines) if x.strip()=="[Main]")
except StopIteration:
    raise SystemExit(0)
end=next((i for i in range(start+1,len(lines)) if re.match(r"^\s*\[",lines[i])),len(lines))
for line in lines[start+1:end]:
    m=re.match(r"\s*Entry(\d+)\s*=\s*([^;]+);([^;]*);.*?--app=\"(https?://[^\"]+)\"",line)
    if m:
        ident,name,url=m.group(1),m.group(2).strip(),m.group(4)
        if not any(c in name+url for c in "\t\r\n"):
            print(f"{ident}\t{name}\t{url}")
PY
)"
[ -n "$ROWS" ] || { zenity --info --text="No website cards found." 2>/dev/null || true; exit 0; }

SELECTED="$(printf '%s\n' "$ROWS" | zenity --list --title="Choose website" --text="Select one website" --column="ID" --column="Website" --column="Address" --hide-column=1 --print-column=1 --separator="|" --width=1000 --height=560 2>/dev/null)" || exit 0
[ -n "$SELECTED" ] || exit 0

CURRENT="$(printf '%s\n' "$ROWS" | awk -F '\t' -v id="$SELECTED" '$1==id {print $2 "|" $3; exit}')"
[ -n "$CURRENT" ] || exit 0
OLD_NAME=${CURRENT%%|*}
OLD_URL=${CURRENT#*|}

if [ "$ACTION" = "Edit website" ]; then
    FORM="$(zenity --forms --title="Edit website card" --text="Selected: $OLD_NAME" --add-entry="Website name" --add-entry="Website URL" --separator="|" --width=620 --height=280 2>/dev/null)" || exit 0
    [ -n "$FORM" ] || exit 0
    NEW_NAME=${FORM%%|*}
    NEW_URL=${FORM#*|}
    [ -n "$NEW_NAME" ] && [ -n "$NEW_URL" ] || exit 0
    case "$NEW_URL" in https://*|http://*) ;; *) zenity --error --text="URL must start with http:// or https://" 2>/dev/null || true; exit 1 ;; esac
    python3 - "$USER_CONFIG" "$SELECTED" "$NEW_NAME" "$NEW_URL" "$ICON" <<'PY'
import re,sys
p,ident,name,url,icon=sys.argv[1:]
if any(x in name+url for x in (';','|','[',']','"','\\','\n','\r','\t')): raise SystemExit("Remove reserved characters from name or URL")
lines=open(p,encoding="utf-8").readlines()
start=next(i for i,x in enumerate(lines) if x.strip()=="[Main]")
end=next((i for i in range(start+1,len(lines)) if re.match(r"^\s*\[",lines[i])),len(lines))
for i in range(start+1,end):
    if re.match(r"\s*Entry"+re.escape(ident)+r"\s*=",lines[i]):
        lines[i]=f'Entry{ident}={name};{icon};chromium --kiosk --app="{url}"\n'
        break
else: raise SystemExit("Website card no longer exists")
open(p,"w",encoding="utf-8").writelines(lines)
PY
else
    zenity --question --title="Remove website" --text="Remove this website?\n\n$OLD_NAME\n$OLD_URL" --width=560 2>/dev/null || exit 0
    python3 - "$USER_CONFIG" "$SELECTED" <<'PY'
import re,sys
p,ident=sys.argv[1:]
lines=open(p,encoding="utf-8").readlines()
start=next(i for i,x in enumerate(lines) if x.strip()=="[Main]")
end=next((i for i in range(start+1,len(lines)) if re.match(r"^\s*\[",lines[i])),len(lines))
out=lines[:start+1]+[x for x in lines[start+1:end] if not re.match(r"\s*Entry"+re.escape(ident)+r"\s*=",x)]+lines[end:]
if len(out)==len(lines): raise SystemExit("Website card no longer exists")
open(p,"w",encoding="utf-8").writelines(out)
PY
fi

# Re-enter through the migration-aware wrapper after editing the config.
nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh' >/dev/null 2>&1 &
exit 0
