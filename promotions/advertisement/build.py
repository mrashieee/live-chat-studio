#!/usr/bin/env python3
"""Build the Live Chat Studio editorial ad set with headless Chromium.

No GUI windows are opened; Chromium runs in headless mode only, so this script
is safe to run while playing a game or streaming.
"""

from __future__ import annotations

import html
import os
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
RAW = HERE / "screenshots" / "raw"
EXPORTS = HERE / "exports"
HTML_DIR = HERE / "html"
SCREEN_OUT = HERE / "screenshots"
DOC_SHOTS = ROOT / "docs" / "screenshots"
ICON = ROOT / "data" / "icons" / "dev.rashix.LiveChatStudio.png"

SHOT_W, SHOT_H = 1120, 1018
CROP = (25, 25, 1145, 1043)  # trims the black surround from docs/screenshots
SHOT_KEYS = {
    "control-room": "studio-control-room.png",
    "surfaces": "studio-surfaces.png",
    "widgets": "studio-widgets.png",
}
ICON_NAME = "icon.png"

# Boxes measured from the real screenshots in docs/screenshots, in the cropped
# 1120x1018 coordinate space. These drive the edge-detection outlines.
BOXES = {
    "control-room": {
        "apply": (828, 5, 132, 35),
        "channels": (385, 344, 573, 163),
        "recent": (385, 831, 573, 113),
    },
    "surfaces": {
        "processes": (385, 210, 573, 163),
        "placement": (385, 438, 573, 138),
        "broker": (385, 676, 573, 68),
    },
    "widgets": {
        "add": (384, 210, 574, 53),
        "opacity": (384, 619, 574, 53),
        "controls": (384, 784, 574, 53),
    },
}

BASE_CSS = (HERE / "styles.css").read_text(encoding="utf-8")
REPO_URL = "github.com/mrashieee/live-chat-studio"


def ensure_assets() -> None:
    RAW.mkdir(parents=True, exist_ok=True)
    EXPORTS.mkdir(parents=True, exist_ok=True)
    HTML_DIR.mkdir(parents=True, exist_ok=True)
    SCREEN_OUT.mkdir(parents=True, exist_ok=True)
    for key, filename in SHOT_KEYS.items():
        src = DOC_SHOTS / f"{key}.png"
        im = Image.open(src).convert("RGB").crop(CROP)
        im.save(RAW / filename, optimize=True)
    shutil.copyfile(ICON, RAW / ICON_NAME)


def esc(text: str) -> str:
    return html.escape(text, quote=True)


def h(value: float) -> str:
    return f"{value:.2f}px"


def box(shot: str, key: str) -> tuple[int, int, int, int]:
    return BOXES[shot][key]


def shot_height(width: float) -> float:
    return width * SHOT_H / SHOT_W


def edge_svg(shot: str, active: tuple[str, ...], uid: str) -> str:
    defs = f"""
    <defs>
      <filter id="glow-{uid}" x="-40%" y="-40%" width="180%" height="180%">
        <feGaussianBlur stdDeviation="4.2" result="b"/>
        <feMerge><feMergeNode in="b"/></feMerge>
      </filter>
      <filter id="glow2-{uid}" x="-40%" y="-40%" width="180%" height="180%">
        <feGaussianBlur stdDeviation="1.4" result="b"/>
        <feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge>
      </filter>
    </defs>"""
    parts = []
    for key in active:
        x, y, w, hgt = box(shot, key)
        b, L = 5, 16
        brackets = " ".join(
            [
                f"M {x - b} {y + L} L {x - b} {y - b} L {x + L} {y - b}",
                f"M {x + w - L} {y - b} L {x + w + b} {y - b} L {x + w + b} {y + L}",
                f"M {x + w + b} {y + hgt - L} L {x + w + b} {y + hgt + b} L {x + w - L} {y + hgt + b}",
                f"M {x + L} {y + hgt + b} L {x - b} {y + hgt + b} L {x - b} {y + hgt - L}",
            ]
        )
        parts.append(
            f'<rect x="{x}" y="{y}" width="{w}" height="{hgt}" rx="10" fill="none" '
            f'stroke="#4F9EFF" stroke-width="4.5" opacity="0.50" filter="url(#glow-{uid})"/>'
        )
        parts.append(
            f'<rect x="{x}" y="{y}" width="{w}" height="{hgt}" rx="10" fill="none" '
            f'stroke="#A6D4FF" stroke-width="1.35" opacity="0.96" vector-effect="non-scaling-stroke"/>'
        )
        parts.append(
            f'<path d="{brackets}" fill="none" stroke="#E4F3FF" stroke-width="2.4" '
            f'stroke-linecap="square" vector-effect="non-scaling-stroke" '
            f'filter="url(#glow2-{uid})"/>'
        )
    return (
        f'<svg class="edge-overlay" viewBox="0 0 {SHOT_W} {SHOT_H}" '
        f'preserveAspectRatio="none" aria-hidden="true">{defs}{"".join(parts)}</svg>'
    )


