# Flex Launcher TV Edition

## Included in this preset

- Six large horizontal menu entries: YouTube, Kinopoisk, Spotify, ChatGPT, Telegram and System.
- Website shortcuts open in Falkon using a new browser window.
- Built-in 24-hour clock with localized weekday/date.
- Dark navy background and cyan rounded selection treatment.
- TV-oriented sizing: six entries per page, 170 px icons, larger labels.
- System submenu: shutdown, restart, sleep, back.

## Current limitations

Flex Launcher 2.2 is a lightweight SDL launcher, not a full Android TV shell. Its configuration supports one horizontal row of entries per menu page, submenus, static images or slideshow backgrounds, selected-icon variants, a basic clock, hotkeys, gamepad controls and a dimming screensaver.

The preset currently uses the bundled generic system icon for the web shortcuts. A branded icon pack can be added separately. The configuration does not provide live streaming-service recommendations, poster rails, search, weather or dynamic content cards.

## What a deeper Android TV-style fork could add

A source-code redesign could introduce:
- Multiple horizontal content rows (Continue watching, Apps, Music, Games).
- Large focus-aware cards with rounded artwork, animated scaling and smooth focus transitions.
- A left navigation rail and a persistent top status area.
- Search overlay and configurable app categories.
- Weather, network, CPU/RAM and server-status widgets.
- A media row populated from local media libraries or supported APIs.
- Remote-control navigation, long-press actions and a settings screen.

These are source-code features, not INI settings. They would require changes to the C++/SDL rendering and input code. A practical path is to keep this lightweight preset working first, then implement the visual shell in separate, testable stages.

## Build

The GitHub Actions workflow builds an amd64 Debian package from this fork on pushes to `master`. The package is intended for Debian 12/13 and uses the system SDL libraries.
