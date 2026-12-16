#!/usr/bin/env python3
"""Regression checks for the fixed-size TV Settings shelf and Dashboard."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
config = (root / "config/config.ini.in").read_text(encoding="utf-8")
launcher = (root / "src/launcher.c").read_text(encoding="utf-8")
migration = (root / "scripts/start-flex-launcher.sh").read_text(encoding="utf-8")
website = (root / "scripts/add-website.sh").read_text(encoding="utf-8")

match = re.search(r"(?ms)^\\[Settings\\]\\n(.*?)(?=^\\[|\\Z)", config)
assert match, "Settings section missing from default config"
entries = re.findall(r"^Entry\\d+\\s*=", match.group(1), re.M)
assert len(entries) <= 12, f"Settings has {len(entries)} entries; TV grid supports 12"
assert 'strcmp(menu->name, "Settings") == 0' in launcher
assert "cursor != NULL && available < buttons" in launcher
assert "card_entry != NULL" in launcher
assert "return 5;" in launcher
assert "const int columns = dashboard ? 5 : 4;" in launcher
assert "current_menu->highlight_position == 4" in launcher
assert "OVERSIZE_SHRINK" in launcher
assert r"Entry\\d+\\s*=\\s*Back" in migration
assert "Add Website & App" in config
assert "add-linux-app.py" not in config
assert "Add Website & App" in migration
assert "Add App;" not in migration
assert "Linux application (.desktop / AppImage)" in website
assert '"Website"' in website
print("Settings and Dashboard navigation tests passed")
