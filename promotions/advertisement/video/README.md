# Live Chat Studio — Promotional Video

A 30-second, sound-designed promo film for Live Chat Studio 0.4.0, built from
the real Studio screenshots, measured edge-detection callouts and an original
synthesized soundtrack. Exports a 16:9 master and a purpose-laid-out 9:16 cut.

Everything is generated in code and rendered with headless Chromium, so
building or previewing it does not open a window or steal focus from other apps
or games.

## Deliverables

| File | Size | Notes |
| --- | --- | --- |
| `live-chat-studio-promo-16x9.mp4` | 1920 × 1080, 30 fps, 30 s | H.264 High / yuv420p / AAC 48 kHz stereo, ~-15 LUFS |
| `live-chat-studio-promo-9x16.mp4` | 1080 × 1920, 30 fps, 30 s | Vertical cut for Reels / Shorts / TikTok |
| `poster-16x9.png` | 1920 × 1080 | Hook poster frame |
| `poster-9x16.png` | 1080 × 1920 | Control-room poster frame |
| `contact-sheet.png` | 16 frames | Visual check sheet for 16:9 |
| `contact-sheet-9x16.png` | 12 frames | Visual check sheet for 9:16 |
| `preview.gif` | 560 px wide, 6 fps, 4.2 MB | Lightweight looping preview for README/social |
| `player.html` | local HTML | Simple side-by-side video player page |
| `soundtrack.wav` | 48 kHz stereo, 30 s | Original generated soundtrack master |

## Beat sheet

| Time | Beat | Action |
| --- | --- | --- |
| 0.0–3.0 | Hook | App icon + "Your stream's control room." kinetic headline; real Control Room screenshot floats in on the right; chips land. |
| 3.0–8.0 | 01 · Control Room | The screenshot glides to a large product stage. Edge-detection boxes and numbered pins reveal Apply changes, the three channel rows and Recent chat. A cursor clicks Apply; the annotation list lands in sequence. |
| 8.0–13.0 | 02 · Surfaces | Shared-element move: the screen crosses to the right while the copy shifts left. Outlines land on Overlay processes, Placement & visibility and Shared broker. |
| 13.0–18.0 | 03 · Widgets | Screen glides back left, crossfades to Widgets. Outlines land on Add a widget, background opacity and live controls. A cursor clicks +1 with a ripple. |
| 18.0–23.0 | Native OBS source | The app screen leaves; a stylized OBS source preview takes the stage. Chat messages arrive one by one, an alert pops, the Deaths counter ticks 7 → 8, and the "Hidden on desktop → Visible in OBS" flow strip lights up. |
| 23.0–26.5 | The verdict | Three real screenshots float as a perspective collage behind "Everything your stream needs." and feature chips. |
| 26.5–30.0 | End card | Icon, tagline, repo URL with a light-sheen pass, chips and version hold cleanly to the end. |

## Sound design

`make_audio.py` synthesizes all audio from math with NumPy — no samples, no
third-party music:

- 120 BPM D-minor bed (Dm–Bb–F–C, resolving to F on the end card) with detuned
  additive pads, sub pulses and a dotted-eighth plucked arpeggio with delay.
- Four-on-the-floor soft kick, claps, hats and an uplift in the OBS beat.
- Dual-channel risers, impacts, UI clicks at the two cursor clicks, alert blip,
  counter tick and a bell chord on the end card.
- Reverb via FFT convolution with synthetic stereo impulse responses.
- Final loudness normalize to ~-15 LUFS / -1.2 dBTP in the mux step.

## Source files

```text
promotions/advertisement/video/
├── README.md
├── facts.md            every on-screen string + source
├── index.html          single stage for 16:9 and 9:16 (?vertical=1)
├── style.css           stage, captions, console, OBS preview, end card
├── main.js             deterministic window.seek(t) animation timeline (0–30 s)
├── render.mjs          raw CDP headless-Chromium frame/still capturer (no npm deps)
├── make_audio.py       original soundtrack synth
├── build.sh            full render + encode + posters + contact sheets + preview.gif
├── soundtrack.wav      generated audio master
├── player.html         side-by-side local video player
├── preview.gif         lightweight looping preview
├── poster-16x9.png / poster-9x16.png
├── contact-sheet.png / contact-sheet-9x16.png
└── live-chat-studio-promo-16x9.mp4 / -9x16.mp4
```

## Rebuild

Requirements: `node` (18+ with built-in WebSocket), `chromium`, `ffmpeg` with
libx264 + AAC, `python3` with `numpy` and `Pillow`.

```bash
bash promotions/advertisement/video/build.sh
```

The build renders 900 JPEG frames per format into
`/tmp/opencode/live-chat-promo/` (not committed), encodes both MP4s, writes
posters and contact sheets. It runs Chromium only in `--headless=new` mode.

Preview interactively (looping, muted, no export) by serving the folder or
opening `promotions/advertisement/video/index.html` directly in a browser.
For the vertical composition use `index.html?vertical=1`.

Render a single still:

```bash
node promotions/advertisement/video/render.mjs --format horizontal --stills 6.5 --outdir /tmp/opencode/still
```

## Rights / safety

- Screenshots and app icon come from this repository
  (`docs/screenshots/`, `data/icons/`), plus the cropped ad-kit copies.
- Soundtrack is original generated audio from `make_audio.py`.
- No fake metrics, scores, user counts, prices or testimonials appear on screen;
  see `facts.md` for every string and its source.
- The OBS preview is a stylized motion-graphics depiction of the documented
  native OBS source feature, using sample messages and widget values already
  present in the repo screenshots (with the counter's +1 increment simulated).
