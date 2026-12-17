# Research: Napp / Napplet stores and a "Fireshot Heavy" variant

Saved 2026-12-17 for later review. **Owner decisions this round:**
- Fireshot as a **Verdana Napp — NO-GO** (browser sandbox cannot capture the OS screen).
- Fireshot **web version — makes no sense** (same reason; kept as no-go).
- Two **possible side projects** recorded for later: a Napp Store and a Napplet Store.
- **Fireshot Heavy** — a full-functioning heavier version (screen video capture, full
  editor, recording workflow) — considered as a separate project branch.

## Is there a Napp Store?

- No dedicated, consolidated *Napp store* was found. Napps (Verdana, NIP 35130 events)
  are discovered by launchers:
  - **Verdana** (fiatjaf) — desktop/Android; its launcher fetches nsites, napps and
    applets (napplet.run docs mention a "browser launcher" and an eskema/nostrapps
    launcher that fetches nsites, napps and napplets).
  - **eskema/nostrapps** — "Browser-based launcher for Nostr napps. Work in progress."
    (github.com/eskema/nostrapps) — metadata.json + window.napp/window.nostrdb bridge.
  - A "Nostr Apps" initiative (Balas) — a place to launch small composable Nostr apps.
  - napplet.run publish a port skill: `napplet-port-napp` — port an eskema/nostrapps NAPP
    (metadata.json, window.napp, window.nostrdb) into a NIP-5D + NAP napplet.
- Verdict: **the Napp Store is a gap / opportunity** — a curated, searchable directory and
  signed-release index for Napps (kind 35130) does not exist as a dedicated product.

## Is there a Napplet Store?

- **Yes — napplet.run runs an app store**: https://napplet.run/apps/ —
  "Find your next small obsession. Play curated napplets and discover signed releases
  from the community."
- napplet.run itself is the napplet **showcase, explainer, NAP directory and SDK docs**
  (NIP-5D, @napplet/* packages: core, shim, sdk, nap, vite-plugin, cli, conformance,
  boilerplate; agent skills; `napplet create`).
- The protocol also has a draft **NAP-CATALOG** — runtime napplet discovery — and a
  **NAP-LAUNCH** proposal (user-confirmed launch).
- Verdict: a Napplet Store **exists** (napplet.run/apps + shell catalogs); a side project
  could be an alternative/independent Napplet directory, or a store-indexer for shells
  (Napplets are NIP-5D: kinds 5129 / 15129 / 35129, nSites 35128, WebXDC).

## Fireshot Heavy — separate project branch

Idea: a heavier sibling of Fireshot (same Qt 6 code base or a shared library) with:
- **screen video capture** (region/full/window, system audio?) — the main differentiator,
- the full editor (all annotation tools, styles/themes),
- tray + D-Bus + global shortcuts + settings window,
- possibly upload (Blossom), scheduled/burst capture.

It is the "Snagit-class" direction: not the lightweight 0.5 MB tool but a full
recorder + editor. Decision: **branch to a new project** (working name "Fireshot Heavy"),
not part of Fireshot 0.1.x.

## Sources (2026-12-17)

- napplet.run/llms.txt (app store link, NAP directory, packages, agent skills)
- alpika.de "Apps inside Nostr clients: webxdc, napplets and napps" (kind 35130,
  NAPP.md by eskema, Verdana, window.nostr/nostrdb/napp)
- github.com/eskema/nostrapps (browser launcher, WIP)
- nostr nevent on "Nostr Apps" (Balas)
