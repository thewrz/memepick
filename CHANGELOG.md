# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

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

[1.0.0]: https://github.com/thewrz/memepick/releases/tag/v1.0.0
