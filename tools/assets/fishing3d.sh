#!/usr/bin/env bash
# The pictures of the fishing (World/Fishing, Graphic/GUI/FishingView) : the 3D scene tools/render3d/scenes/hero_fish.js rendered
# with the brush into
#   Sprites/Charsets/1002.png   the hero holding the rod, 6 poses (World/Fishing.h Pose), the colour key around it
#   Sprites/Fishing/bobber.png  the float
#   Sprites/Fishing/tips.txt    where the tip of the rod is drawn in each frame (the line starts there) : "row column x y",
#                               in pixels of the frame of 72
# Needs npm install --prefix tools/render3d. About 15 s.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/fishing3d
rm -rf "$work"
node tools/render3d/render.mjs hero_fish --out "$work/sheet" --option brush=1 >/dev/null
node tools/render3d/render.mjs hero_fish --out "$work/tips" --option tip=1 >/dev/null
mkdir -p Sprites/Fishing
python3 - "$work" <<'PY'
import sys
from PIL import Image
work = sys.argv[1]
KEY = (190, 151, 255, 255)
sheet = Image.open(f"{work}/sheet/sheet.png").convert("RGBA")
pixels = sheet.load()
# No pixel half transparent : the colour key where nothing is drawn (as tools/assets/charsets3d.sh)
for y in range(sheet.height):
    for x in range(sheet.width):
        if pixels[x, y][3] < 128:
            pixels[x, y] = KEY
        elif pixels[x, y][:3] == KEY[:3]:
            pixels[x, y] = (188, 151, 255, 255)
        else:
            pixels[x, y] = pixels[x, y][:3] + (255,)
sheet.save("Sprites/Charsets/1002.png")
Image.open(f"{work}/sheet/bobber.png").convert("RGBA").save("Sprites/Fishing/bobber.png")
# The tip : the middle of the marker in each frame (the only thing drawn in that pass ; frames of 144, the one of 72 in their middle)
lines = ["# The tip of the rod in each frame of Sprites/Charsets/1002.png (tools/assets/fishing3d.sh) : row column x y (pixels of the frame)"]
for row in range(8):
    for column in range(6):
        xs, ys = [], []
        t = Image.open(f"{work}/tips/{row}_{column}.png").convert("RGBA").load()
        for y in range(144):
            for x in range(144):
                if t[x, y][3] >= 128:
                    xs.append(x - 36)
                    ys.append(y - 36)
        if not xs:
            raise SystemExit(f"no tip in the frame {row} {column}")
        lines.append(f"{row} {column} {round(sum(xs) / len(xs))} {round(sum(ys) / len(ys))}")
open("Sprites/Fishing/tips.txt", "w").write("\n".join(lines) + "\n")
PY
echo "Sprites/Charsets/1002.png Sprites/Fishing/bobber.png Sprites/Fishing/tips.txt"
