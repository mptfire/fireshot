# Fireshot

![Fireshot — Qt 6 screenshot tool for Linux](assets/readme-hero.webp)

Screenshot tool for Linux with a visible countdown before a delayed capture.
Written from scratch in C++ with Qt 6. No code is taken from Flameshot,
which served as the feature reference.

Status: prototype (0.1.0), MIT licensed (see "License" below).

## What it does

- `gui`: shows the screen and lets a region be dragged out. Enter copies,
  Ctrl+S saves, Esc cancels, arrow keys move, Shift+arrows resize,
  Ctrl+arrows move by 10. Pressing T on a selection starts a 5 s countdown
  anchored on the region; when it ends the screen is captured again and the
  same region is delivered — this is how an open menu or tooltip gets into
  the shot.
- `launcher`: opens the capture window — mode, delay, auto-snap, outputs and
  one Capture button. This is what the menu entry runs. "Show preview after
  capture" is ticked by default; "Copy to clipboard" is not, so a drag does
  not silently commit.
- `full`: captures every screen without interaction.
- `screen`: captures one monitor.
- `info`: lists the monitors and the capture backend.

Any capture command accepts:

| Option | Effect |
|---|---|
| `-d, --delay <ms>` | Wait before capturing |
| `--countdown <auto\|never>` | Show the overlay during a delay (default auto) |
| `--settle <ms>` | Pause between hiding the overlay and capturing (default 250) |
| `--autocapture <ms>` | gui only: after the drag, count down and re-capture the region automatically |
| `-p, --path <path>` | Save to a directory or a PNG file; existing files are never overwritten |
| `-c, --clipboard` | Copy to the clipboard |
| `-r, --raw` | Write the PNG to standard output |
| `--preview` | After the capture, show a preview window with Copy (Ctrl+C), Save (Ctrl+S) and Close (Esc) |

The post-capture **editor** shows the captured image on a canvas with a
small annotation toolbar (Arrow, Rectangle, Text, Undo / Ctrl+Z) and a strip
of the last 30 captures along the bottom - click a thumbnail to reopen it
(each history entry is capped at 250 KB: PNG when it fits, otherwise JPEG
with lowered quality / smaller size).
**Copy** copies the annotated image to the clipboard and closes (the process
then stays alive ~300 ms so the clipboard manager can take it), **Save**
writes to the pictures folder under an automatic name, **Close** or Escape
discards.

The countdown overlay is a small always-on-top badge showing the seconds left
and a ring that empties. The rest of the screen stays clickable, so a menu or
tooltip can be opened while it runs. Clicking the badge or pressing Escape
cancels; `+` and `-` shift the deadline by 5 seconds when the badge has focus.

Examples:

```sh
fireshot full -d 3000 -c                    # 3 s countdown, all screens to clipboard
fireshot gui --delay 5000 -p ~/Pictures     # countdown, then drag a region, auto-save
fireshot gui --autocapture 3000 -c          # drag region, 3 s countdown, fresh capture of it to clipboard
fireshot screen -n 0 --raw > monitor.png    # first monitor as a file
fireshot info
```

Exit codes: 0 success, 1 usage error, 2 capture failed, 3 cancelled.

## Build

Requires Qt 6.2 or newer (Widgets, DBus, Test), CMake 3.22 and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/src/fireshot info
```

## How it captures

- Wayland: through the `Screenshot` interface of xdg-desktop-portal, because
  the compositor does not let a regular client read the screen. A compositor
  may show a consent dialog; KDE does not for this request.
- X11: Qt grabs each screen and the results are combined into one image.
- A portal capture that gets no answer within 30 seconds is reported as
  failed, and the portal is asked to close the half-made request, so a stuck
  portal cannot hang Fireshot indefinitely.

Region selection happens on the already-captured image, so the result matches
what was selected on both platforms.
- Tooltips auto-hide after a few seconds; for those prefer a short auto-capture
countdown (--autocapture 1500) or capture menus, which stay open.

## Known limits

- No tray icon, daemon, global shortcut or settings window yet. Each run is
  one process.
- Clipboard content lives only while a clipboard manager keeps it. This
  Plasma desktop does (Klipper runs inside plasmashell), so `--clipboard`
  survives exit here; on desktops without one the copy is lost when the
  process exits. Check with: `wl-paste | file -`.
- On Wayland the selector covers the monitor under the pointer. Dragging a
  region across two monitors is not supported.
- With monitors of different scale factors, the scale of a portal capture is
  estimated from the image width.
- Keyboard focus for the badge is not guaranteed on Wayland; click to cancel.

## License

MIT, see the LICENSE file. Written from scratch for this project; Flameshot
served as the feature reference only and no code was taken from it. The icon
and hero artwork in `assets/` were created by the owner and carry the same
MIT licence.
