# Post-capture UX research — Fireshot roadmap (preview / annotate / editor)

**Date:** 2026-12-17
**Question:** after a capture, what should a lightweight screenshot tool show
and do? Which of the three candidate options fits best?

## 1. How the established tools behave after a capture

| Tool | After capture | Notes / source |
|---|---|---|
| **Flameshot** | The capture stays in place and an annotation toolbar opens on it (pencil, line, arrow, rect, circle, marker, text, pixelate, blur, undo/redo, save, copy). Ctrl+C copies, Ctrl+S saves, Ctrl+Z undo, Ctrl+Q close. | repo README + capture launcher review; annotation-heavy workflow |
| **Snagit** (Windows/macOS) | Capture opens in the Snagit Editor; a setting "Preview in Editor" can be switched off, then it goes straight to the Library. "Copy to Clipboard" is a separate option. | techsmith.com tutorials; snagitpro.com |
| **macOS Screenshot** | A floating thumbnail appears bottom-right for ~5 s; click it to open Markup; otherwise it is saved/where configured. | Apple behaviour descriptions |
| **Windows Snipping Tool** | After the snip it opens in a small editor for markup and can auto-copy; floating window / notification variants. | WebNots guide |
| **Spectacle / ksnip** (Linux) | Capture then preview/annotation window; Ksnip supports annotate-before-save; both cover several capture modes. | Linux tool comparisons |

## 2. Best practices found (the pattern across all of them)

1. **Clipboard-first.** The most common destination is the clipboard — "copied, now paste it". Most tools either copy automatically or make Ctrl+C the finish line.
   (Savvyshot "clipboard-first workflow"; ScreenSnap Pro "Copy to Clipboard: On by default".)
2. **A visible preview after capture**, not a silent exit — but a *light* one:
   - macOS: a small floating thumbnail for a few seconds, click to annotate.
   - Snagit: the Editor (heavier, and users do turn it off).
   - Windows: a small editor window.
   The reason: the user wants to glance, decide "is it good?", then either copy or annotate.
3. **Settings to match the workflow**: "show preview after capture" on/off, "copy to clipboard automatically" on/off, "close after copy" on/off. (ScreenSnap Pro defaults: preview on, copy on; Savvyshot suggests preview off if every capture needs editing.)
4. **Never commit silently on a drag-release** without a choice: the classic pattern is drag → preview/annotate → Enter/Ctrl+C copies, Esc cancels. Our current auto-accept-on-release (because Copy is pre-ticked) skips the user's decision — Flameshot/Snagit let you act after capture.
5. **Esc cancels, Ctrl+S saves, Ctrl+C copies** — the mnemonic everybody uses.
6. **The annotation toolbar belongs on the capture** (Flameshot model: editing while you capture), not in a separate heavy app, for a lightweight tool.
7. **Delay/countdown is a documented need** (Snagit "Set Up a Time-Delayed Capture", "for dropdown menus") — Fireshot already has the visible countdown overlay, which neither Flameshot (no on-screen countdown) nor Snagit (numeric delay only) offers.

## 3. The three options, sized

| Option | What the user sees after dragging a region | Cost | Best when |
|---|---|---|---|
| **A — Preview window (minimal)** | Captured region opens in a window: image shown, **Copy / Save / Close** buttons. Optional auto-copy. | small (≈1 session) | getting "glance → decide" without building an editor |
| **B — Flameshot-style annotate UI** | The capture opens with the annotation toolbar: arrow, line, rect, ellipse, marker, text, pixelate/blur, numbering, colour, undo/redo, then Copy/Save. | medium-large (F6 scope) | the tool's identity is "screenshots you mark up" (why Flameshot is popular) |
| **C — Snagit-style editor** | A main window with capture history/library, annotation, outputs. | largest | documentation workflows; that is a product, not a lightweight tool |

## 4. Recommendation for Fireshot

**Build A now, design for B, skip C.**

- **A** matches the best-practice pattern with the least code: after a capture
  show the image + Copy/Save/Close; this is what macOS/Snagit users get from
  a thumbnail/editor at the lightest level.
- **B** is the natural second step: the annotation toolbar on the capture
  (Flameshot model), building on the same window A creates.
- **C** is out of scope for a lightweight tool.

**Defaults to change (found while testing, 2026-12-17):**
- launcher: **untick "Copy to clipboard" by default** (a drag must not
  auto-commit and exit silently; Enter/Ctrl+C copies, Esc cancels);
- **clipboard grace delay**: after setting the clipboard the process must
  stay alive ~200–400 ms (Klipper needs a moment to grab the image — a
  `fireshot full -c` from a text clipboard left the text in place);
- the "Show preview after capture" setting appears with option A.

## 5. Sources

- savvyshot.app/blog/clipboard-first-screenshot-workflow
- screensnap.pro/documentation/preferences (Display Quick Preview; Copy to Clipboard on by default)
- techsmith.com/learn/tutorials/snagit/how-to-capture-your-screen (Preview in Editor; Copy to Clipboard)
- snagitpro.com/stop-snagit-editor-opening-after-capture; snagitpro.com/best-screenshot-software
- webnots.com/beginners-guide-to-using-snipping-tool-in-windows-11; positioniseverything.net auto-save guide
- macOS screenshot thumbnail behaviour (lazyscreenshots.com/blog/snipping-tool-for-mac)
- freedom251.com Linux tool comparisons (Flameshot, Spectacle, ksnip, Shutter)
- techsmith.com/snagit/features/delayed-screenshot; common-captures (timer documentation)
- Flameshot repo README (keyboard shortcuts) — reviewed earlier this session
