#!/usr/bin/env python3
"""Regression checks for crisp high-resolution SVG menu icons."""
from pathlib import Path

image = Path("src/image.c").read_text(encoding="utf-8")
header = Path("src/image.h").read_text(encoding="utf-8")
launcher = Path("src/launcher.c").read_text(encoding="utf-8")

assert "SDL_Texture *load_icon_texture_from_file(const char *path)" in image
assert "config.icon_size * 2" in image
assert "rasterize_svg(buffer, target_size, -1, NULL)" in image
assert "SDL_Texture *load_icon_texture_from_file(const char *path);" in header
assert "entry->icon = load_icon_texture_from_file(entry->icon_path);" in launcher
assert "load_icon_texture_from_file(entry->icon_selected_path)" in launcher
print("High-resolution SVG icon checks passed")
