# Flex Launcher TV Edition

## Included in this preset

- YouTube, Kinopoisk, Spotify, ChatGPT and Telegram, plus the System submenu.
- Falkon commands do not force `--new-window`, allowing Falkon to reuse its existing process/window.
- Built-in 24-hour clock with date.
- Kafka-inspired burgundy/plum palette, larger TV labels and a rounded selection highlight.
- App rail lowered to 78% screen height.
- Five entries per page. Flex Launcher's built-in left/right page indicators appear when more entries are available.
- `OnLaunch=None`: the launcher remains running behind the application instead of switching to a blank screen.

## Kafka background

The config expects this file:

```text
/usr/share/flex-launcher/assets/backgrounds/kafka.jpg
```

Download the wallpaper and install it before launching Flex Launcher:

```bash
sudo mkdir -p /usr/share/flex-launcher/assets/backgrounds
sudo wget -O /usr/share/flex-launcher/assets/backgrounds/kafka.jpg 'https://server.wallpaperalchemy.com/storage/wallpapers/3551/kafka-honkai-star-rail-4k-wallpaper.jpg'
```

The wallpaper is hosted by Wallpaper Alchemy and is not bundled into the Debian package.

## Window behavior and limitations

With `OnLaunch=None`, Flex Launcher keeps its fullscreen window alive while a launched app receives focus. Closing that app should reveal the still-running launcher. Minimizing the app reveals the launcher underneath. This relies on normal X11 window-manager focus behavior.

Removing `--new-window` from Falkon shortcuts avoids explicitly requesting a new browser window; Falkon decides whether to reuse its running process and how to handle the URL. This avoids deliberately spawning a separate Falkon process, but it does not yet implement per-shortcut window tracking or guarantee restoration of a particular minimized browser window. That stronger behavior requires window-manager integration (for example, matching app windows by WM_CLASS and activating them before launching another process).

## Keyboard and phone control

Flex Launcher itself has no text fields, so no keyboard is needed in its menu. For typing into Falkon, use KDE Connect on the iPhone: open the already paired Debian device, choose **Remote Input**, then tap the keyboard control. The iOS app supports a virtual touchpad and keyboard. If Remote Input is missing, check that the KDE Connect iOS app and Debian desktop component are up to date and that the Remote Input plugin is enabled. See the [KDE Connect iOS listing](https://apps.apple.com/app/kde-connect/id1580245991).

## Current limitations

Flex Launcher is a lightweight SDL launcher, not a full Android TV shell. Its configuration supports one horizontal row of entries per menu page, submenus, static images or slideshow backgrounds, selected-icon variants, a basic clock, hotkeys, gamepad controls and a dimming screensaver.

The arrows indicate page navigation, not a continuous scrolling carousel. The current preset uses a generic bundled icon for the web shortcuts. A branded icon pack and a more advanced card rail would require separate assets or source-code changes.

## What a deeper Android TV-style fork could add

A source-code redesign could introduce multiple horizontal content rows, large focus-aware cards, animated focus transitions, a left navigation rail, search overlay, weather/system widgets and explicit window activation/restore logic. These are source-code features, not INI settings.


## Browser app windows

The TV preset launches YouTube, Kinopoisk, Spotify, ChatGPT and Telegram with Chromium's `--app` mode. Each site opens in its own app-style window without tabs or an address bar, while retaining the normal desktop window controls. Install Chromium separately on Debian (`sudo apt install chromium`); it is intentionally not pulled in as a launcher dependency.
