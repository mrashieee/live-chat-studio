# Live Chat Studio — Advertisement Kit

A complete editorial **app-review style ad set** for Live Chat Studio 0.4.0.
All artwork is built from the real app screenshots in `docs/screenshots/`
with measured edge-detection highlights, callouts and a consistent dark
blueprint visual system.

No GUI windows are opened during the build. Chromium is driven in headless
mode only, so building or previewing this folder does not steal focus from a
game or stream.

## Deliverables

### Social / display exports — `exports/`

| File | Size | Use |
| --- | --- | --- |
| `review-hero-16x9.png` | 1920 × 1080 | Main landscape hero, video thumbnail, website/social banner |
| `review-control-room-4x5.png` | 1080 × 1350 | Carousel slide 01 — Control Room |
| `review-surfaces-4x5.png` | 1080 × 1350 | Carousel slide 02 — Surfaces |
| `review-widgets-4x5.png` | 1080 × 1350 | Carousel slide 03 — Widgets |
| `review-story-9x16.png` | 1080 × 1920 | Vertical story/reel cover — Native OBS Source |

### Generated review screenshots — `screenshots/`

| File | Size | Use |
| --- | --- | --- |
| `studio-control-room-annotated.png` | 1600 × 1100 | Editorial review screenshot with control-room callouts |
| `studio-surfaces-annotated.png` | 1600 × 1100 | Editorial review screenshot with surfaces/broker callouts |
| `studio-widgets-annotated.png` | 1600 × 1100 | Editorial review screenshot with widgets callouts |

`screenshots/raw/` also contains clean cropped app screenshots and the app icon
used by the HTML templates.

### Promotional video — `video/`

| File | Size | Use |
| --- | --- | --- |
| `video/live-chat-studio-promo-16x9.mp4` | 1920 × 1080, 30 fps, 30 s | Master promo with original soundbed |
| `video/live-chat-studio-promo-9x16.mp4` | 1080 × 1920, 30 fps, 30 s | Vertical cut for Reels / Shorts / TikTok |
| `video/poster-16x9.png` | 1920 × 1080 | Video poster frame |
| `video/poster-9x16.png` | 1080 × 1920 | Vertical poster frame |
| `video/contact-sheet.png` | 16 frames | 16:9 beat check sheet |
| `video/contact-sheet-9x16.png` | 12 frames | 9:16 beat check sheet |
| `video/preview.gif` | 560 px, 8 fps | Lightweight looping preview |
| `video/player.html` | local HTML | Side-by-side video player |

The film uses the same editorial app-review system in motion: a continuous
stage, real Studio screens, measured edge-detection boxes and numbered pins,
animated cursor clicks, an OBS-source preview scene, perspective screenshot
collage and end card. See `video/README.md`, `video/facts.md` and
`video/build.sh` (headless Chromium + ffmpeg).

### Gallery + sources

- `index.html` — local gallery of every exported asset.
- `styles.css` — shared visual system.
- `build.py` — asset crop, HTML composition and headless Chromium renderer.
- `html/` — generated HTML compositions (useful for copy/layout edits).
- `video/` — 30 s promo film source, soundtrack synth, renderer, facts and exports.

## Visual direction

- **Editorial app review:** masthead, issue numbering, eyebrow, verdict block
  and clear feature hierarchy — no fake review scores or invented metrics.
- **Blueprint dark:** near-black navy canvas, 64 px technical grid with fine
  sub-grid, subtle film grain, edge vignette and ruler ticks.
- **One accent:** Adwaita blue (`#3584E4` / `#72B8FF`) drives primary
  actions, numbers, highlights and CTA emphasis. Tiny green dot = live/OBS.
- **Measured edge detection:** every highlighted UI element is outlined at its
  real pixel bounding box from the screenshot, with a glowing blue stroke,
  bright corner brackets and a numbered floating pin in the empty right margin
  of the app window. The same numbers map to the annotation legend.
- **Symmetry:** consistent 64/72 px page margins, centered screenshot stage in
  portrait/story layouts, paired 208 px annotation rail + callout cards in the
  1600 × 1100 review screenshots.

## Palette and type

| Token | Value |
| --- | --- |
| Canvas | `#070A10` → `#0A0F17` |
| Ink | `#F7FAFF` |
| Muted | `#93A3B8` |
| Accent | `#3584E4` / `#72B8FF` |
| Highlight | `#A6D4FF` / `#E4F3FF` |
| Live dot | `#65D38A` |

Typography uses local system fonts only: **Noto Sans** (display/body) and
**JetBrains Mono** (mastheads, labels, numbers, repo URL). No web fonts or
network requests are required.

## Copy + claims

All claims come from the project README/CHANGELOG for 0.4.0:

- native Wayland layer-shell overlays for chat, alerts, stats and widgets;
- YouTube Live, Twitch and Kick combined through one shared broker;
- native OBS source plugin with no screen capture;
- hidden overlays keep feeding OBS;
- per-widget opacity down to 0%;
- open source, Linux/Wayland, version 0.4.0.

Suggested post caption:

> Hands-on review: **Live Chat Studio** is a native Wayland control room for
> chat, alerts, stats and widgets — with a real OBS source and no screen capture.
> Open source, Linux, v0.4.0.
> github.com/mrashieee/live-chat-studio

## Rebuild

Requirements: `python3`, Pillow and `chromium` in `PATH` (headless mode).

```bash
python3 promotions/advertisement/build.py
```

The script re-crops the source screenshots from `docs/screenshots/`, rebuilds
all HTML compositions in `html/`, renders the PNG exports and writes
`index.html`. It writes Chromium profile data under `/tmp/opencode/`.

## Files

```text
promotions/advertisement/
├── README.md
├── build.py
├── styles.css
├── index.html
├── exports/
│   ├── review-hero-16x9.png
│   ├── review-control-room-4x5.png
│   ├── review-surfaces-4x5.png
│   ├── review-widgets-4x5.png
│   └── review-story-9x16.png
├── screenshots/
│   ├── raw/
│   │   ├── icon.png
│   │   ├── studio-control-room.png
│   │   ├── studio-surfaces.png
│   │   └── studio-widgets.png
│   ├── studio-control-room-annotated.png
│   ├── studio-surfaces-annotated.png
│   └── studio-widgets-annotated.png
├── html/
│   └── *.html
└── video/
    ├── README.md
    ├── facts.md
    ├── index.html
    ├── style.css
    ├── main.js
    ├── render.mjs
    ├── make_audio.py
    ├── build.sh
    ├── soundtrack.wav
    ├── live-chat-studio-promo-16x9.mp4
    ├── live-chat-studio-promo-9x16.mp4
    ├── poster-16x9.png
    ├── poster-9x16.png
    ├── contact-sheet.png
    ├── contact-sheet-9x16.png
    ├── preview.gif
    └── player.html
```
