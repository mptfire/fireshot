# Fireshot

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Qt 6 · C++20](https://img.shields.io/badge/Qt%206-C%2B%2B20-success.svg)](#build-from-source)
[![CI](https://github.com/mptfire/fireshot/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mptfire/fireshot/actions/workflows/ci.yml)
![Zero telemetry](https://img.shields.io/badge/telemetry-none-success.svg)

Lightweight screenshot and annotation tool for Linux with a visible countdown
before a delayed capture. Written from scratch in C++20 with Qt 6 (MIT).

| Launcher | Countdown overlay | Editor |
|---|---|---|
| ![Launcher](assets/screenshots/launcher.png) | ![Countdown](assets/screenshots/countdown.png) | ![Editor](assets/screenshots/editor.png) |

## Why Fireshot

- **~0.5 MB native binary**, 43 linked libraries — no Electron, no web view, no runtime.
- **Zero network stack**: no HTTP code, no telemetry, no analytics, no crash uploads.
- **Wayland** through the xdg-desktop-portal `Screenshot` interface, with an **X11** fallback.
- **Countdown overlay** — a movie-style badge before the capture (click or Esc cancels, `+`/`−` shift 5 s).
- **Auto re-capture** — select a region, press `T`: the screen is grabbed again after the delay
  and the exact same region is delivered, so menus, tooltips and pop-ups make it into the shot.
- **Editor** — arrow, line, rectangle, ellipse, pencil, marker, text, pixelate and a **solid opaque
  Redact** tool; 7 colours, size, undo/redo, light (default) and dark theme.
- **Privacy-built** — history is 0700 dir / 0600 files, `--no-history`, Discard removes the
  just-saved entry, Copy/Save after Redact replaces the history entry with the redacted render,
  exports strip tEXt/iTXt metadata and normalise ICC profiles to sRGB.
- **Packaged**: desktop file with icon, man page, AppStream metadata, Flatpak manifest.

## Install

### Flatpak (from the manifest)

```sh
flatpak-builder --user --install-deps-from=flathub --force-clean \
    build-flatpak packaging/flatpak/org.fireshot.Fireshot.json
flatpak run org.fireshot.Fireshot
```

### Build from source

Requires Qt 6.2+ (Widgets, DBus, Test), CMake 3.22 and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix ~/.local
```

| Distro | Packages |
|---|---|
| Fedora | `gcc-c++ cmake qt6-qtbase-devel qt6-qtbase-devel-tools qt6-qtsvg-devel` |
| Debian/Ubuntu | `g++ cmake build-essential qt6-base-dev qt6-base-dev-tools qt6-svg-dev` |
| Arch | `base-devel cmake qt6-base qt6-tools qt6-svg` |

Installing to `~/.local` puts `fireshot` in `~/.local/bin` and a **Fireshot** launcher in the
application menu.

## CLI quick reference

| Command | What it does |
|---|---|
| `fireshot launcher` | Capture window: mode, delay (with 5 s switch), auto-snap, preview, outputs. This is what the menu entry runs. |
| `fireshot gui` | Frozen screen, drag a region. Enter copies, Ctrl+S saves, Esc cancels; arrows move, Shift+arrows resize, Ctrl+arrows move by 10. `T` starts a 5 s countdown then re-captures the region. |
| `fireshot full` | Capture every screen. |
| `fireshot screen [-n N]` | Capture one monitor. |
| `fireshot editor` | Open the editor on the newest capture in the history. |
| `fireshot info` | List monitors and the capture backend. |

| Option | Effect |
|---|---|
| `-d, --delay <ms>` | Wait before capturing |
| `--countdown <auto\|never>` | Show the countdown overlay during a delay (default auto) |
| `--settle <ms>` | Pause between hiding the overlay and capturing (default 250) |
| `--autocapture <ms>` | `gui` only: after the drag, count down and re-capture the region automatically |
| `-p, --path <path>` | Save to a directory or a PNG file; existing files are never overwritten |
| `-c, --clipboard` | Copy to the clipboard |
| `-r, --raw` | Write the PNG capture to standard output |
| `--preview` | Show the editor after the capture |
| `--no-history` | Do not store this capture in the local editor history |

```sh
fireshot full -d 3000 -c                    # 3 s countdown, all screens to clipboard
fireshot gui --delay 5000 -p ~/Pictures     # countdown, then drag a region, auto-save
fireshot gui --autocapture 3000 -c          # drag region, 3 s countdown, fresh capture to clipboard
fireshot screen -n 0 --raw > monitor.png    # first monitor as a file
fireshot info
```

Exit codes: 0 success, 1 usage error, 2 capture failed, 3 cancelled.

## How it captures

- **Wayland**: `org.freedesktop.portal.Screenshot` over the session bus (the compositor does not let
  a regular client read the screen). The request object path is predicted from our unique bus name
  and a 64-bit `handle_token`, subscribed before the call; a 180 s timeout closes a stuck request.
- **X11**: Qt grabs each screen and combines them into one image.
- Region selection happens on the already-captured image, so the result matches the selection on
  both platforms.

## Security & privacy

- No network code at all; the app makes no outbound connections.
- Local capture history under `$XDG_DATA_HOME/fireshot/Fireshot/history` is `0700` / `0600`,
  capped at 30 entries of ≤250 KB, and optional (`--no-history` / Discard / Clear history).
- Exports are stripped of text metadata and convert ICC profiles to sRGB.
- See [SECURITY.md](SECURITY.md) for the threat model and reporting, and
  [docs/security-privacy-audit.md](docs/security-privacy-audit.md) for the audit findings.

## Known limits

- No tray icon, daemon, global shortcut or settings window yet — each run is one process.
- On Wayland the selector covers the monitor under the pointer; dragging a region across two
  monitors is not supported.
- With mixed scale factors the portal capture scale is estimated from the image width.
- Keyboard focus for the badge is not guaranteed on Wayland; click to cancel.
- A portal capture timeout of 180 s applies when the compositor shows a consent dialog slowly.

## Development

- Build files: `CMakeLists.txt`; sources in `src/`, tests in `tests/`.
- Roadmap and design docs: [docs/roadmap.md](docs/roadmap.md),
  [docs/post-capture-ux-research.md](docs/post-capture-ux-research.md),
  [docs/flameshot-comparison.md](docs/flameshot-comparison.md),
  [docs/editor-design-evaluation.md](docs/editor-design-evaluation.md).
- Changelog: [CHANGELOG.md](CHANGELOG.md).

## License

MIT — see [LICENSE](LICENSE). Written from scratch; Flameshot served as a feature reference only
and no code was taken from it. The icon and artwork in `assets/` were created for this project
and carry the same MIT licence.
