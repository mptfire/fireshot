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

## Distribution, presence and new platforms (added 2026-12-17)

### GitHub presence

| ID | Item | Note |
|---|---|---|
| G1 | Push `main` + `v0.1.0` tag to GitHub (done 2026-12-17) | also pushed to ngit/origin |
| G2 | GitHub repo polish: About description + topics (`screenshot`, `qt6`, `linux`, `wayland`, `countdown`), README with screenshots (editor light+dark, countdown badge), link to fireshot.mptfire.de | screenshots to be uploaded as docs/screenshots/*.png or via raw URLs |
| G3 | **Pin the Fireshot repo** on the mptfire GitHub profile | pinning is profile-UI/GraphQL (not REST) — owner action or browser automation |
| G4 | Enhance the GitHub profile README: add a Fireshot project card (icon, one-liner, screenshot, link) + other projects | mptfire profile |

### Napp version (Verdana Napp) — research

- What: a **kind 35130** Nostr event pointing at a static site, with `action`, `requires`, `mode` tags. Runs inside Verdana (desktop/Android); shares database, feed engine and signer with other napps and can call actions on each other. Each napp has its own origin (own browser storage) and gets `window.nostr`, `window.nostrdb`, `window.napp`.
- How Fireshot could fit: the browser sandbox cannot capture the OS screen, so a napp would be a **web edition of the Fireshot editor** — open an image (file/clipboard/Blossom URL), annotate (arrow/rect/ellipse/pencil/marker/text/pixelate, colours, undo/redo), save to Blossom / copy; plus tab capture where browser APIs allow (`getDisplayMedia` / extension).
- Deploy: package the static site, upload files to Blossom servers with the **nsyte CLI** (creates kind 34128 filename→blob events), host via an nsite host; announce the napp (kind 35130) and register in the Verdana launcher.
- Status: research only (2026-12-17) — prototype after F6b rest.

### Owner decisions 2026-12-17

- Fireshot as a **Verdana Napp — NO-GO**. Web version: no sense (owner). Research kept in
  `docs/napp-napplet-and-heavy-research-2026-12-17.md`.

### Side projects (branch-off candidates, research saved)

| ID | Project | Research result (2026-12-17) |
|---|---|---|
| S1 | **Napp Store** — a curated directory / signed-release index for Verdana Napps (kind 35130) | No dedicated Napp Store found; discovery is today via Verdana launcher, eskema/nostrapps (WIP launcher) and napplet.run's port-napp skill → gap/opportunity |
| S2 | **Napplet Store** — an independent Napplet (NIP-5D) directory | **Exists**: napplet.run/apps ("App store — napplet", curated + signed releases); a side project would be an alternative directory or a NAP-CATALOG indexer |
| S3 | **Fireshot Heavy** — a full-functioning heavier fork (screen **video capture**, full editor, tray/D-Bus/settings) | considered; branch to a new project, not Fireshot 0.1.x |

### Phone / mobile deployment — research options

| Option | How it works | Verdict |
|---|---|---|
| Native Android app | Kotlin + MediaProjection (screen capture needs user consent per session), share sheet, editor | full feature, real work |
| Firefox Android extension (MV3) | `browser.tabs.captureVisibleTab` for page screenshots + editor in a popup/tab; Firefox Android has limited add-on support (early 2026 expansion) | plausible **"not an app" phone route** |
| PWA / web app | Browser **cannot** capture the OS screen; `getDisplayMedia` is desktop-oriented — on mobile it may pick the tab only or be unavailable. Could be a "photo annotator" for existing images | good as companion, not as capture |
| Termux + termux-api / Termux widget | Script + home-screen widget calling `termux-screenshot`/intents (Screenshot Tile broadcast) | power-user, needs Termux |
| Tasker / intent automation | Tasker "Take Screenshot" action, intent broadcast to screenshot-tile apps (e.g. Screenshot Tile (NoRoot)) | automation path |
| Userscript (Tampermonkey) | in-page screenshot via canvas/DOM capture of the page only | niche |
| iOS | Shortcuts "Take Screenshot" + share sheet — no third-party screen capture API | Shortcuts only |
| KDE Connect | phone triggers capture on the Linux desktop (remote trigger from phone) | cheap companion idea |

Recommendation: on a phone the realistic non-app options are the **Firefox Android extension** and the **photo-annotator PWA**; the true "capture anything on the phone" needs the native Android app.
