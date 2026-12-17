# Fireshot editor — style and design evaluation

Date: 2026-12-17 (after the F6b must-list tools landed, commit pending).

## What the editor is now

Two-row top toolbar over a canvas, history strip at the bottom, dark theme:

- **Row 1 (tools):** Arrow, Line, Rectangle, Ellipse, Pencil, Marker, Text,
  Pixelate (checkable; the active one is accent-orange), Undo, Redo · right:
  Close, Save (orange **Copy** primary).
- **Row 2 (options):** 7 colour swatches (accent, red, yellow, green, blue,
  white, black), Size − / 1.0 / + (0.5 → 4.0).
- **Canvas:** capture fitted to the window; shapes drawn in image
  coordinates so Copy/Save render them at full resolution.
- **History strip:** the last 30 captures (≤250 KB each), click to reopen.
- Dark palette matching the brand: background #1c1815, buttons #2a2320, accent
  #ff6a3d, borders #4a3d35.

## How it compares with the reference editors

| Aspect | Snagit Editor | Flameshot | Fireshot now |
|---|---|---|---|
| Layout | ribbon + right Properties pane | floating toolbar over capture | 2-row top toolbar, inline options |
| Tools | shapes, text, callouts, fill, effects | in-place tools | 8 annotation tools |
| Colour | Quick Styles presets, themes, eyedropper | colour wheel, eyedropper (G) | 7 fixed swatches |
| Size | per-tool width + shadow etc. | mouse-wheel thickness | Size − / + (0.5–4.0) |
| Undo/redo | yes | yes | yes |
| History | Library panel | history window | bottom thumbnail strip |
| Look | light by default | light | dark (brand) |

## Evaluation

**Strong points.** Compact, one screen, no modal flow; all tools visible at
once (no hidden "more" menu); text labels make it discoverable and
accessible; dark theme fits the app's accent and the website; the history
strip is one click away (Snagit's Library concept at a fraction of the UI).

**Weaknesses to fix next.**

1. **Text-only tool buttons.** The row is 8+2 text buttons — it fits at
   980 px but gets cramped narrower. The icon kit's future set (12 annotation
   icons: pencil, arrow, line, rectangle, ellipse, marker, text, blur,
   pixelate, crop, number, colour-picker) was never produced — ask the
   graphics agent to add icons beside labels.
2. **Colour is a fixed palette of 7 swatches.** Flameshot has a colour wheel
   + screen eyedropper (`G`); Snagit has Quick Styles saved presets and
   Themes (up to 8 colours + font + shadow). Next: custom colour dialog and
   an eyedropper; later Quick Styles + Theme presets (roadmap F6b styles).
3. **No contextual tool options.** Size applies to every tool; Snagit shows
   per-tool properties (text font/size, arrow head style, shadow). Acceptable
   for a lightweight tool; keep as-is until styles land.
4. **No zoom/magnifier.** Large captures are shrink-fitted; pixel-precise
   placement needs a magnifier (Flameshot has one). Later.
5. **History strip has no "current" highlight.** Small polish: select the
   item that matches the loaded image.
6. **Dark only.** Fine for the brand; could follow the system palette later.

**Verdict.** Design is right for a lightweight tool: Snagit's layout idea
(tool ribbon + recent-captures strip) reduced to two compact rows. The
highest-value next steps are the icon set (visual clarity) and a colour
dialog/eyedropper (annotation expressiveness).