def pins_html(shot: str, active: tuple[str, ...]) -> str:
    parts = []
    for idx, key in enumerate(active, 1):
        x, y, w, hgt = box(shot, key)
        left_pct = (x + w) / SHOT_W * 100
        top_pct = (y + hgt / 2) / SHOT_H * 100
        parts.append(
            f'<div class="pin" style="left:calc({left_pct:.4f}% + 8px);'
            f'top:calc({top_pct:.4f}% - 15px);">{idx:02d}</div>'
        )
    return "".join(parts)


def shot_html(
    shot: str,
    x: float,
    y: float,
    width: float,
    active: tuple[str, ...],
    pins: bool = True,
) -> str:
    height = shot_height(width)
    uid = f"{shot}-{int(x)}-{int(y)}-{len(active)}"
    pins = pins_html(shot, active) if pins else ""
    return (
        f'<div class="shot" style="left:{h(x)};top:{h(y)};width:{h(width)};height:{h(height)};">'
        f'<img src="../screenshots/raw/{SHOT_KEYS[shot]}" alt="Live Chat Studio {esc(shot)} screen">'
        f"{edge_svg(shot, active, uid)}{pins}</div>"
    )


def backdrop_html(x: float, y: float, width: float, off: float = 14) -> str:
    height = shot_height(width)
    return (
        f'<div class="shot-backdrop" style="left:{h(x - off)};top:{h(y - off)};'
        f'width:{h(width + 2 * off)};height:{h(height + 2 * off)};"></div>'
    )


def aura_html(style: str) -> str:
    return f'<div class="aura" style="{style}"></div>'


def decor(glow_a: str, glow_b: str) -> str:
    return "".join(
        [
            '<div class="bg-base"></div>',
            f'<div class="glow" style="{glow_a}"></div>',
            f'<div class="glow soft" style="{glow_b}"></div>',
            '<div class="bg-grid"></div>',
            '<div class="bg-grid-fine"></div>',
            '<div class="bg-noise"></div>',
            '<div class="vignette"></div>',
            '<div class="topline"></div>',
            '<div class="ruler-top"></div>',
            '<div class="ruler-bottom"></div>',
        ]
    )


def masthead(
    left: str,
    mid: str,
    right: str,
    x: float,
    y: float,
    width: float,
    compact: bool = False,
) -> str:
    cls = "masthead compact" if compact else "masthead"
    return (
        f'<div class="{cls}" style="left:{h(x)};top:{h(y)};width:{h(width)};">'
        f'<div class="brand"><img src="../screenshots/raw/{ICON_NAME}" alt="">'
        f"<span>{esc(left)}</span></div>"
        f'<div class="mid">{esc(mid)}</div>'
        f'<div class="right">{esc(right)}</div></div>'
    )


def legend_rows(rows: list[tuple[str, str, str]]) -> str:
    out = ['<div class="legend" style="left:72px;top:535px;width:690px;">']
    for num, title, desc in rows:
        out.append(
            f'<div class="legend-row"><div class="num">{esc(num)}</div>'
            f'<div class="legend-copy"><div class="legend-title">{esc(title)}</div>'
            f'<div class="legend-desc">{esc(desc)}</div></div></div>'
        )
    out.append("</div>")
    return "".join(out)


