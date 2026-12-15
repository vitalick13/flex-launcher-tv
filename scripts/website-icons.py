#!/usr/bin/env python3
"""Resolve website/app icons from the bundled offline brand pack."""
from pathlib import Path
from urllib.parse import urlsplit
import os, re, sys

ROOT = Path("/usr/share/flex-launcher/assets/icons")
BRANDS = ROOT / "brands"
ALIASES = {
    # Video and media
    "youtube.com":"youtube", "chatgpt.com":"openai", "chat.openai.com":"openai", "openai.com":"openai", "youtu.be":"youtube", "music.youtube.com":"youtube",
    "youtube.com/music":"youtube", "kinopoisk.ru":"kinopoisk", "hd.kinopoisk.ru":"kinopoisk",
    "spotify.com":"spotify", "open.spotify.com":"spotify", "music.spotify.com":"spotify",
    "twitch.tv":"twitch", "netflix.com":"netflix", "primevideo.com":"primevideo",
    "disneyplus.com":"disneyplus", "max.com":"max", "hbomax.com":"max",
    "crunchyroll.com":"crunchyroll", "soundcloud.com":"soundcloud",
    "music.yandex.ru":"yandexmusic", "music.apple.com":"applemusic",
    "vk.com":"vk", "vk.ru":"vk", "m.vk.com":"vk",
    # Messaging
    "telegram.org":"telegram", "t.me":"telegram", "web.telegram.org":"telegram",
    "webk.telegram.org":"telegram", "web.telegram.org/k":"telegram",
    "web.telegram.org/a":"telegram", "whatsapp.com":"whatsapp",
    "web.whatsapp.com":"whatsapp", "discord.com":"discord", "discord.gg":"discord",
    "signal.org":"signal", "messenger.com":"facebook", "facebook.com":"facebook",
    # Social
    "instagram.com":"instagram", "threads.net":"threads", "x.com":"x",
    "twitter.com":"x", "tiktok.com":"tiktok", "pinterest.com":"pinterest",
    "reddit.com":"reddit", "snapchat.com":"snapchat", "linkedin.com":"linkedin",
    "ok.ru":"ok", "bsky.app":"bluesky", "mastodon.social":"mastodon",
    # Google
    "google.com":"google", "google.ru":"google", "accounts.google.com":"google",
    "mail.google.com":"gmail", "gmail.com":"gmail", "drive.google.com":"googledrive",
    "docs.google.com":"googledocs", "sheets.google.com":"googlesheets",
    "slides.google.com":"googleslides", "calendar.google.com":"googlecalendar",
    "photos.google.com":"googlephotos", "maps.google.com":"googlemaps",
    "play.google.com":"googleplay", "meet.google.com":"googlemeet",
    "youtube-nocookie.com":"youtube",
    # Microsoft
    "microsoft.com":"microsoft", "live.com":"microsoft", "outlook.com":"microsoftoutlook",
    "outlook.live.com":"microsoftoutlook", "office.com":"microsoftoffice",
    "m365.cloud.microsoft":"microsoft365", "teams.microsoft.com":"microsoftteams",
    "onedrive.live.com":"microsoftonedrive", "office.live.com":"microsoftoffice",
    # Mail and cloud
    "yandex.ru":"yandex", "yandex.com":"yandex", "mail.yandex.ru":"yandex",
    "mail.ru":"maildotru", "e.mail.ru":"maildotru", "proton.me":"protonmail",
    "protonmail.com":"protonmail", "icloud.com":"icloud", "dropbox.com":"dropbox",
    "drive.google.com":"googledrive", "mega.nz":"mega", "box.com":"box",
    # Gaming
    "steampowered.com":"steam", "steamcommunity.com":"steam", "store.steampowered.com":"steam",
    "epicgames.com":"epicgames", "roblox.com":"roblox", "minecraft.net":"minecraft",
    "xbox.com":"xbox", "playstation.com":"playstation", "nintendo.com":"nintendo",
    "gog.com":"gogdotcom", "itch.io":"itchdotio", "ea.com":"ea",
    "ubisoft.com":"ubisoft", "battle.net":"battle",
    # Developer / productivity
    "github.com":"github", "gitlab.com":"gitlab", "bitbucket.org":"bitbucket",
    "stackoverflow.com":"stackoverflow", "stackexchange.com":"stackexchange",
    "notion.so":"notion", "figma.com":"figma", "canva.com":"canva",
    "medium.com":"medium", "wikipedia.org":"wikipedia", "wordpress.com":"wordpress",
    "zoom.us":"zoom", "slack.com":"slack", "docker.com":"docker",
    # Russian services / shopping / travel
    "ozon.ru":"ozon", "wildberries.ru":"wildberries", "avito.ru":"avito",
    "aliexpress.com":"aliexpress", "amazon.com":"amazon", "ebay.com":"ebay",
    "booking.com":"bookingdotcom", "airbnb.com":"airbnb", "tripadvisor.com":"tripadvisor",
    "wikipedia.ru":"wikipedia", "rutube.ru":"rutube", "dzen.ru":"dzen",
}
TITLE_ALIASES = {
    "youtube":"youtube", "youtube music":"youtube", "youtube kids":"youtube", "chatgpt":"openai", "openai":"openai",
    "telegram":"telegram", "telegram web":"telegram", "telegram a":"telegram",
    "telegram k":"telegram", "web telegram":"telegram",
    "vk":"vk", "вконтакте":"vk", "вк":"vk",
    "кинопоиск":"kinopoisk", "kinopoisk":"kinopoisk",
    "spotify":"spotify", "chatgpt":"openai", "openai":"openai",
}
def resolve(url, title=""):
    parsed = urlsplit(url if "://" in url else "https://" + url)
    host = (parsed.hostname or "").lower().rstrip(".")
    host = host.removeprefix("www.")
    candidates = sorted(ALIASES, key=len, reverse=True)
    slug = next((ALIASES[d] for d in candidates if host == d or host.endswith("." + d)), None)
    if not slug:
        slug = TITLE_ALIASES.get(title.strip().casefold())
    if not slug:
        return ROOT / "website.svg"
    # Prefer the refreshed offline brand pack for every recognized service.
    # Fall back to a bundled legacy icon only when the pack has no matching logo.
    brand = BRANDS / (slug + ".svg")
    if brand.is_file():
        return brand
    local = ROOT / (slug + ".svg")
    return local if local.is_file() else ROOT / "website.svg"

if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[1] != "resolve":
        raise SystemExit("usage: website-icons.py resolve URL TITLE")
    print(resolve(sys.argv[2], sys.argv[3]))
