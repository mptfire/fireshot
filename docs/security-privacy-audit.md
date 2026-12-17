# Fireshot — security & privacy audit + performance notes (2026-12-17)

Scope: whole `src/` (~3.4k lines) at commit after this round; read-only source
review + unit-test verification. No live probes.

## Trust boundaries checked

| Boundary | Review | Result |
|---|---|---|
| Network | `grep QNetwork` — none; no HTTP/Telemetry code | clean (no outbound traffic at all) |
| Website | external URLs on the landing page: only fireshot/getfireshot.mptfire.de, github.com/mptfire/fireshot, gitworkshop (footer link) | no trackers, no third-party JS/CSS/fonts |
| Process start | two `QProcess::startDetached(applicationFilePath(), {"launcher"|"editor"})` calls — constant argv, no shell | safe |
| Files written | user-chosen `--path` / launcher folder, `~/Pictures` default, history under XDG data dir | see SP-1 |
| D-Bus portal reply | `uri` parsed, image loaded, temp file removed | see SP-2 |
| Clipboard | images only (`setImage`), no text/secrets | fine |

## Findings

### SP-1 (Low, fixed) — capture history was world-readable
History screenshots were created under `~/.local/share/fireshot/Fireshot/history`
with dir `0755` and files `0644`, so any local account could read them
(screenshots often contain private content).
**Fix:** dir `0700`, files `0600` (`QFile::setPermissions` in
`saveHistoryImage`/`saveToHistory`); existing history chmod'ed.
Evidence: before `drwxr-xr-x / -rw-r--r--` → after `drwx------ / -rw-------`.

### SP-2 (Low, fixed) — portal temp file removed before validation
`onPortalResponse` called `QFile::remove(file)` before checking that the
reply was a local file URI and that the image loaded; a malformed reply could
delete a path it did not create.
**Fix:** `QUrl::isLocalFile()` check, load image first, remove only after a
successful read.

## Residual notes (not defects)

- History is unencrypted, up to 30 captures, kept until pruned — consider a
  "clear history" button + no-history option on the roadmap.
- D-Bus signal source is the session portal service (same-user trust model);
  request path is subscribed exactly (no wildcard) per the senior-dev review.
- Portal timeout/`Request.Close()` path still has no live test (needs a
  stalled portal).
- `QProcess::startDetached` uses the running binary path; no user input.

## Performance / redundancy

Done this round:
- Canvas: scaled pixmap cached in `CanvasView` — big captures no longer
  rescaled (5120x1440) on every repaint.
- History strip: thumbnails decoded with `QImageReader::setScaledSize(96x64)`
  instead of loading full-size captures at startup.

Measured: binary 0.5 MB, 43 libs, startup ~0.02 s; 52 test functions.

Candidates left (low value): duplicated copy/save wiring between
`cli.cpp` (editor command) and `Capturesession::showPreview` — factor into a
helper; `previewwindow.cpp` ~700 lines could split CanvasView out.

## Senior dev?

Recommended: yes — independent review of (a) the portal D-Bus reply path,
(b) the privacy model of the history store, (c) the CLI/editor wiring
duplication. The audit can be a scoped review, no full workflow needed.