def legend_grid(
    rows: list[tuple[str, str, str]], x: float, y: float, width: float
) -> str:
    out = [
        f'<div class="legend-grid" style="left:{h(x)};top:{h(y)};width:{h(width)};">'
    ]
    for num, title, desc in rows:
        out.append(
            f'<div class="legend-item"><div class="num">{esc(num)}</div>'
            f'<div class="legend-copy"><div class="legend-title">{esc(title)}</div>'
            f'<div class="legend-desc">{esc(desc)}</div></div></div>'
        )
    out.append("</div>")
    return "".join(out)


def page(title: str, width: int, height: int, body: str) -> str:
    return (
        f'<!doctype html><html lang="en"><head><meta charset="utf-8">'
        f'<meta name="viewport" content="width={width}, initial-scale=1">'
        f"<title>{esc(title)}</title><style>{BASE_CSS}</style></head>"
        f'<body><div class="stage" style="width:{width}px;height:{height}px;">{body}</div></body></html>'
    )


# ---------------------------------------------------------------------------
# 16:9 hero
# ---------------------------------------------------------------------------
def make_hero() -> tuple[str, str, int, int]:
    W, H = 1920, 1080
    shot = "control-room"
    active = ("apply", "channels", "recent")
    rows = [
        (
            "01",
            "Apply live, not later",
            "Tune overlays, channels and styles, then commit in one click.",
        ),
        (
            "02",
            "Three platforms, one broker",
            "YouTube Live, Twitch and Kick arrive in a single chat feed.",
        ),
        (
            "03",
            "Status at a glance",
            "Service state, linked channels and recent chat stay up front.",
        ),
    ]
    parts = [
        decor(
            "left:560px;top:-40px;width:1460px;height:1200px;",
            "left:-260px;top:620px;width:780px;height:620px;",
        ),
        masthead(
            "Live Chat Studio",
            "App Review",
            "Open source · Linux · v0.4.0",
            72,
            42,
            1776,
        ),
        '<div class="eyebrow" style="left:72px;top:148px;">Hands-on review · Wayland streaming</div>',
        '<h1 class="headline" style="left:70px;top:188px;width:780px;font-size:88px;">'
        'Your stream’s<br><span class="accent">control room.</span></h1>',
        '<p class="lede" style="left:72px;top:388px;width:625px;font-size:24px;line-height:1.38;">'
        "Chat, alerts, stats and widgets in one native Wayland suite — with a real OBS source and no browser-source bloat.</p>",
        legend_rows(rows),
        '<div class="verdict" style="left:72px;top:810px;width:640px;">'
        '<div class="verdict-label">The verdict</div>'
        '<div class="verdict-text">No browser source. No screen capture. Finally, a control room built for Wayland.</div></div>',
        '<div class="footer-bar" style="left:72px;top:948px;width:700px;flex-direction:column;align-items:flex-start;gap:10px;'
        'border-top:1px solid rgba(255,255,255,.12);padding-top:16px;">'
        '<div class="chip-row"><span class="chip accent">Wayland native</span>'
        '<span class="chip"><span class="dot"></span>OBS source plugin</span>'
        '<span class="chip">Open source</span></div>'
        f'<div class="repo">{REPO_URL}<span class="arrow">↗</span></div></div>',
        aura_html(
            "left:760px;top:40px;width:1220px;height:1020px;filter:blur(26px);"
            "background:radial-gradient(closest-side, rgba(53,132,228,.32), rgba(53,132,228,.08) 55%, transparent 78%);"
        ),
        backdrop_html(930, 148, 918),
        shot_html(shot, 930, 148, 918, active),
    ]
    return (
        "review-hero-16x9",
        page("Live Chat Studio — App Review Hero", W, H, "".join(parts)),
        W,
        H,
    )


