#!/usr/bin/env python3
"""Regression checks for the mobile remote layout and mode switching."""
from pathlib import Path

html = Path("remote/index.html").read_text(encoding="utf-8")
required = (
    ".touchpad[hidden],.directions[hidden]{display:none!important}",
    ".keyboard .action{width:100%;min-width:0;min-height:52px;flex:none}",
    "width:min(calc(100vw - 28px),620px);max-width:100%;min-width:0",
    ".top-actions{display:grid;width:100%;max-width:100%;min-width:0;",
    ".directions{display:grid;justify-self:center;min-width:0;max-width:min(100%,360px);width:100%;height:auto;max-height:100%;aspect-ratio:1;",
    "overflow-x:clip",
    'launcherActive=!!state.launcher_active||/flex launcher/i.test(state.active_window||"");',
    'launcherActive=!!s.launcher_active||/flex launcher/i.test(s.active_window||"")',
    'api("navigate",{value:direction})',
    "timestamp-lastMoveAt<32",
    "if(!pin||document.hidden)return",
    "},1500);",
    "cancelAnimationFrame(raf);flushMove(lastMoveAt+32,true)",
)
for token in required:
    if token not in html:
        raise SystemExit(f"Remote UI regression: missing {token}")
print("Remote UI layout and navigation checks passed")
