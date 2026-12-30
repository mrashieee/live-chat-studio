#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
TMP="/tmp/opencode/live-chat-promo"
FPS=30
DURATION=30

mkdir -p "$TMP"
rm -rf "$TMP/frames-h" "$TMP/frames-v" "$TMP/posters"
mkdir -p "$TMP/frames-h" "$TMP/frames-v" "$TMP/posters"

python3 "$HERE/make_audio.py"

# Render both cuts in parallel (two headless Chromium processes).
node "$HERE/render.mjs" --format horizontal --quality jpeg --fps "$FPS" --duration "$DURATION" --outdir "$TMP/frames-h" > "$TMP/render-h.log" 2>&1 &
PID_H=$!
node "$HERE/render.mjs" --format vertical --quality jpeg --fps "$FPS" --duration "$DURATION" --outdir "$TMP/frames-v" > "$TMP/render-v.log" 2>&1 &
PID_V=$!
wait "$PID_H"
wait "$PID_V"
tail -n 2 "$TMP/render-h.log" "$TMP/render-v.log"

encode() {
  local frames="$1" out="$2" level="$3"
  ffmpeg -y -hide_banner -loglevel error \
    -framerate "$FPS" -i "$frames/frame_%05d.jpg" \
    -i "$HERE/soundtrack.wav" \
    -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
    -c:v libx264 -preset slow -crf 17 -profile:v high -level "$level" -r "$FPS" \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:a aac -b:a 192k -ar 48000 -af "loudnorm=I=-15:TP=-1.2:LRA=9" \
    -shortest -movflags +faststart "$out"
}

encode "$TMP/frames-h" "$HERE/live-chat-studio-promo-16x9.mp4" "4.1"
encode "$TMP/frames-v" "$HERE/live-chat-studio-promo-9x16.mp4" "4.2"

node "$HERE/render.mjs" --format horizontal --stills 1.70 --outdir "$TMP/posters"
node "$HERE/render.mjs" --format vertical --stills 6.50 --outdir "$TMP/posters"
cp "$TMP/posters/still-horizontal-1_70.png" "$HERE/poster-16x9.png"
cp "$TMP/posters/still-vertical-6_50.png" "$HERE/poster-9x16.png"

python3 - "$TMP" "$HERE" <<'PY'
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
tmp = Path(sys.argv[1]); here = Path(sys.argv[2])
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
try:
    label_font = ImageFont.truetype(font_path, 18)
except Exception:
    label_font = ImageFont.load_default()

def sheet(format_name, frames_dir, times, out_name, cols, thumb_w):
    rows = (len(times) + cols - 1) // cols
    probe = Image.open(frames_dir / "frame_00000.jpg")
    aspect = probe.height / probe.width
    thumb_h = int(round(thumb_w * aspect))
    gap = 18
    label_h = 26
    cell_w = thumb_w
    cell_h = thumb_h + label_h
    canvas = Image.new("RGB", (cols * cell_w + (cols + 1) * gap, rows * cell_h + (rows + 1) * gap + 58), (12, 16, 23))
    d = ImageDraw.Draw(canvas)
    d.text((gap + 4, 18), "LIVE CHAT STUDIO  /  PROMO " + ("16:9" if format_name == "horizontal" else "9:16") + "  /  30s @ 30fps", fill=(157, 198, 247), font=label_font)
    for i, t in enumerate(times):
        f = int(round(t * 30))
        p = frames_dir / f"frame_{f:05d}.jpg"
        if not p.exists():
            continue
        im = Image.open(p).convert("RGB").resize((thumb_w, thumb_h), Image.LANCZOS)
        x = gap + (i % cols) * (cell_w + gap)
        y = 58 + gap + (i // cols) * (cell_h + gap)
        canvas.paste(im, (x, y))
        d.text((x + 2, y + thumb_h + 4), f"{t:04.1f}s", fill=(143, 160, 181), font=label_font)
    canvas.save(here / out_name, optimize=True)
    print("wrote", out_name, canvas.size)

sheet("horizontal", tmp / "frames-h",
      [1.6, 3.2, 4.3, 6.4, 8.9, 11.4, 13.3, 15.2, 16.3, 19.0, 20.6, 21.6, 24.2, 25.6, 27.4, 29.2],
      "contact-sheet.png", 4, 640)
sheet("vertical", tmp / "frames-v",
      [1.6, 4.4, 6.4, 9.6, 11.4, 14.4, 16.3, 18.9, 20.6, 21.6, 24.2, 29.2],
      "contact-sheet-9x16.png", 6, 300)
PY

# Lightweight looping preview (560 px, 6 fps, 64-colour palette, under 5 MB).
ffmpeg -y -hide_banner -loglevel error -i "$HERE/live-chat-studio-promo-16x9.mp4" \
  -vf "fps=6,scale=560:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=64:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=5" \
  -loop 0 "$HERE/preview.gif"

echo "video build complete"
