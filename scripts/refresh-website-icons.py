#!/usr/bin/env python3
"""Refresh recognized website/app icons in the user's existing launcher config."""
from pathlib import Path
import importlib.util
import re
import sys

CONFIG = Path(sys.argv[1]) if len(sys.argv) > 1 else Path.home() / ".config/flex-launcher/config.ini"
RESOLVER = Path("/usr/share/flex-launcher/scripts/website-icons.py")
spec = importlib.util.spec_from_file_location("website_icons", RESOLVER)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

if not CONFIG.is_file():
    raise SystemExit(0)

lines = CONFIG.read_text(encoding="utf-8").splitlines(keepends=True)
changed = 0
for index, line in enumerate(lines):
    if not re.match(r"^\s*Entry\d+\s*=", line):
        continue
    match = re.match(r"^(\s*Entry\d+\s*=)([^;]+);([^;]*);(.*?)(\r?\n)?$", line)
    if not match:
        continue
    prefix, title, old_icon, command, newline = match.groups()
    if "://" not in command:
        continue
    url_match = re.search(r"""https?://[^\s"'<>]+""", command, re.I)
    if not url_match:
        continue
    url = url_match.group(0).rstrip("),;")
    resolved = module.resolve(url, title.strip())
    # Keep custom icons for unknown websites; use brand SVGs whenever found.
    if resolved.name == "website.svg" or not resolved.is_file():
        continue
    new_icon = str(resolved)
    if old_icon.strip() != new_icon:
        lines[index] = f"{prefix}{title};{new_icon};{command}{newline or chr(10)}"
        changed += 1

if changed:
    CONFIG.write_text("".join(lines), encoding="utf-8")
print(f"Refreshed {changed} website/app icons")