# ---------------------------------------------------------------------------
# 4:5 carousel cards
# ---------------------------------------------------------------------------
def make_portrait(
    key: str,
    idx: int,
    eyebrow: str,
    headline_html: str,
    subhead: str,
    shot: str,
    active: tuple[str, ...],
    rows: list[tuple[str, str, str]],
) -> tuple[str, str, int, int]:
    W, H = 1080, 1350
    parts = [
        decor(
            "left:30px;top:170px;width:1140px;height:1040px;",
            "left:-260px;top:840px;width:700px;height:620px;",
        ),
        masthead(
            "Live Chat Studio",
            f"App Review · {idx:02d} / 03",
            "0.4.0 · Open source",
            64,
            34,
            952,
            compact=True,
        ),
        f'<div class="eyebrow" style="left:64px;top:108px;font-size:12.5px;">{esc(eyebrow)}</div>',
        f'<h1 class="headline" style="left:62px;top:139px;width:952px;font-size:76px;">{headline_html}</h1>',
        f'<p class="lede" style="left:64px;top:299px;width:920px;font-size:21.5px;line-height:1.35;">{esc(subhead)}</p>',
        aura_html(
            "left:10px;top:270px;width:1060px;height:940px;filter:blur(24px);"
            "background:radial-gradient(closest-side, rgba(53,132,228,.30), rgba(53,132,228,.07) 55%, transparent 78%);"
        ),
        backdrop_html(84, 350, 912),
        shot_html(shot, 84, 350, 912, active),
        legend_grid(rows, 84, 1204, 912),
        '<div class="footer-bar" style="left:84px;top:1290px;width:912px;">'
        f'<div class="repo">{REPO_URL}<span class="arrow">↗</span></div>'
        '<div class="cta-right">Open source · v0.4.0</div></div>',
    ]
    return (
        key,
        page(f"Live Chat Studio — {eyebrow.title()}", W, H, "".join(parts)),
        W,
        H,
    )


# ---------------------------------------------------------------------------
# 9:16 story
# ---------------------------------------------------------------------------
def make_story() -> tuple[str, str, int, int]:
    W, H = 1080, 1920
    active = ("processes", "placement", "broker")
    features = [
        (
            "01",
            "Native OBS source",
            "Renders chat, alerts, stats and widgets directly inside OBS scenes.",
        ),
        (
            "02",
            "No screen capture",
            "Camera-only scenes stay clean — no window or monitor capture.",
        ),
        (
            "03",
            "Hidden ≠ off",
            "Overlays keep feeding OBS while hidden from your desktop.",
        ),
    ]
    feature_html = "".join(
        f'<div class="feature-row"><div class="num">{n}</div><div>'
        f'<div class="feature-title">{esc(t)}</div><div class="feature-desc">{esc(d)}</div></div></div>'
        for n, t, d in features
    )
    parts = [
        decor(
            "left:-100px;top:380px;width:1280px;height:1220px;",
            "left:580px;top:1300px;width:740px;height:620px;",
        ),
        masthead(
            "Live Chat Studio",
            "App Review · OBS Source",
            "0.4.0 · Open source",
            64,
            42,
            952,
            compact=True,
        ),
        '<div class="eyebrow" style="left:64px;top:132px;font-size:12.5px;">Native OBS Source</div>',
        '<h1 class="headline" style="left:62px;top:168px;width:956px;font-size:86px;line-height:.94;">'
        'No screen<br>capture.<br><span class="accent">Just the source.</span></h1>',
        '<p class="lede" style="left:64px;top:438px;width:860px;font-size:23px;line-height:1.38;">'
        "Live Chat Studio renders chat, alerts, stats and widgets straight into OBS — even while the desktop overlays stay hidden.</p>",
        aura_html(
            "left:10px;top:420px;width:1060px;height:1040px;filter:blur(26px);"
            "background:radial-gradient(closest-side, rgba(53,132,228,.30), rgba(53,132,228,.08) 55%, transparent 78%);"
        ),
        backdrop_html(90, 548, 900),
        shot_html("surfaces", 90, 548, 900, active),
        '<div class="floating-badge" style="left:748px;top:500px;">'
        '<span class="status-dot"></span>OBS Source · No Capture</div>',
        f'<div class="feature-list" style="left:64px;top:1402px;width:952px;">{feature_html}</div>',
        '<div class="cta-bar" style="left:64px;top:1692px;width:952px;">'
        '<div><div class="cta-kicker">Open source · Linux · Wayland</div>'
        f'<div class="cta-main">{REPO_URL}</div></div>'
        '<div class="cta-arrow">↗</div></div>',
        '<div class="footer-bar" style="left:64px;top:1838px;width:952px;">'
        '<div class="chip-row"><span class="chip accent">Wayland layer-shell</span>'
        '<span class="chip">Open source</span></div>'
        '<div class="cta-right">Live Chat Studio · v0.4.0</div></div>',
    ]
    return (
        "review-story-9x16",
        page("Live Chat Studio — Native OBS Source", W, H, "".join(parts)),
        W,
        H,
    )


