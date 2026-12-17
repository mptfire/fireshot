# Editor window sizing and border — plan

Date: 2026-12-17.

## Problem

- The editor window changed size with the capture: a 5120x1440 monitor grab
  stretched it (or a small one shrank it), so the window was never at the
  same place/size twice and screenshots of the editor looked inconsistent.
- Without a border the image area blends into the editor background (worst
  in the light theme), so it is unclear where the capture starts and ends.

## Decision (implemented)

1. **Fixed window size** — `setFixedSize(1100, 760)` in `PreviewWindow`:
   every capture opens the editor at exactly the same size; the image is
   scaled (fitRect, preserved aspect, centred) inside the canvas. The window
   cannot be resized by dragging its edges, so the layout (toolbar, options
   row, history strip) stays identical for every capture.
2. **Firm border around the image** — a 2 px accent (#FF6A3D) rectangle is
   drawn around the fitted image in `CanvasView::paintEvent`, so the capture
   area is clearly distinguished from the editor background in both the
   light and dark theme.

## Alternatives considered

- Maximise / fit-to-screen window — still varies per display, not uniform.
- Remember last window size in QSettings — uniform only after the first
  manual resize; not "same for every capture".
- Frameless window with custom border — loses the native KDE title bar and
  drag/resize behaviour; unnecessary.

## Test

`TestPreviewWindow::editorWindowHasFixedSize` asserts
minimumSize == maximumSize == 1100x760 for a small capture.
