# memepick

A Discord-style picker for your own media folder and for emoji on KDE Plasma (Wayland). Press a
global shortcut, type a few letters, hit Enter: the pick is copied and pasted into whatever window
you were in. Tab switches between modes without losing what you typed.

- Fuzzy filename search over a folder (recursive), newest first when the query is empty
- Live thumbnail grid for stills, GIFs/animated WebP and videos; the hovered or selected tile plays in place
- Stills go on the clipboard as image data; animations and videos as a file reference, so they stay animated
- A caption under every tile: the file's comment and tags (as edited in Dolphin) or its bare name; tags are searchable
- Favorites: star anything from any mode and reach it from its own tab
- GIF mode searches KLIPY online (needs your own API key) and pastes the GIF's link
- Emoji mode searches names and keywords from the dictionary Plasma's own emoji picker ships
- Stays resident with thumbnails held in memory, so the overlay opens instantly

## Keys

| Key | Action |
|---|---|
| `Meta+Shift+G` | Open (rebind in System Settings → Shortcuts → Memepick) |
| type | Filter |
| `Tab` / `Shift+Tab` | Next / previous mode (Memes, GIFs, Emoji, Favorites); the query carries over |
| `Ctrl+D` | Star or unstar the selection (or click the star on a tile) |
| arrows | Move through the grid |
| `Enter` | Paste the selection (the top hit unless you moved) |
| `Shift+Enter` | Paste as a file instead of image data |
| `Esc` | Close |

## Build and install

Needs Qt 6.8+, KDE Frameworks 6 (CoreAddons, Config, DBusAddons, KIO, Kirigami), LayerShellQt and
extra-cmake-modules. Thumbnails for videos need `ffmpegthumbs`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_INSTALL_PREFIX=$HOME/.local -DMEMEPICK_AUTOSTART_DIR=$HOME/.config/autostart
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
memepick --set-directory ~/Pictures/memes
```

The folder can also be changed from the button in the overlay's footer.

`memepick --mode emoji` (or `local`, `gif`, `favorites`) opens straight into a mode, for binding a
second shortcut.

## GIF search

GIF mode uses the [KLIPY](https://klipy.com) API. Create a key in their Partner Panel, then:

```bash
memepick --set-gif-key YOUR_KEY
```

The key is stored in `~/.local/state/memepickstaterc`, not in the settings file.

A test key allows 100 requests an hour, so the picker is frugal with them:

- it only searches while GIF mode is showing, and only after typing pauses (half a second; 1.2 s
  for two- and three-letter queries; a single letter just shows trending)
- answers are remembered in memory for an hour, so repeating or backing up to a search is free
- each request asks for 50 results, and the next page loads only when you scroll to the end
- the footer shows how many requests are left this hour, counted locally since the service
  started; at zero it stops asking instead of collecting refusals

A GIF is pasted as its direct link, not as a file. KLIPY's integration requirements forbid storing
or re-hosting their media, and a link is also instant and has no upload size limit. Chat apps that
unfurl image links (Discord, Slack, Telegram) show it inline; elsewhere it stays a link. The grid
loads KLIPY's small preview renditions and only the selected tile animates.

Emoji data is read from `/usr/share/plasma/emoji/<locale>.dict` (part of plasma-desktop). That
format is private to Plasma; if a Plasma update changes it, emoji mode shows "No emoji dictionary
found" rather than wrong data.

## How pasting works

The pick is put on the clipboard, the overlay closes, and Ctrl+V is sent to the window that regains
focus through the XDG RemoteDesktop portal. Plasma asks for permission once and remembers it. If
permission is declined the pick is still on the clipboard; paste it yourself.

The keystroke is positional (the physical Ctrl and the QWERTY "V" key), so it assumes Ctrl+V pastes
on your layout.

## Checking the overlay without touching your desktop

```bash
scripts/capture-overlay.sh /tmp/memepick.png --mode emoji
```

This runs the built binary in a headless KWin with its own D-Bus session and writes a screenshot.
