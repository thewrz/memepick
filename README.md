# memepick

[![CI](https://github.com/thewrz/memepick/actions/workflows/ci.yml/badge.svg)](https://github.com/thewrz/memepick/actions/workflows/ci.yml)

A keyboard-driven picker for KDE Plasma on Wayland, in the spirit of Discord's GIF picker but for
everything and everywhere: your own meme folders, online GIF search, emoji and favorites. Press a
global shortcut, type a few letters, hit Enter, and the pick is pasted into whatever window you were
in.

![Searching a folder of memes](docs/screenshot-memes.png)

![Emoji search](docs/screenshot-emoji.png)

## Features

- **Memes**: fuzzy search over one or more local folders (recursive). Stills, GIFs, animated WebP
  and videos get thumbnails. The hovered or selected tile grows into a preview of the whole
  image, uncropped, floating over the grid; GIFs and videos play in it.
- **GIFs**: online search through [KLIPY](https://klipy.com) with your own free API key.
- **Emoji**: search by name and keyword, using the dictionary Plasma's own emoji picker ships.
- **Favorites**: star anything from any mode and reach it from its own tab.
- **Captions** under every tile: the file's comment and tags (as edited in Dolphin) or its bare
  name. Tags are searchable.
- **Fast**: stays resident with thumbnails held in memory, so the overlay opens instantly.

## Keys

| Key | Action |
|---|---|
| `Meta+Shift+G` | Open (change it in the settings window or System Settings → Shortcuts) |
| type | Filter |
| `Tab` / `Shift+Tab` | Next / previous mode (Memes, GIFs, Emoji, Favorites); the query carries over |
| arrows | Move through the grid |
| `Enter` | Paste the selection (the top hit unless you moved) |
| `Shift+Enter` | Paste a local file as a file instead of image data; an online GIF in its second form |
| `Ctrl+Enter` | Paste an online GIF in its third form |
| `Ctrl+D` | Star or unstar the selection (or click the star on a tile) |
| `Esc` | Close |

## Requirements

- KDE Plasma 6 on Wayland
- Qt 6.8 or newer, KDE Frameworks 6
- `xdg-desktop-portal-kde` (for pasting), which Plasma already ships
- Optional: `ffmpegthumbs` for video thumbnails, and a colour emoji font such as Noto Color Emoji

Every push is built and tested on Arch, Fedora, openSUSE Tumbleweed and Debian 13.

## Install

There are no distribution packages yet, so build from source. The dependency script knows Arch
(and derivatives), Fedora, openSUSE Tumbleweed, Debian and Ubuntu:

```bash
sudo scripts/install-build-deps.sh
```

Then build and install into your home directory:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=$HOME/.local -DMEMEPICK_AUTOSTART_DIR=$HOME/.config/autostart
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

Log out and back in (or run `memepick --service`) and press the shortcut.

For a system-wide install or a distribution package, use the usual prefix instead
(`-DCMAKE_INSTALL_PREFIX=/usr`); install locations follow KDE's standard directory variables, and
the autostart entry then goes to `/etc/xdg/autostart`. On other distributions, install the
equivalents of the packages listed in [scripts/install-build-deps.sh](scripts/install-build-deps.sh).

## Settings

Open the settings window from the button in the overlay's footer, the launcher entry's context
menu, or `memepick --settings`. It manages the folders to pick from, the GIF API key, how
picks are pasted and the shortcut.

Settings are plain text in `~/.config/memepickrc` and can be edited by hand:

```ini
[General]
Directories=/home/you/Pictures/memes,/home/you/Pictures/reactions
```

The same things can be done from the command line:

```bash
memepick --add-directory ~/Pictures/reactions
memepick --set-directory ~/Pictures/memes      # replace the list with one folder
memepick --set-gif-key YOUR_KLIPY_KEY
memepick --mode emoji                          # open straight into a mode
```

`--mode` accepts `local`, `gif`, `emoji` and `favorites`, which makes it easy to bind extra
shortcuts to specific modes.

## GIF search

GIF mode uses the KLIPY API with your own key: create one in the Partner Panel at klipy.com and
paste it into the settings window. The key is kept in `~/.local/state/memepickstaterc`, apart from
the settings file, so it does not travel with synced dotfiles.

A test key allows 100 requests an hour, so the picker is frugal with them:

- it only searches while GIF mode is showing, and only after typing pauses (half a second; 1.2 s
  for two- and three-letter queries; a single letter just shows trending)
- answers are remembered in memory for an hour, so repeating or backing up to a search is free
- each request asks for 50 results, and the next page loads only when you scroll to the end
- the footer shows how many requests are left this hour, counted locally since the service
  started; at zero it stops asking instead of collecting refusals

A picked GIF can be pasted in three forms, because what arrives is decided by how the receiving
app handles media, and nothing on the clipboard can tell those apps apart:

- **A GIF file.** Apps that keep an attachment as the file it is (Discord, Slack, Matrix clients,
  mail) show it animated. Apps that turn every image into a "photo" (WhatsApp is one) keep a
  single frame of it.
- **A video**, the same animation as a small silent MP4. It moves everywhere video does, including
  the apps that flatten images; where files are kept as they are it shows as a video with a play
  button. It is also far smaller than the GIF, so it downloads faster.
- **A link**, as text. Instant and with no upload limit; shown inline only by apps that unfurl
  image links.

`Enter` pastes the form chosen in the settings (a GIF file to begin with), `Shift+Enter` and
`Ctrl+Enter` the other two; the footer shows which is which. A file is downloaded first, limited
to 20 MB and 15 seconds; if that fails, the picker stays open and says why.

Only the file being pasted is kept on disk, in `~/.cache/memepick/gif-paste`: the next pick replaces
it and a restart clears it. KLIPY's [integration requirements](https://docs.klipy.com/integration-requirements)
ask integrations to load media from their URLs and not to keep copies without their approval, so
nothing beyond that one file is stored, and each paste is still reported to their share endpoint.

## How pasting works

The pick is put on the clipboard, the overlay closes, and Ctrl+V is sent to the window that regains
focus. How it is sent is a setting (`PasteMethod` in `memepickrc`):

| Setting | Ctrl+V is sent by | Permission prompt | Tray icon |
|---|---|---|---|
| Through KWin (`kwin`, default) | KWin, through its own typing protocol | none | none |
| Through the desktop portal (`portal`) | the XDG RemoteDesktop portal | once | "Remote Control" while memepick runs |
| Copy only (`manual`) | you | none | none |

Where KWin is not the compositor, or does not offer the protocol, `kwin` uses the portal. The portal
calls what it grants "remote control", but memepick asks for a keyboard only: it cannot see the
screen, and the one thing it types is Ctrl+V. KWin lets any app that is not sandboxed type this way,
so the `kwin` setting gives memepick nothing that other apps do not have.

If the paste fails or permission is declined, the pick is still on the clipboard; paste it yourself.

- Still images go on the clipboard as image data, which nearly every app accepts.
- GIFs (local or picked online) and videos go as a file reference. Whether a GIF then stays
  animated is up to the receiving app; see [GIF search](#gif-search).
- Emoji and GIF links go as text.

The keystroke is positional (the physical Ctrl and the QWERTY "V" key), so it assumes Ctrl+V pastes
on your layout.

## Troubleshooting

memepick logs when the overlay opens, closes, gains or loses keyboard focus, and each step of a
paste. To watch it live, or to look back at what happened around a problem:

```bash
journalctl --user QT_CATEGORY=memepick.overlay + QT_CATEGORY=memepick.paste -f
journalctl --user QT_CATEGORY=memepick.overlay + QT_CATEGORY=memepick.paste --since "10 minutes ago"
```

Filtering on the category keeps the video decoder's chatter out of the way.

The media folders are watched, so a rename or a new file shows up without restarting anything.
Each rescan that found a change is logged under `memepick.index`:

```bash
journalctl --user QT_CATEGORY=memepick.index --since "10 minutes ago"
```

For key-by-key detail, start the service with `QT_LOGGING_RULES="memepick.*.debug=true"`.

## Emoji data

Emoji are read from `/usr/share/plasma/emoji/<locale>.dict`, part of plasma-desktop. That format is
private to Plasma; if a Plasma update changes it, emoji mode shows "No emoji dictionary found"
rather than wrong data.

## Development

```bash
scripts/ci-build.sh                                  # what CI runs: configure, build, test, install
scripts/capture-overlay.sh /tmp/shot.png --mode emoji   # render in a headless KWin and screenshot
```

The capture script runs the built binary in an isolated, headless KWin with its own D-Bus session,
so nothing appears on your desktop. It sets `MEMEPICK_SKIP_PASTE_SETUP=1`, which stops memepick
asking for the paste permission at startup: nothing is picked in a capture, and the permission
dialog would take the keyboard away from the picker.

The tests need no display. `tests/test_*.cpp` cover the C++; every `tests/qml/tst_*.qml` is a
[Qt Quick Test](https://doc.qt.io/qt-6/qtquicktest-index.html) case that drives the QML in `src`
with a pointer, run by `tests/test_qml.cpp`.

Versions follow [Semantic Versioning](https://semver.org); see [CHANGELOG.md](CHANGELOG.md).

## License

[MIT](LICENSE)