# ---------------------------------------------------------------------------
# Annotated editorial screenshots (1600x1100)
# ---------------------------------------------------------------------------
def leader_layer(paths: list[tuple[str, float, float]]) -> str:
    parts = []
    for d, tx, ty in paths:
        parts.append(
            f'<path d="{d}" fill="none" stroke="#6FB4FF" stroke-width="1.5" '
            f'stroke-linecap="round" stroke-linejoin="round" opacity="0.72"/>'
        )
        parts.append(
            f'<circle cx="{tx:.2f}" cy="{ty:.2f}" r="3.6" fill="#D6ECFF" stroke="#0A111B" stroke-width="1.2"/>'
        )
    return (
        '<svg class="leader-layer" viewBox="0 0 1600 1100" preserveAspectRatio="none" aria-hidden="true">'
        + "".join(parts)
        + "</svg>"
    )


def make_annotated(
    key: str,
    idx: int,
    shot: str,
    active: tuple[str, ...],
    rail_kicker: str,
    rail_copy: str,
    rail_tags: list[str],
    rail_verdict: str,
    notes: list[tuple[str, str, str, str, str]],  # num, title, desc, boxkey, route
) -> tuple[str, str, int, int]:
    W, H = 1600, 1100
    SX, SY, SW = 280, 116, 1040
    scale = SW / SHOT_W
    rail_tags_html = "".join(
        f'<span class="rail-tag">{esc(t)}</span>' for t in rail_tags
    )
    parts = [
        decor(
            "left:70px;top:-40px;width:1380px;height:1120px;",
            "left:-300px;top:660px;width:760px;height:640px;",
        ),
        masthead(
            "Live Chat Studio",
            f"Review Screenshot · {idx:02d} / 03",
            "0.4.0 · Open source",
            36,
            30,
            1528,
            compact=True,
        ),
        aura_html(
            "left:150px;top:20px;width:1300px;height:1040px;filter:blur(28px);"
            "background:radial-gradient(closest-side, rgba(53,132,228,.27), rgba(53,132,228,.07) 55%, transparent 78%);"
        ),
        backdrop_html(SX, SY, SW),
        shot_html(shot, SX, SY, SW, active, pins=False),
        f'<div class="rail" style="left:36px;top:140px;">'
        f'<div class="rail-kicker">{esc(rail_kicker)}</div>'
        f'<div class="rail-num">{idx:02d}</div>'
        '<div class="rail-rule"></div>'
        f'<div class="rail-copy">{esc(rail_copy)}</div>'
        f'<div class="rail-tags">{rail_tags_html}</div></div>',
        f'<div class="rail-verdict" style="left:36px;top:894px;">'
        f'<div class="label">Verdict</div><div class="text">{esc(rail_verdict)}</div></div>',
    ]
    leaders: list[tuple[str, float, float]] = []
    for num, title, desc, box_key, route in notes:
        bx, by, bw, bh = box(shot, box_key)
        bx_s = SX + bx * scale
        by_s = SY + by * scale
        bw_s = bw * scale
        bh_s = bh * scale
        target_x_right = bx_s + bw_s + 2.0
        target_y_mid = by_s + bh_s / 2.0
        if route == "top":
            card_top = 148
            start_y = card_top + 48.0
            tx = bx_s + bw_s / 2.0
            ty = by_s
            d = (
                f"M 1356 {start_y:.2f} L 1336 {start_y:.2f} L 1336 98 "
                f"L {tx:.2f} 98 L {tx:.2f} {ty:.2f}"
            )
            leaders.append((d, tx, ty))
        else:
            card_top = round(target_y_mid - 48)
            start_y = card_top + 48.0
            d = (
                f"M 1356 {start_y:.2f} L 1336 {start_y:.2f} "
                f"L 1336 {target_y_mid:.2f} L {target_x_right:.2f} {target_y_mid:.2f}"
            )
            leaders.append((d, target_x_right, target_y_mid))
        parts.append(
            f'<div class="note-card" style="left:1356px;top:{card_top}px;">'
            f'<div class="note-head"><div class="note-num">{esc(num)}</div>'
            f'<div class="note-title">{esc(title)}</div></div>'
            f'<div class="note-desc">{esc(desc)}</div></div>'
        )
    parts.insert(6, leader_layer(leaders))
    return (
        key,
        page(
            f"Live Chat Studio — {rail_kicker.title()} Review Screenshot",
            W,
            H,
            "".join(parts),
        ),
        W,
        H,
    )


