# Graphics brief — SUPERSEDED

**Status: superseded 2026-12-16 — do not send to a graphics agent.**

The owner supplied the artwork directly
(`assets/icons/source/fireshot-hero-1200x630.webp`, 1200x630): a faceted
flame inside capture-frame brackets. The application icon is derived from
its emblem and the full image serves as the README hero. A GUI kit is not
needed: all in-app visuals (countdown badge, region selector) are drawn in
code with QPainter, and the widgets use Qt built-ins.

The original brief is kept below for reference only.

---

# Task: Original app icon set for "Fireshot" (Qt 6 screenshot tool)

## Context

Fireshot is a from-scratch Qt 6 / C++ screenshot tool for Linux
(source: /home/mynameissteve/Blitzwolf/dev/fireshot/, private Gitea
Steve/fireshot, MIT-licensed, clean-room — Flameshot was a feature
reference only). It currently has no graphics at all: the countdown
overlay is drawn in code, and the app needs exactly one asset set —
the application icon — plus optional docs art. Everything is yours
to design from zero.

## Design direction

- Name: Fireshot. Concept space: fire / spark / ember + capture
  (frame, crosshair, flash, shutter). One clear idea, not a collage.
- Brand accent used in the app's countdown badge: #FF6A3D
  (RGB 255,106,61). Build the palette around it; dark UI backgrounds
  are the norm (the badge sits on rgba(20,20,24,215)).
- Flat, geometric, legible at 16 x 16. Must survive monochrome
  (single-color) reproduction. Avoid fine detail, thin strokes below
  ~2 px at 16 px scale, and letter-dependent marks.
- MUST be visually distinct from the Flameshot logo (a stylized flame
  in a rounded shape) — do not derive from it, from any existing icon
  set (material, font-awesome, KDE/Breeze, GNOME), or from any other
  copyrighted/trademarked work. All artwork original.

## Deliverables (exact paths, inside /home/mynameissteve/Blitzwolf/dev/fireshot/)

1. assets/icons/org.fireshot.Fireshot.svg
   - Full-color scalable master, square viewBox (e.g. 0 0 128 128),
     well-formed XML, no embedded rasters, no external references.
2. assets/icons/org.fireshot.Fireshot-symbolic.svg
   - Monochrome single-path variant, currentColor, for theme contexts.
3. PNG exports rendered from the SVG (NOT drawn separately):
   assets/icons/hicolor/{16x16,24x24,32x32,48x48,64x64,128x128,256x256}/apps/org.fireshot.Fireshot.png
4. assets/icons/source/ — the editable source (Inkscape SVG, Figma
   export, or a generator script) so the mark can be revised later.
5. assets/icons/LICENSE-NOTE.md — states: original work, (c) 2026
   mptfire (Steve), licensed MIT together with the repository.
6. Optional: assets/readme-hero.png (~1200x630) showing the mark large,
   for the README top. Skip if time-boxed.

Tooling on the target machine: ImageMagick 7.1.2 (`magick`) is
installed; `rsvg-convert` and Inkscape are NOT. If you rasterize
locally use:

  magick -background none org.fireshot.Fireshot.svg -resize 128x128 out.png

then visually verify the 16 px PNG is not muddy; if the SVG delegate
renders poorly, rasterize elsewhere or hand-tune small sizes.

## Acceptance criteria

- [ ] SVG opens in a browser and Qt's SVG imageformat without warnings.
- [ ] 16 px PNG: mark recognizable, no blur, no sub-pixel fuzz.
- [ ] Monochrome variant still reads as the same mark.
- [ ] All PNGs downscale-consistent with the SVG (same proportions).
- [ ] Palette anchored on #FF6A3D; works on both dark (#141418-ish)
      and light backgrounds.
- [ ] Total PNG payload < 100 KB; SVG < 20 KB.
- [ ] Zero third-party vector data (paths traced by hand/generated).

## Out of scope

- In-app widget styling (the badge is QPainter-drawn C++; do not
  change code).
- Tray icons, cursors, animations, screenshots for the README other
  than the optional hero.
- Any commit or push: deliver files only; the dev wires .qrc, QIcon
  and the desktop entry afterwards.
