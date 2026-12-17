# Fireshot vs Flameshot — feature comparison (for the retire-Flameshot decision)

Date: 2026-12-17. Flameshot 14.0.0 (installed, /usr/bin/flameshot); Fireshot at
commit `efce09b` (`~/.local/bin/fireshot`).

## Size (measured on this machine)

| | Flameshot 14.0.0 | Fireshot |
|---|---|---|
| Binary | 1,457,912 B (1.4 MB) | 448,952 B (0.44 MB) |
| Installed data | /usr/share/flameshot 2.0 MB | icons + desktop file ~40 KB |
| Package installed size | 3.47 MB (rpm) | ~0.5 MB (user-local) |
| Linked libraries | 84 | 43 |

Fireshot is roughly one third the size and half the library footprint.

## Capture (pre-capture)

| Feature | Flameshot 14 | Fireshot |
|---|---|---|
| Region / full / one monitor | yes (gui, full, screen -n) | yes (gui, full, screen -n) |
| Launcher dialog | yes | yes (mode, delay, auto-snap, outputs) |
| Delay | numeric `-d` (no on-screen countdown) | **visible countdown badge** (click/Esc cancel, +/− 5 s) |
| Select → wait → auto re-capture (issue #582) | no (`--accept-on-select` only accepts at once) | **yes** (T / `--autocapture`) |
| Fixed region / last region | `--region`, `--last-region` | no (planned CLI gap) |
| Print selection geometry | `--print-geometry` | no |
| Pin the capture to screen | `--pin` | no |
| Upload to Imgur | yes | no — Blossom share is F9 |
| Config subcommand + config file | `flameshot config ...` (autostart, tray, filename pattern, colours, showhelp) | launcher UI only; no config file |
| Tray icon + daemon | yes | no (F5) |
| D-Bus interface | yes | no (F5) |
| Global shortcuts | platform dependent | no (F5) |
| Screenshot history | yes (Shift+PrtSc history window) | **yes** — bottom history strip in the editor (30 entries, ≤250 KB each) |
| `--preview` editor after capture | no (editing is in place) | **yes** |
| Raw PNG stdout, clipboard, path | yes | yes |
| `info` (screens + backend) | no | yes |

## Post-capture editing — Flameshot's tool list (from its `src/tools/` tree)

| Flameshot tool | What it does | Fireshot today |
|---|---|---|
| Arrow | arrow | **yes** |
| Line | straight line | no |
| Rectangle | rectangle | **yes** |
| Circle / Ellipse | circle | no |
| Pencil | freehand | no |
| Marker | semi-transparent highlighter | no |
| Text | text with font/size settings (textconfig) | **yes** (plain text) |
| Pixelate | mosaic redaction | no |
| Numbered circle (`circlecount`) | step numbers 1,2,3… | no |
| Invert | colour invert on the selection | no |
| Move | move a drawn item | no (undo and redraw) |
| Size + / Size − | change thickness | no (fixed thickness) |
| Colour picker (G) / right-click colour wheel | pick annotation colour (also pick colour from screen) | no — fixed accent #FF6A3D |
| Undo | yes | **yes** (button + Ctrl+Z) |
| Redo | yes | no |
| Copy / Save / Accept / Exit | yes | **yes** (Copy, Save, Close) |
| Pin | pin capture on screen | no |
| Open with (launcher) | open in external app | no |
| ImgUpload (Imgur) | upload to Imgur | no (Blossom F9 planned) |
| Zoom / magnifier | yes (magnifier widget in the capture view) | no |

## Round-1 verdict: don't retire Flameshot yet

Missing from Fireshot today: **pixelate (redaction), colour choice, line,
ellipse, marker, pencil, numbering, thickness, redo, pin, tray/D-Bus/config,
--region/--last-region, upload**. Fireshot's advantages: the countdown
overlay, auto re-capture, the preview editor with history — none of which
Flameshot has.

## Proposed selection of Flameshot tools for Fireshot (needs owner verdict)

| Priority | Item | Why |
|---|---|---|
| **MUST** | Pixelate | redaction is table stakes for bug reports/screenshots |
| **MUST** | Colour picker + palette (and thickness size −/+) | coloured shapes/text — the main thing Flameshot users like |
| **MUST** | Line, Ellipse, Marker/highlighter, Pencil (freehand) | the rest of the common annotation set |
| **MUST** | Redo | paired with Undo |
| Should | Numbered circle (step numbers) | tutorials / how-tos |
| Should | Text styling (font size, colour) | alongside colour picker |
| Should | `--region` / `--last-region` | repeat captures (CLI parity) |
| Should | Pin to screen | Flameshot feature people miss |
| Nice | Invert tool, Move tool, Magnifier | advanced |
| Nice | Tray + D-Bus + config file | F5 in roadmap |
| Already planned | Blossom share (F9) | replaces Imgur upload |

Owner action: tick the list you want (or say "all must") and I turn it into
the F6b milestone scope.
