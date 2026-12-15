#!/usr/bin/env python3
"""Build a deterministic 600-logo offline pack from the pinned Simple Icons release."""
from pathlib import Path
import shutil
import sys

source = Path(sys.argv[1])
target = Path(sys.argv[2])
license_file = Path(sys.argv[3])
# Prioritise widely used services; fill the remaining slots alphabetically.
priority = """
youtube spotify telegram vk openai kinopoisk github google googlechrome googledrive googlemaps
googlecalendar googlephotos googleplay gmail microsoft microsoftedge microsoftoutlook
microsoftteams microsoftonedrive windows apple applemusic icloud android androidstudio
amazon primevideo netflix disneyplus max crunchyroll twitch tiktok instagram facebook
threads x reddit pinterest whatsapp discord signal snapchat linkedin telegram whatsapp
steam epicgames playstation xbox nintendo minecraft roblox ea ubisoft gogdotcom itchdotio
yandex yandexmusic maildotru ok ozon wildberries avito aliexpress ebay yahoo
wikipedia wikimedia medium wordpress blogger notion figma canva behance dribbble adobe
blender unity unrealengine zoom slack dropbox protonmail protoncalendar protondrive
soundcloud deezer tidal bandcamp audacity vlc kodi plex jellyfin obs obsstudio
brave firefox googlechrome opera safari duckduckgo torbrowser cloudflare
gitlab bitbucket stackoverflow stackexchange codeberg sourceforge npm pypi docker
kubernetes linux debian ubuntu archlinux fedora raspberrypi homeassistant openwrt
tailscale wireguard nordvpn protonvpn mullvad
bookingdotcom airbnb tripadvisor uber bolt wolt deliveroo doordash
coursera udemy duolingo khanacademy edx skillshare
paypal stripe visa mastercard wise revolut
youtubemusic youtube
""".split()
available = {p.stem: p for p in source.glob("*.svg")}
chosen = []
for slug in priority:
    if slug in available and slug not in chosen:
        chosen.append(slug)
for slug in sorted(available):
    if len(chosen) >= 600:
        break
    if slug not in chosen:
        chosen.append(slug)
if len(chosen) != 600:
    raise SystemExit(f"Expected 600 icons, found only {len(chosen)}")
target.mkdir(parents=True, exist_ok=True)
for slug in chosen:
    shutil.copyfile(available[slug], target / f"{slug}.svg")
shutil.copyfile(license_file, target / "SIMPLE-ICONS-LICENSE.md")
(target / "PACK-INFO.txt").write_text(
    "600 offline brand SVG icons\nSource: https://github.com/simple-icons/simple-icons\n"
    "Package version: 16.41.0\nLicense: CC0-1.0; brand marks remain trademarks of their owners.\n",
    encoding="utf-8")
print(f"Prepared {len(chosen)} offline SVG brand icons")
