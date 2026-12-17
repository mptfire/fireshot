# Fireshot 0.1.0 — app stats and peer comparison

Measured 2026-12-17 on the Fedora 44 host (Qt 6.11), plus public facts for
Windows/macOS tools.

## Fireshot 0.1.0 (measured)

| Metric | Value |
|---|---|
| Binary (`~/.local/bin/fireshot`) | 496,968 B (~0.5 MB) |
| Full user-local install (bin + desktop + icons + man + metainfo) | 648,559 B (~0.65 MB) |
| Flatpak installed size (bundled Qt runtime excluded) | 790.5 kB |
| Linked libraries | 43 |
| Source: `src/` | 3,366 lines |
| Tests: `tests/` | 1,114 lines, 52 test functions, 3 suites |
| Startup (`fireshot --version`) | ~0.02 s, ~30 MB RSS |
| Memory peak (capture + editor session, journal) | 66–93 MB |
| License | MIT |

## Peer comparison

| Tool | Platform | Licence | Size (measured / reported) | Libs | Notes |
|---|---|---|---|---|---|
| **Fireshot 0.1.0** | Linux (Wayland, X11) | MIT | binary 0.5 MB; install 0.65 MB | 43 | countdown overlay, auto re-capture, editor + history |
| Flameshot 14.0.0 | Linux/Win/macOS | GPLv3+ | binary 1.46 MB; rpm installed 3.47 MB; /usr/share 2.0 MB | 84 | annotation in place, Imgur upload, tray, D-Bus |
| Spectacle 6.8.4 (KDE) | Linux | GPL | binary 3.0 MB; rpm installed 7.03 MB | 374 | KDE native, basic annotation |
| ksnip | cross-platform | GPL | ~2.9 MiB installed (Fedora dnf) | — | annotation, uploads |
| ShareX (Windows) | Windows | GPL | installer 133–160 MB; portable 199–222 MB | — | automation, recording, scrolling |
| Snagit 2025 | Windows/macOS | commercial, paid | installer size not published; 1 GB free disk + 4 GB RAM required | — | full editor + library + recording |
| Snipping Tool / macOS Screenshot | OS built-in | OS | part of the OS | — | basic capture + markup |

Note: Flameshot, Spectacle and ShareX sizes include their own UI stack
(ShareX ships .NET) — the number is not a like-for-like code comparison, but
it is what a user sees on disk. Fireshot's small numbers are in part because
it links the system Qt 6; the Flatpak bundles the runtime separately.

## Ranking highlights

- **Smallest of the desktop tools measured**: Fireshot binary 0.5 MB vs
  Flameshot 1.46 MB, Spectacle 3.0 MB, ksnip ~2.9 MB installed, ShareX
  133–160 MB installer.
- **Fewest linked libraries**: 43 vs Flameshot 84, Spectacle 374.
- **Only tool with the visible countdown overlay and select→wait→re-capture**
  (F1/F2) — Flameshot/Snagit only have a blind delay.
- **Editor + history strip**: Fireshot has 8 annotation tools + undo/redo +
  colours/size + 30-entry history; Flameshot has more tools (pin, invert,
  numbering, magnifier); Snagit has the full paid editor/library.
- **Still missing vs peers**: tray/D-Bus/config window, Imgur-style upload
  (Blossom is F9), scrolling capture, OCR, recording.
