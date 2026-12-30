# Video facts and on-screen copy

Every word, number and demo value that appears in the promo is listed here with
its source. Nothing else is shown on screen.

## Project identities

| On-screen string | Source |
| --- | --- |
| LIVE CHAT STUDIO | `README.md` — "Live Chat Studio is the companion GTK4/libadwaita control room" |
| 0.4.0 | `meson.build` version `0.4.0`; `CHANGELOG.md` `[0.4.0] - 2026-12-29` |
| LIVE CHAT STUDIO · 0.4.0 | Same as above |
| github.com/mrashieee/live-chat-studio | `README.md:3` Source URL |
| MIT | `LICENSE`, `README.md:18` ("Free and open source under the MIT license") |

## Hook — 0.0–3.0 s

| On-screen string | Source / note |
| --- | --- |
| Your stream’s control room. | Ad tagline; grounded in `README.md:12` ("Live Chat Studio is the companion GTK4/libadwaita control room") |
| 0.4.0 · LINUX / WAYLAND | `meson.build` version; `README.md:78` ("Linux Wayland session") |
| NATIVE WAYLAND OVERLAYS | `README.md:5-8` (native Wayland overlay suite, layer-shell surfaces) |
| OBS SOURCE PLUGIN | `README.md:47-49` (native OBS Studio source plugin) |
| OPEN SOURCE | `README.md:18` |

## Control Room — 3.0–8.0 s

| On-screen string | Source / note |
| --- | --- |
| 01 · CONTROL ROOM | `README.md:12` (control room), `README.md:207` Studio Overview |
| Three platforms. One broker. | `README.md:5-6` (YouTube Live, Twitch and Kick); `README.md:50-53` (shared Python broker) |
| Apply live / Tune, then commit in one click. | `README.md:46` ("Apply styles live without reconnecting chat"); `data`/Studio header button "Apply changes" |
| One shared broker / YouTube Live · Twitch · Kick. | `README.md:5-6`, `README.md:50-53` |
| Recent chat / Service state and live messages. | `README.md:210` Overview: "Live service/broker status ... recent chat" |

## Surfaces — 8.0–13.0 s

| On-screen string | Source / note |
| --- | --- |
| 02 · SURFACES | `README.md:211` Surfaces page |
| One switch. Every surface. | `README.md:46` (header master switch starts/stops every overlay and broker); `README.md:211` |
| Independent layers / Chat, alerts, stats and widgets. | `README.md:5-8` (click-through layer-shell surfaces); `README.md:42-45` (widgets are independent layer surfaces) |
| Place & hide / Hidden overlays still feed OBS. | `README.md:191-193` ("Hidden overlays ... still publish frames to OBS") |
| Shared broker / One local process for every surface. | `README.md:50-53` (one local process fans messages out to every overlay) |

## Widgets — 13.0–18.0 s

| On-screen string | Source / note |
| --- | --- |
| 03 · WIDGETS | `README.md:42` Overlay Maker widgets |
| Widgets that feel native. | `README.md:42-45` (independent layer surfaces, saved position/state) |
| Any widget / Counter, clock, goal or ticker. | `README.md:42-45` widget types |
| Opacity to 0% / Solid to fully transparent. | `CHANGELOG.md` 0.4.0: "Opacity controls now accept 0% ... through 100%"; `README.md:248-250` widget fields include `opacity` |
| Live controls / +1, -1, reset, edit, remove. | `README.md:245-250`; `docs/screenshots/widgets.png` widget control buttons |

## Native OBS source — 18.0–23.0 s

| On-screen string | Source / note |
| --- | --- |
| NATIVE OBS SOURCE | `README.md:47-49`, `README.md:166` heading "OBS Studio source plugin (no screen capture)" |
| No screen capture. Just the source. | `README.md:166-170` (add the native source, no display capture) |
| Hidden overlays keep feeding OBS while invisible on your desktop. | `README.md:191-193` |
| NO SCREEN CAPTURE / OBS STUDIO PLUGIN | `README.md:47-49`, `README.md:166` |
| OBS SOURCE · LIVE CHAT OVERLAY | `README.md:168-169` ("add the native **Live Chat Overlay** source to OBS") |
| FEEDING OBS | `README.md:193` (hidden overlays publish frames to OBS) |
| CAMERA ONLY SCENE | `README.md:167,192` ("camera-only scene") |
| LIVE CHAT | `README.md:22` (combined chat feed) |
| @pixelpilot Love the new overlay layout! | Copied from sample message in `docs/screenshots/control-room.png` Recent chat list |
| @mossbyte Chat is so readable now. | Copied from sample message in `docs/screenshots/control-room.png` Recent chat list |
| @sunnydae Great stream — keep it up! | Copied from sample message in `docs/screenshots/control-room.png` Recent chat list |
| COUNTER · DEATHS | `docs/screenshots/widgets.png`: Counter widget, Title "Deaths", Current: 7 |
| 7 → 8 | Simulated +1 click on the screenshot's demo counter value (7 → 8); base value from `docs/screenshots/widgets.png` |
| ALERT / Super Chat | `README.md:24-29` (event alerts incl. Super Chats); `README.md:24` one at a time ("queued one at a time"); test Super Chat in `docs/screenshots/control-room.png` Quick actions |
| Hidden on desktop / Visible in OBS | Derived labels for `README.md:191-193` (hidden desktop overlays still feed OBS) |
| Native OBS source / Renders chat, alerts, stats and widgets directly inside OBS scenes. | `README.md:47-48` (vertical cut only) |
| No screen capture / Camera-only scenes stay clean — no window or monitor capture. | `README.md:166-170`, `README.md:192` (vertical cut only) |
| Hidden ≠ off / Overlays keep feeding OBS while hidden from your desktop. | `README.md:191-193` (vertical cut only) |

## Verdict / recap — 23.0–26.5 s

| On-screen string | Source / note |
| --- | --- |
| THE VERDICT | Editorial framing for the ad |
| Everything your stream needs. | Ad summary line grounded in the feature set: `README.md:5-8` |
| Chat · Alerts · Stats · Widgets · OBS | `README.md:5-8`, `README.md:47-49` |
| NATIVE WAYLAND / OBS SOURCE / OPEN SOURCE | `README.md:5-8`, `README.md:47-49`, `README.md:18` |

## End card — 26.5–30.0 s

| On-screen string | Source / note |
| --- | --- |
| LIVE CHAT STUDIO | `README.md:12` |
| Your stream’s control room. | Ad tagline (grounded in `README.md:12`) |
| github.com/mrashieee/live-chat-studio | `README.md:3` |
| OPEN SOURCE / LINUX · WAYLAND / OBS SOURCE PLUGIN | `README.md:18`, `README.md:78`, `README.md:47-49` |
| LIVE CHAT STUDIO · 0.4.0 | `meson.build`, `CHANGELOG.md` |

## Not used

- No star counts, download counts, user counts, benchmarks, percentages,
  viewer numbers, prices, sponsors, testimonials or invented review scores.
- The OBS preview in the video is a motion-graphics representation of the
  documented "native OBS source" feature using real overlay labels and sample
  values from the repo's own screenshots; it is not a recording of OBS itself.
