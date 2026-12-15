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

Removing `--new-window` from Falkon shortcuts avoids explicitly requesting a new browser window; Falkon decides whether to reuse its running process and how to handle the URL. Flex Launcher itself does not track application windows or guarantee that selecting an app restores a specific minimized tab. That stronger behavior would require window-manager integration (for example, matching app windows by WM_CLASS and activating them before launching another process).

## Keyboard and phone control

Flex Launcher has no text fields, so it does not need an on-screen keyboard in its own menu. Text entry happens inside Falkon. On Debian/X11, an on-screen keyboard such as Onboard can be added and configured to appear when a text field is focused. A phone can also act as a remote keyboard if its remote-input app/plugin supports the current X11 session.

## Current limitations

Flex Launcher is a lightweight SDL launcher, not a full Android TV shell. Its configuration supports one horizontal row of entries per menu page, submenus, static images or slideshow backgrounds, selected-icon variants, a basic clock, hotkeys, gamepad controls and a dimming screensaver.

The arrows indicate page navigation, not a continuous scrolling carousel. The current preset uses a generic bundled icon for the web shortcuts. A branded icon pack and a more advanced card rail would require separate assets or source-code changes.

## What a deeper Android TV-style fork could add

A source-code redesign could introduce multiple horizontal content rows, large focus-aware cards, animated focus transitions, a left navigation rail, search overlay, weather/system widgets and explicit window activation/restore logic. These are source-code features, not INI settings.
