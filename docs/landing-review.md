# Fireshot landing page — review, options, best practices

Date: 2026-12-17. Targets: `website/landing/` (fireshot.mptfire.de).

## What the landing page has today

- header: logo-mark.svg + "Fireshot" + nav (Features, Download)
- hero: headline "Screenshots with a countdown.", sub-line, 2 CTAs
  (Get Fireshot / See what it does), **the brand hero image** (flame-in-
  brackets, 1200x630)
- feature block: 4 cards with our feature SVGs (countdown, region, wayland,
  licence)
- status strip ("v0.1.0 is being prepared for public release")
- footer: © 2026 mptfire (Steve), MIT, Source: GitHub · ngit, download link

Assets we already made (graphics agent + owner): hero webp, 14-icon kit
(accent + symbolic, PNG fallbacks), logo-mark.svg, favicon set + favicon.ico,
og cards (1200x630 landing + download), 4 feature icons.

## What the research says (2025 dev-tool landing page studies)

- **Hero = product, not decoration.** The strongest pages show the real UI
  (a real screenshot / short demo GIF) above the fold, near the headline and
  CTA. Brand art alone "shows nothing of the product".
- **Centered hero** with a big bold headline and a supporting visual below is
  the dominant, trustworthy composition.
- **Two CTAs** in the hero (one primary download, one secondary value/demo)
  convert best.
- **Eyebrow** — small text above the title for a release/banner (e.g.
  "v0.1.0 · free & open source · Linux").
- **Feature blocks**: pick one of — full screenshots + short caption (UI-heavy
  tools), chess layout (image/text alternating), or icon+headline+text (works
  for smaller features — we use this).
- **Show real screenshots only** — a made-up graphic reads as marketing.
- **Social proof**: GitHub stars / license / "no telemetry" line.

## Gaps in our page

| Gap | Fix | Priority |
|---|---|---|
| Hero shows brand art, not the product | Real **editor screenshot** (dark theme, annotated) or a short GIF as the hero visual | **high** |
| No countdown-badge visual | The "badge in action" mock (optional item of the web brief, never delivered) or a real cropped capture | high |
| No eyebrow | Add "v0.1.0 — free & open source · Linux" above the h1 | low |
| No "how it works" steps | 3 steps: launch → drag → annotate/copy (tiny block) | medium |
| No social-proof line | a subtle "MIT · GitHub" line is already in the footer — add star count later | low |
| Brand hero | Keep the hero webp lower down as the brand illustration (it is good!) |

## Options for the landing graphic (pick)

1. **Real editor screenshot in the hero** (recommended): 1200px wide image of
   the dark editor with an arrow, a rectangle and pixelate on a real capture,
   framed with a subtle border/shadow. Cheap: we can take one from our own
   captures.
2. **Short demo GIF** (5–8 s): countdown badge counting → region → editor.
   Highest impact, needs recording (ffmpeg + our tool).
3. **Device/frame mockup**: the screenshot inside a window frame — CSS-only,
   adds little, can do it on top of option 1.
4. **Badge-in-action image**: countdown pill composited over a blurred
   desktop — good secondary visual in the "Countdown" card.

Recommendation: **option 1 + optional 4** now; option 2 later. Take the
screenshots with Fireshot itself (it is the product — using its own capture
on the page is authentic).

## Citations

- evilmartians.com/chronicles/we-studied-100-devtool-landing-pages-here-is-what-actually-works-in-2025
- poper.ai/blog/app-screenshot-landing-page (hero screenshot patterns)
- tyrads.com/mobile-app-landing-page (hero visual, CTA, social proof)
