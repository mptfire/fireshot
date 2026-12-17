# Graphics brief — Fireshot websites (landing + download)

**Status: DELIVERED and integrated (d60fe4e, 2026-12-17).** The graphics
agent's `fireshot-website-assets.zip` validated against this brief (6 SVGs,
favicon 16/32/48 + .ico, two 1200x630 og cards) and is imported under
`website/assets-src/` and wired into all three sites. Badge-in-action.png
(optional) was not delivered.
`website/landing/` (fireshot.mptfire.de) and `website/download/`
(getfireshot.mptfire.de). Staging reuses the landing assets; no separate
work needed. Deliver files only — the dev wires HTML/CSS.

## Context

Static dark-theme sites for Fireshot, the Qt 6 screenshot tool with a
countdown (MIT, from scratch; Flameshot was a feature reference only).
Brand assets that already exist:

- Hero/brand image: `assets/readme-hero.webp` — faceted low-poly flame with
  a white four-point spark inside orange capture-frame brackets.
- App icon derived from it: `assets/icons/` (hicolor PNGs 16-256).
- Palette: accent `#FF6A3D`, highlight `#FFB35C`, background `#141210`,
  cards `#211B17`, lines `#332A24`, text `#F2ECE7`, muted `#B8ACA3`.

## Deliverables (exact paths, inside /home/mynameissteve/Blitzwolf/dev/fireshot/)

1. `website/assets-src/logo-mark.svg` — the emblem (flame + brackets) redrawn
   as clean vector, original work, square viewBox, under 15 KB, legible from
   24 px up. This becomes the site header mark.
2. `website/assets-src/favicon-glyph.svg` + PNG exports 16/32/48 — a
   simplified small-size glyph (the current downscaled icon loses the bracket
   strokes at 16 px). Keep the flame + one bracket pair, chunky strokes.
   Also deliver `favicon.ico` (16+32 packed).
3. `website/assets-src/og-landing.png` and `website/assets-src/og-download.png`
   — 1200x630 social cards (PNG, under 300 KB each): landing = hero-based
   with the wordmark; download = "Get Fireshot" variant. Keep them visually
   distinct but clearly the same brand.
4. `website/assets-src/feature-icons/` — four 24 px-grid stroke icons in
   the bracket style, accent `#FF6A3D` on transparent:
   `countdown.svg` (ring + hand or digits), `region.svg` (corner brackets +
   rectangle), `wayland.svg` (monitor + spark), `license.svg` (scale or
   document + check).
5. Optional: `website/assets-src/badge-in-action.png` — the countdown badge
   (big number + ring, pill-shaped, dark translucent) composited over a
   blurred desktop screenshot, for the landing page. The real badge looks
   like: dark pill, orange ring emptying clockwise from 12 o'clock, big
   white seconds, small orange "CAPTURING IN" label.

Tooling on the target machine: ImageMagick 7.1.2 (`magick`) is installed;
`rsvg-convert` and Inkscape are NOT. If you rasterize locally use
`magick -background none in.svg -resize NNxNN out.png` and visually verify
small sizes.

## Constraints

- All artwork original: no Flameshot-derived shapes, no third-party icon
  sets (material, Breeze, font-awesome), no stock or AI-scraped vectors.
- Stick to the palette above; dark backgrounds are the norm.
- SVGs well-formed XML, no embedded rasters, no external references.

## Acceptance criteria

- [ ] 16 px favicon readable on both dark and light browser chrome.
- [ ] logo-mark.svg renders sharp at 24 px and 64 px.
- [ ] og PNGs: text legible at 600 px wide (Twitter crop), under 300 KB.
- [ ] Feature icons consistent stroke weight and 24 px grid alignment.
- [ ] File sizes: SVGs under 15 KB each.

## Out of scope

- HTML/CSS changes (the dev integrates).
- Staging-page graphics (reuses landing assets).
- Motion/animation.
