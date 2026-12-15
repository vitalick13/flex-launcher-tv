#!/bin/sh
set -eu
# Avoid stale per-session Fontconfig overrides breaking SDL_ttf.
unset FONTCONFIG_FILE FONTCONFIG_PATH || true
USER_CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher/config.ini"
if [ -f "$USER_CONFIG" ]; then
    # Migrate existing per-user configs without overwriting user customizations.
    python3 - "$USER_CONFIG" <<'PY'
import re, sys
path = sys.argv[1]
with open(path, encoding="utf-8") as f:
    lines = f.readlines()
start = next((i for i, line in enumerate(lines) if line.strip() == "[System]"), None)
if start is not None:
    end = next((i for i in range(start + 1, len(lines)) if re.match(r"^\\s*\\[", lines[i])), len(lines))
    section = lines[start + 1:end]
    if not any(":desktop" in line for line in section):
        nums = [int(m.group(1)) for line in section if (m := re.match(r"\\s*Entry(\\d+)\\s*=", line))]
        n = max(nums, default=0) + 1
        lines.insert(end, f"Entry{n}=Show desktop;/usr/share/flex-launcher/assets/icons/system.png;:desktop\\n")
        with open(path, "w", encoding="utf-8") as f:
            f.writelines(lines)
PY
    exec /usr/bin/flex-launcher -c "$USER_CONFIG"
fi
exec /usr/bin/flex-launcher -c /usr/share/flex-launcher/config.ini