# ---------------------------------------------------------------------------
# Rendering + gallery
# ---------------------------------------------------------------------------
def render_chromium(
    name: str, html_text: str, out_path: Path, width: int, height: int
) -> None:
    html_path = HTML_DIR / f"{name}.html"
    html_path.write_text(html_text, encoding="utf-8")
    env = os.environ.copy()
    env.setdefault("NO_AT_BRIDGE", "1")
    cmd = [
        "chromium",
        "--headless=new",
        "--no-sandbox",
        "--disable-gpu",
        "--hide-scrollbars",
        "--force-device-scale-factor=1",
        "--no-first-run",
        "--no-default-browser-check",
        "--disable-background-networking",
        "--disable-extensions",
        "--disable-sync",
        "--user-data-dir=/tmp/opencode/chrome-ad-profile",
        f"--window-size={width},{height}",
        f"--screenshot={out_path}",
        html_path.resolve().as_uri(),
    ]
    subprocess.run(
        cmd, check=True, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )


def write_gallery(assets: list[dict]) -> None:
    cards = []
    for a in assets:
        cards.append(
            f'<figure class="card"><a href="{esc(a["path"])}" target="_blank">'
            f'<img src="{esc(a["path"])}" alt="{esc(a["title"])}" loading="lazy"></a>'
            f'<figcaption><div class="cap-top"><strong>{esc(a["title"])}</strong>'
            f"<span>{a['size']}</span></div>"
            f"<p>{esc(a['desc'])}</p></figcaption></figure>"
        )
    doc = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Live Chat Studio — Advertisement Kit</title>
