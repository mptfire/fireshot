# Fireshot GUI icon kit — graphics agent brief (APPROVED)

**Status:** approved by the senior dev 2026-12-17 (full 14-icon set, symbolic
variants now, website feature icons from this same kit). Deliver files only;
the dev wires resources, QIcon and the website markup.

## Context

Fireshot is a from-scratch Qt 6 / C++ screenshot tool for Linux (repo:
`/home/mynameissteve/Blitzwolf/dev/fireshot/`, MIT, clean-room — Flameshot
was a feature reference only). Existing brand art: the app icon
(`assets/icons/`, a faceted flame inside orange capture-frame brackets) and
the hero (`assets/readme-hero.webp`).

## Style spec (agreed)

| Property | Value |
|---|---|
| Grid | 24 x 24 px viewBox, 2 px strokes, round caps and joins |
| Motif | corner brackets + flame from the app icon; flat, no gradients inside UI icons |
| Colors | accent `#FF6A3D`; symbolic variants: single `currentColor` path, no fills |
| Legibility | readable at 16 px (tray, toolbar) |
| Original work | no material-design, Breeze, GNOME or Flameshot-derived shapes |

## Deliverables — UI kit (28 SVGs + PNG fallbacks)

One SVG per icon, accent variant and symbolic variant:
`assets/icons/ui/fireshot-<name>.svg` and
`assets/icons/ui/fireshot-<name>-symbolic.svg`

| Name | Meaning |
|---|---|
| `region` | corner brackets + rectangle |
| `fullscreen` | full desktop / all monitors |
| `monitor` | one display |
| `timer` | ring + hand |
| `autocapture` | brackets + ring |
| `clipboard` | copy to clipboard |
| `folder-save` | save to folder |
| `undo` / `redo` | editor history |
| `cancel` | x mark |
| `confirm` | check mark |
| `pin` | always-on-top |
| `settings` | gear |
| `logo-mark` | vector flame emblem (from the existing icon) |

Plus PNG fallbacks at 16/24/32 px for each accent icon:
`assets/icons/ui/png/<name>-<size>.png`.

## Deliverables — website feature icons (4 SVGs)

Replace the placeholder cards' icons on the landing page; same grid/strokes,
accent `#FF6A3D`:
`website/landing/assets/img/feature-<name>.svg` for:
`countdown` (ring + seconds), `region` (brackets + rectangle),
`wayland` (monitor + spark), `license` (document + check).

## Acceptance criteria

- [ ] All 28 SVGs + 4 website SVGs present, well-formed XML, no embedded
      rasters, no external references.
- [ ] Symbolic variants recolour correctly (one `currentColor` path each).
- [ ] 16 px rendering legible for every accent icon.
- [ ] Stroke weight visually identical across the set.
- [ ] Total SVG payload < 120 KB for the UI kit; each SVG under 3 KB.

## Constraints and out-of-scope

- Do not edit C++ code, CMake, or HTML/CSS — file delivery only.
- Do not touch `assets/icons/` (existing app icon) or the hero.
- Tooling note: ImageMagick 7.1.2 (`magick`) is installed; `rsvg-convert`
  and Inkscape are not.
