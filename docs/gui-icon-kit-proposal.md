# Fireshot GUI icon kit — proposal

**Status: APPROVED 2026-12-17; delivered and integrated (50263e0).**
Decisions: full 14-icon set, symbolic variants, website feature icons
from the same kit. The delivered zip validated against the brief
(32 SVGs, 42 PNGs, 4 website SVGs) and is imported under
`assets/icons/ui/`; the launcher's mode combo and the landing cards use
it. Execution brief: `graphics-brief-icon-kit.md`.

## Why a kit

Fireshot currently draws its overlay visuals in code (countdown badge,
region selector) and ships one raster app icon. Every planned surface —
launcher window, future tray icon (F5), future annotation toolbar (F6),
website feature sections — needs icons. A single kit specified once keeps
them consistent instead of ad-hoc per feature.

## Style spec

| Property | Value |
|---|---|
| Grid | 24 x 24 px viewBox, 2 px strokes, round caps and joins |
| Silhouette language | corner brackets + flame motif from the app icon; flat, no gradients inside UI icons |
| Colors | accent `#FF6A3D`; neutral `#F2ECE7`; each icon in two variants: **accent** and **symbolic** (`currentColor`, single path) |
| Base shapes | consistent corner-radius vocabulary with the capture-frame brackets |
| Legibility floor | readable at 16 px (tray, toolbar) |

## Initial set (14 icons)

| Icon | Used by |
|---|---|
| `region` (corner brackets + rectangle) | launcher mode, website features |
| `fullscreen` | launcher mode |
| `monitor` | launcher mode |
| `timer` (ring + hand) | delay controls, F1 badge |
| `autocapture` (brackets + ring) | F2 controls |
| `clipboard` | output controls |
| `folder-save` | output controls |
| `undo` / `redo` | future editor (F6) |
| `cancel` (x), `confirm` (check) | capture overlay buttons |
| `pin` (always-on-top) | badge/launcher |
| `settings` (gear) | future config (F5) |
| `logo-mark` (flame emblem, vector) | launcher header, site header |

## Future set (12 icons, F6 annotation toolbar)

pencil, arrow, line, rectangle, ellipse, marker/highlighter, text, blur,
pixelate, crop, number-badge, color-picker.

## Delivery spec

- SVG masters, 24 px viewBox, one file per icon:
  `assets/icons/ui/fireshot-<name>.svg` (+ `-symbolic.svg` variants)
- PNG fallbacks generated: 16/24/32 px
- Embedded via the existing `CMAKE_AUTORCC` resource pipeline
  (`assets/icons/icons.qrc`)
- Naming: `fireshot-<name>(-symbolic).svg`; object names stable so Qt code
  references them by resource path
- Constraint: original work only — no material-design, Breeze, or
  Flameshot-derived shapes; MIT with the repository

## Acceptance

- [ ] Symbolic variants recolour correctly (single `currentColor` path)
- [ ] 16 px rendering legible for all initial-set icons
- [ ] Stroke weight visually identical across the set
- [ ] Total SVG payload < 120 KB for the kit

## Execution

One brief to the graphics agent covering the initial set (14 icons, ~2 SVG
variants each); future set ships with F6. Estimated effort: one session.

## Open questions for sign-off

1. Approve the 14-icon initial set (or trim to launcher-critical 7: region,
   fullscreen, monitor, timer, autocapture, clipboard, folder-save)?
2. Symbolic variants now or deferred to F5 (tray)?
3. Should the website feature icons (already in
   `website/docs/graphics-brief-web.md`) be produced from this same kit for
   visual unity?
