# v0.1.1 — security & privacy hardening (release notes draft — staged, not released)

This release is a security/privacy audit response on top of v0.1.0: no
feature removals, a set of hardening fixes, and the tests that pin them.

## Security / privacy

- **History privacy** — `$XDG_DATA_HOME/fireshot/Fireshot/history` is now
  `0700` with `0600` files created atomically (`O_CREAT|O_EXCL|O_NOFOLLOW`);
  existing entries are hardened on start. `--no-history` skips history,
  **Discard** (Esc/Close) removes the just-saved entry, **Clear history**
  empties the store, and after a **Redact** the Copy/Save path replaces the
  history entry with the redacted render.
- **Portal reply handling** — local-file URI validation, and the portal's
  temp file is only unlinked after a successful read and only when it
  passes `isSafePortalTempFile` (regular, user-owned, non-symlink, fresh,
  allowlisted temp/runtime/cache directory; never `/doc` exports).
- **Portal lifecycle** — 180 s timeout, re-subscribe on a different valid
  handle path, `Request.Close` on timeout/destruction, 64-bit handle token,
  Wayland-only portal detection.
- **Exports** strip `tEXt`/`iTXt` metadata and normalise ICC to sRGB;
  Indexed8/Mono sources are converted before export.
- **Editor** adds a solid opaque **Redact** tool (irreversible block);
  Pixelate uses a larger block and warns that it is not secure for secrets.
- **Memory safety / robustness** — QPointer-guarded countdown badge,
  null-screen guards, qint64 countdown arithmetic, no leaked grabbers.
- **Build hardening** — `-fstack-protector-strong`,
  `-fstack-clash-protection`, `_FORTIFY_SOURCE=2` (non-Debug),
  `-Wl,-z,relro,-z,now`; CI asserts GNU_RELRO + BIND_NOW + non-exec
  GNU_STACK.

## Added

- Light/dark editor theme switch (light default), fixed 1100×760 editor
  window with border, `fireshot editor`, Close-after-Copy/Save option,
  Copy confirmation, 5 s delay switch, `--preview`, `--no-history`.
- README screenshots, SECURITY.md, CHANGELOG.md, CI workflow, man page,
  AppStream metadata, Flatpak manifest.

## Verification

- 62 test functions (3 suites) green; 0 build warnings.
- `readelf -lWd`: GNU_RELRO, BIND_NOW, GNU_STACK RW (non-exec).
- Independent senior-dev review: all 10 audit findings closed.

**Full diff:** v0.1.0..v0.1.1 · **Source:** GitHub / Gitea / ngit.
