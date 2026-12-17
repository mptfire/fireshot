# Changelog

All notable changes to Fireshot. Format: Keep a Changelog.

## [0.1.1] — unreleased (security/privacy hardening)

### Security
- Capture history is private: `0700` directory and `0600` files created atomically
  (`O_CREAT|O_EXCL|O_NOFOLLOW`), existing files hardened on start.
- Portal reply handling: local-file URI check, temp file is only unlinked after a
  successful read and only for files validated as portal-created temp files
  (regular, owned, non-symlink, fresh, allowlisted directory, never `/doc`).
- Portal lifecycle: 180 s timeout, re-subscribe on a different valid handle path,
  `Request.Close` on timeout or destruction, 64-bit handle token, Wayland-only portal
  detection.
- Exports are sanitised: text metadata stripped, ICC normalised to sRGB, Indexed8/Mono
  converted before export.
- Editor: solid opaque **Redact** tool; hardened Pixelate; Copy/Save after Redact
  replaces the history entry with the redacted render; `--no-history`; Discard removes
  the just-saved history entry; Clear history.
- Build hardening (`-fstack-protector-strong`, `-fstack-clash-protection`,
  `_FORTIFY_SOURCE=2`, RELRO/BIND_NOW) and test data directory moved into the build tree.

### Added
- Light/dark editor theme (light default), fixed editor window size with image border.
- `fireshot editor` command; "Fireshot Editor" launcher button.
- Close-after-Copy/Save option; Copy confirmation; button order Copy·Save·Close·Capture.
- 5 s delay switch in the launcher; `--preview`, `--no-history`.
- README screenshots, `SECURITY.md`, CI workflow, man page, AppStream, Flatpak manifest.

### Fixed
- Editor window no longer appears in its own capture (settle pause before grabbing).
- Launcher closes when the capture session ends so the app exits fully.
- Clipboard hand-off race (grace delay so the clipboard manager can take the image).

## [0.1.0] — 2026-12-17

### Added
- First release: visible countdown overlay before a delayed capture (click/Esc cancel,
  +/− 5 s), select→wait→auto re-capture (`T` / `--autocapture`), region/full/monitor
  capture, Wayland xdg-desktop-portal + X11, save file/clipboard/stdout (never overwrite).
- Post-capture editor: arrow, line, rectangle, ellipse, pencil, marker, text, pixelate,
  7 colours, size, undo/redo, history strip (30 entries, ≤250 KB each).
- Launcher window, icon set, desktop file, AppStream, man page, Flatpak manifest, MIT licence.
