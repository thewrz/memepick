# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- A "Show NSFW GIFs" checkbox in the settings turns KLIPY's content filter off for GIF search
  and trending (`GifUnfiltered` in `memepickrc`). Off by default, which keeps KLIPY's own
  filtering; changing it drops the remembered results so the next search reflects it at once.

- A setting for how a pick is pasted: through KWin, through the desktop portal, or copy only
  (`PasteMethod` in `memepickrc`).

### Changed

- On Plasma, KWin types the paste directly instead of the desktop portal, so there is no
  permission prompt and no "Remote Control" tray icon. Elsewhere the portal is used as before.
- The settings window fits its content instead of cutting off the shortcut row at the bottom.
  It uses KDE's standard form layout with a section per tab and one-line hints, the folder list
  grows with its folders (scrolling past four), and the KLIPY hint links to partner.klipy.com.

### Fixed

- Pasting keeps working after the desktop portal restarts, for example along with PipeWire or in
  an upgrade. Picks were only copied from then on, until memepick itself was restarted.
- A paste keystroke the portal refuses is reported in the picker, and the next pick opens a new
  portal session. The log said "Ctrl+V sent" even when every key had been refused.

## [1.1.0] - 2026-12-06

### Changed

- A GIF picked in GIF mode (or a starred one) is downloaded and pasted as a file, like a local
  GIF, so it shows up animated in apps that display a pasted link as just a link. A download
  that fails, takes longer than 15 seconds or is larger than 20 MB says so in the picker, which
  stays open.

### Added

- The selected image is shown whole. Tiles crop every image to the same shape, which cut the top
  and bottom off tall memes; the hovered or selected tile now grows into a preview at the image's
  own shape, floating over the grid. It grows away from whichever edges of the grid the tile
  touches. The first result gets its preview once typing has paused, so it does not cover results
  that are still changing. GIFs and videos play in the preview instead of in the tile.
- An online GIF can also be pasted as a video (a small silent MP4), for apps that reduce a GIF
  file to a single frame, or as its link. The settings choose which form `Enter` pastes;
  `Shift+Enter` and `Ctrl+Enter` paste the other two. GIFs starred earlier have to be starred
  again before they can be pasted as a video.

### Fixed

- A pick made with Shift held (a local file "as a file", for one) is pasted once Shift is let go.
  The paste keystroke used to go out while Shift was still down, arriving as Ctrl+Shift+V, which
  most apps ignore.

## [1.0.2] - 2026-12-03

### Fixed

- Files renamed, added, removed or replaced in the media folders are picked up as it happens,
  and their thumbnails made in the background. Until now the folders were only rescanned when
  the overlay opened, so the first opening after a bulk rename showed the old names and then
  waited on every new thumbnail.

## [1.0.1] - 2026-12-03

### Fixed

- Switching away from the open overlay (Alt+Tab, for instance) now closes it. It used to stay on
  top and take the keyboard back from the window just switched to.
- Escape closes the overlay wherever focus is inside it, and focus that strays from the search
  field is returned to it, so the overlay can no longer hold the keyboard with no way out.
- The paste keystroke is sent one event at a time, each confirmed before the next, and a key that
  went down is always released even if a later event is refused.
- If the compositor closes the overlay, the picker notices and the shortcut keeps working.

### Added

- The overlay's lifecycle and every step of a paste are logged to the journal.

## [1.0.0] - 2026-12-03

First public release.

### Added

- Overlay picker opened by a global shortcut, with fuzzy search and a live thumbnail grid.
- Memes mode over one or more local folders: stills, GIFs, animated WebP and videos, with the
  selected tile playing in place.
- GIFs mode searching KLIPY online with your own API key; pastes the GIF's link.
- Emoji mode searching names and keywords from Plasma's emoji dictionaries.
- Favorites: star anything from any mode and reach it from its own tab.
- Captions under every tile from file comments and tags, scrolling when too long; tags are
  searchable.
- Paste into the previously focused window through the XDG RemoteDesktop portal.
- Settings window for folders, the GIF API key and the shortcut; settings stored as plain text.
- Command line: `--mode`, `--settings`, `--set-directory`, `--add-directory`, `--set-gif-key`.

[1.1.0]: https://github.com/thewrz/memepick/releases/tag/v1.1.0
[1.0.2]: https://github.com/thewrz/memepick/releases/tag/v1.0.2
[1.0.1]: https://github.com/thewrz/memepick/releases/tag/v1.0.1
[1.0.0]: https://github.com/thewrz/memepick/releases/tag/v1.0.0
