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
| — | Websites live: fireshot / getfireshot / staging.fireshot.mptfire.de (staging unlinked, noindex) | afed3b1, 9a98d6d |
| — | Source public: **GitHub** github.com/mptfire/fireshot · **ngit/Nostr** (gitworkshop link in site footers) | 7fa0955 |
| — | Post-capture UX research (preview / annotate / editor options) | docs/post-capture-ux-research.md |
| **F0** | UX fixes: clipboard unticked by default; clipboard grace delay 300 ms; "Show preview after capture" checkbox (on by default) | 8efa550 |
| **F6a** | **Post-capture preview window** (image + Copy / Save / Close, Ctrl+C / Ctrl+S / Esc; `--preview`) | 8efa550 |
| **F6b (part)** | **Editor v1**: canvas + annotation tools (Arrow, Rectangle, Text, Undo/Ctrl+Z) + bottom history strip (last 30 captures, click to reopen); launcher settle fix (dialog no longer in the capture) | 2b56a5c |
| — | History entries capped at 250 KB (PNG if it fits, else JPEG quality/size down) | (latest) |
| **F6b must** | Editor tools: Line, Ellipse, Pencil, Marker, Pixelate; colour swatches (7); size −/+; Redo; dark editor theme; design evaluation doc | (editor v2) |
| — | Editor polish: Copy/Save/Close order, Copy confirmation, `fireshot editor` + launcher "Edit last capture", launcher 5 s delay switch | d446bb6 |
| — | Landing review (`docs/landing-review.md`): real screenshot in hero recommended, GIF later | doc |
| — | Editor theme switch (light default + Dark theme box); M4: flatpak-builder build + sandbox run verified | d035f72 |

## Next (post-capture UX, researched 2026-12-17)

Research: `docs/post-capture-ux-research.md`.
Done: F0 and F6a (8efa550).

| ID | Feature | Note |
|---|---|---|
| F6b (rest) | More annotation tools: line, ellipse, marker/highlighter, pixelate/blur, numbering, colour picker | medium; on the editor canvas |
| **F6b styles** | **Quick Styles + Theme** (Snagit reference): Quick Styles = saved tool-property presets (fill colour, outline, shadow, width) with favourites; Theme = named palette (up to 8 colours) + font + shadow toggle. Enables coloured shapes/text consistently | researched 2026-12-17 (TechSmith Quick Styles/Themes docs); design next |
| **F9** | **Share to Blossom**: one-click upload of the edited image to a Blossom server, URL copied to clipboard (upload auth signing to design — NIP-98 / bunker) | added 2026-12-17 on owner instruction; research/design pending |
| F6c | **Snagit-style editor** (history/library, outputs) | largest; likely out of scope for a lightweight tool |
| M4 rest | Man page (data/fireshot.1), AppStream metainfo (validated), Flatpak manifest (draft, not built yet) | DONE 32603d3/6cabe65 |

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
- `v0.1.0` tag on owner go (nothing tagged yet; GitHub repo is public, publication recorded as pre-release)
- AppStream screenshot file (metainfo.xml work)
