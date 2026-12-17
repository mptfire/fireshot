# Security policy

## Supported versions

| Version | Supported |
|---|---|
| 0.1.x (current) | yes |
| older / unreleased | no |

## Reporting a vulnerability

Please report privately: open a draft security advisory on GitHub
(https://github.com/mptfire/fireshot/security/advisories/new) or email the
maintainer (mptfire via GitHub). Do not open a public issue for a
vulnerability. Include the version/commit, steps to reproduce, and what you
observed. Expect an initial reply within a few days.

## Threat model (summary)

Fireshot is a local desktop application:

- **No network stack.** There is no HTTP client and no telemetry. The only
  IPC is the session D-Bus (`org.freedesktop.portal.Screenshot` and
  `org.freedesktop.portal.Request`).
- **Trust boundary: the desktop portal.** On Wayland the portal returns a
  file URI for the screenshot. Fireshot validates that the URI is a local
  file, reads it, and only unlinks the portal's temporary file when it is a
  regular, user-owned, non-symlink file created at/after the request start
  inside an allowlisted temp/runtime/cache directory (never the Document
  Portal `/doc` exports).
- **Capture data is personal data.** History entries are stored in
  `$XDG_DATA_HOME/fireshot/Fireshot/history` with a `0700` directory and
  `0600` files, created atomically (`O_CREAT|O_EXCL|O_NOFOLLOW`). History can
  be disabled (`--no-history`), Discard removes the just-saved entry, and a
  redacted copy/save replaces the history entry with the redacted render.
- **Exports** strip tEXt/iTXt metadata and normalise wide-gamut ICC to sRGB.
- **Out of scope**: a compromised desktop session, a compromised portal
  service, or another process running as the same user (same-user access is
  not a boundary).

## Hardening

Build with `-DCMAKE_BUILD_TYPE=Release`; CMake applies `-Wpedantic`,
`-Wformat=2`, `-Wformat-security`, `-fstack-protector-strong`,
`-fstack-clash-protection`, `_FORTIFY_SOURCE=2` (non-Debug) and
`-Wl,-z,relro,-z,now`. CI asserts `GNU_RELRO`, `BIND_NOW` and a non-executable
`GNU_STACK` in the resulting binary.
