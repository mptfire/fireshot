# Fireshot roadmap (living document)

Last updated 2026-12-17. Full plan for the open items to be decided next
session.

## Done

| ID | Feature | Commit / state |
|---|---|---|
| F1 | Countdown overlay (badge, click/Esc cancel, +/− 5 s) | owner-verified |
| F2 | Auto-capture: select region → countdown → fresh re-grab → crop | 2582536; verified |
| M1–M3 | Wayland portal capture, X11, region, file/clipboard/stdout | verified |
| M4 (part) | Icon, desktop file, install rules, README hero, icon kit, website assets | 50263e0, d60fe4e |
| M5 (part) | MIT licence | LICENSE |
| — | Websites live: fireshot / getfireshot / staging.fireshot.mptfire.de | afed3b1 |

## Next (post-capture UX, researched 2026-12-17)

Research: `docs/post-capture-ux-research.md`.
Recommendation: build F6a now, design for F6b, skip F6c.

| ID | Feature | Note |
|---|---|---|
| F0 | UX fixes: untick "Copy to clipboard" default (drag must not auto-commit); clipboard grace delay ~200–400 ms; "Show preview after capture" setting | do with F6a |
| F6a | Post-capture **preview window** (image + Copy / Save / Close) | ~1 session |
| F6b | **Flameshot-style annotate UI** (arrow, line, rect, ellipse, marker, text, pixelate/blur, numbering, colour, undo/redo) | medium-large; builds on F6a |
| F6c | **Snagit-style editor** (history/library, outputs) | largest; likely out of scope for a lightweight tool |

## Later

| ID | Feature | Note |
|---|---|---|
| F3 | Scheduled capture at a clock time | Snagit has this on Windows only |
| F4 | Interval / burst capture | time-lapse |
| F5 | Tray menu, D-Bus interface, global shortcut, settings window | |
| F7 | Scrolling capture, OCR search | separate research |
| **F8** | **Browser extension version** (Brave / Chrome MV3 + Firefox) — browser-side capture (visible tab, element/region, full page), published to the nBrowserExt store | **added 2026-12-17 on owner instruction; full plan decided next session.** Store: `nbrowserext-store` project (~/pi-build/nbrowserext-store/, Gitea `Steve/nbrowserext-store`, live https://nbrowserextstore.mptfire.de/store/) |

## Open owner decisions

- F6a / F6b scope and timing
- F8 extension scope (capture modes, outputs, reuse of the Fireshot core) and store
  submission plan — next session
- `v0.1.0` tag on owner go
- AppStream screenshot file (metainfo.xml work)