<style>
* {{ box-sizing: border-box; }}
body {{ margin: 0; background: #06090E; color: #EDF4FC; font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; }}
header {{ padding: 48px 6vw 30px; border-bottom: 1px solid rgba(255,255,255,.1); }}
.kicker {{ font-family: 'JetBrains Mono', monospace; font-size: 12px; letter-spacing: .16em; text-transform: uppercase; color: #73B6FF; }}
h1 {{ margin: 12px 0 10px; font-size: clamp(32px, 5vw, 64px); letter-spacing: -.05em; line-height: .98; }}
header p {{ margin: 0; color: #9DACBF; max-width: 760px; line-height: 1.55; }}
main {{ padding: 36px 6vw 80px; display: grid; grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); gap: 26px; align-items: start; }}
.card {{ margin: 0; background: #0B111A; border: 1px solid rgba(255,255,255,.12); border-radius: 14px; overflow: hidden; box-shadow: 0 20px 50px rgba(0,0,0,.35); }}
.card img {{ display: block; width: 100%; height: auto; }}
figcaption {{ padding: 14px 16px 16px; }}
.cap-top {{ display: flex; justify-content: space-between; gap: 12px; align-items: baseline; }}
.cap-top strong {{ font-size: 15px; }}
.cap-top span {{ font-family: 'JetBrains Mono', monospace; font-size: 10.5px; color: #7FB9FF; white-space: nowrap; }}
figcaption p {{ margin: 6px 0 0; color: #91A1B5; font-size: 13px; line-height: 1.45; }}
footer {{ padding: 0 6vw 50px; color: #7F8EA2; font-size: 12px; font-family: 'JetBrains Mono', monospace; }}
</style></head><body>
<header>
  <div class="kicker">Live Chat Studio · Advertisement Kit</div>
  <h1>Editorial app-review ad set.</h1>
  <p>Real screenshots, measured edge-detection callouts, and a consistent blueprint-dark visual system. Every asset is rendered from the app screenshots in <code>docs/screenshots/</code>; rebuild with <code>python3 promotions/advertisement/build.py</code>. <a href="video/player.html" style="color:#8FC6FF">Watch the 30-second promo film →</a></p>
</header>
<main>{"".join(cards)}</main>
<footer>Live Chat Studio 0.4.0 · {REPO_URL}</footer>
</body></html>"""
    (HERE / "index.html").write_text(doc, encoding="utf-8")


def main() -> int:
    if shutil.which("chromium") is None:
        print("chromium not found in PATH", file=sys.stderr)
        return 1
    ensure_assets()

    exports_meta = [
        (
            "review-hero-16x9",
            "Hero · 16:9",
            "1920 × 1080",
            "Primary landscape review ad with control-room screenshot and numbered annotation legend.",
        ),
        (
            "review-control-room-4x5",
            "Carousel 01 · Control Room",
            "1080 × 1350",
            "Portrait review slide for the control room overview and one-click Apply workflow.",
        ),
        (
            "review-surfaces-4x5",
            "Carousel 02 · Surfaces",
            "1080 × 1350",
            "Portrait review slide for independent Wayland surfaces and the shared broker.",
        ),
        (
            "review-widgets-4x5",
            "Carousel 03 · Widgets",
            "1080 × 1350",
            "Portrait review slide for native widgets, controls and per-widget opacity.",
        ),
        (
            "review-story-9x16",
            "Story · Native OBS Source",
            "1080 × 1920",
            "Vertical editorial story ad focused on the native OBS source plugin and no screen capture.",
        ),
        (
            "studio-control-room-annotated",
            "Review Screenshot 01 · Control Room",
            "1600 × 1100",
            "Annotated editorial screenshot with edge-detection callouts.",
        ),
        (
            "studio-surfaces-annotated",
            "Review Screenshot 02 · Surfaces",
            "1600 × 1100",
            "Annotated editorial screenshot with edge-detection callouts.",
        ),
        (
            "studio-widgets-annotated",
            "Review Screenshot 03 · Widgets",
            "1600 × 1100",
            "Annotated editorial screenshot with edge-detection callouts.",
        ),
    ]
    gallery_assets = []

    def build_and_record(
        result: tuple[str, str, int, int],
        out_dir: Path,
        prefix: str,
        meta: dict | None = None,
    ) -> None:
        name, html_text, width, height = result
        out_path = out_dir / f"{prefix}{name}.png"
        render_chromium(f"{prefix}{name}", html_text, out_path, width, height)
        if meta:
            gallery_assets.append(
                {
                    "title": meta["title"],
                    "size": meta["size"],
                    "desc": meta["desc"],
                    "path": str(out_path.relative_to(HERE)),
                }
            )
        print(f"rendered {out_path.relative_to(HERE)}")

    meta_by_name = {
        m[0]: {"title": m[1], "size": m[2], "desc": m[3]} for m in exports_meta
    }

    # Landscape hero.
    hero = make_hero()
    build_and_record(hero, EXPORTS, "", meta_by_name[hero[0]])

    # Portrait carousel.
    portraits = [
        make_portrait(
            "review-control-room-4x5",
            1,
            "Control Room",
            'Your stream’s<br><span class="accent">control room.</span>',
            "Native Wayland overlays, channels and chat — with no browser source.",
            "control-room",
            ("apply", "channels", "recent"),
            [
                ("01", "Apply live", "One click commits changes."),
                ("02", "3 platforms", "YouTube, Twitch and Kick."),
                ("03", "Recent chat", "Live activity at a glance."),
            ],
        ),
        make_portrait(
            "review-surfaces-4x5",
            2,
            "Surfaces",
            'One switch.<br><span class="accent">Every surface.</span>',
            "Chat, alerts, stats and widgets as independent click-through layers.",
            "surfaces",
            ("processes", "placement", "broker"),
            [
                ("01", "Independent layers", "Stop or start each surface."),
                ("02", "Place & hide", "Hidden overlays still feed OBS."),
                ("03", "Shared broker", "One process, three platforms."),
            ],
        ),
        make_portrait(
            "review-widgets-4x5",
            3,
            "Widgets",
            'Widgets that<br><span class="accent">feel native.</span>',
            "Counters, goals, timers and tickers with per-widget opacity.",
            "widgets",
            ("add", "opacity", "controls"),
            [
                ("01", "Any widget", "Counter, clock, goal, ticker."),
                ("02", "Opacity to 0%", "Transparent when you need it."),
                ("03", "Live controls", "+1, -1, reset, edit, remove."),
            ],
        ),
    ]
    for p in portraits:
        build_and_record(p, EXPORTS, "", meta_by_name[p[0]])

    # Story.
    story = make_story()
    build_and_record(story, EXPORTS, "", meta_by_name[story[0]])

    # Annotated screenshots.
    annotated = [
        make_annotated(
            "studio-control-room-annotated",
            1,
            "control-room",
            ("apply", "channels", "recent"),
            "Control Room",
            "One page for service state, linked channels, recent chat and the actions you actually use mid-stream.",
            ["Wayland layer-shell", "Apply live", "MIT"],
            "No browser source. No screen capture. Just the control room.",
            [
                (
                    "01",
                    "Apply live",
                    "Tune overlays, channels and styles, then commit live.",
                    "apply",
                    "top",
                ),
                (
                    "02",
                    "3 platforms, 1 broker",
                    "YouTube Live, Twitch and Kick in one chat feed.",
                    "channels",
                    "side",
                ),
                (
                    "03",
                    "Recent chat",
                    "Service state and live messages at a glance.",
                    "recent",
                    "side",
                ),
            ],
        ),
        make_annotated(
            "studio-surfaces-annotated",
            2,
            "surfaces",
            ("processes", "placement", "broker"),
            "Surfaces",
            "Start or stop each overlay process, place it anywhere on screen, and keep the shared broker under control.",
            ["Click-through", "Hidden = Live", "OBS source"],
            "Independent layers with one shared source of truth.",
            [
                (
                    "01",
                    "Independent layers",
                    "Chat, alerts, stats and widgets as separate layers.",
                    "processes",
                    "side",
                ),
                (
                    "02",
                    "Place & hide",
                    "Click-through placement; hidden overlays feed OBS.",
                    "placement",
                    "side",
                ),
                (
                    "03",
                    "Shared broker",
                    "One local process fans out to every surface.",
                    "broker",
                    "side",
                ),
            ],
        ),
        make_annotated(
            "studio-widgets-annotated",
            3,
            "widgets",
            ("add", "opacity", "controls"),
            "Widgets",
            "Counters, stopwatches, goals and tickers are native layers with their own positions, controls and style.",
            ["Native layers", "Opacity to 0%", "Live controls"],
            "Every widget is a native layer, not a browser box.",
            [
                (
                    "01",
                    "Any widget",
                    "Counter, clock, goal or ticker in a click.",
                    "add",
                    "side",
                ),
                (
                    "02",
                    "Opacity to 0%",
                    "Per-widget background from solid to invisible.",
                    "opacity",
                    "side",
                ),
                (
                    "03",
                    "Live controls",
                    "+1, -1, reset, edit and remove in Studio.",
                    "controls",
                    "side",
                ),
            ],
        ),
    ]
    for a in annotated:
        build_and_record(a, SCREEN_OUT, "", meta_by_name[a[0]])

    write_gallery(gallery_assets)
    print(f"wrote {len(gallery_assets)} exported assets + index.html")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
