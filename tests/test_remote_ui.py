#!/usr/bin/env python3
"""Regression checks for the mobile remote layout and mode switching."""
from pathlib import Path

html = Path("remote/index.html").read_text(encoding="utf-8")
required = (
    ".touchpad[hidden],.directions[hidden]{display:none!important}",
    ".keyboard .action{width:100%;min-width:0;min-height:52px;flex:none}",
    'launcherActive=!!state.launcher_active||/flex launcher/i.test(state.active_window||"");',
    'launcherActive=!!s.launcher_active||/flex launcher/i.test(s.active_window||"")',
    'api("navigate",{value:direction})',
)
for token in required:
    if token not in html:
        raise SystemExit(f"Remote UI regression: missing {token}")
print("Remote UI layout and navigation checks passed")
