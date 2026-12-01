#!/usr/bin/env bash
# The light of the floors of the tower (Menu/tower_glow.png : tower_floor.js), its foot outside (Menu/landmarks/fleche.png, its plaza fleche_ground.png :
# tower_gate.js), the crown of the tower of the storms (tools/render3d/scenes/tower_roof.js) : Menu/roof_back.png (its shaft fades into the mist), Menu/roof_front.png
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/tower3d
mkdir -p "$work"
for scene in tower_roof tower_floor tower_gate; do node tools/render3d/render.mjs $scene --out "$work" >/dev/null; done
python3 - "$work" <<'PY'
import sys
from PIL import Image
back = Image.open(f"{sys.argv[1]}/roof_back.png").convert("RGBA")
p = back.load()
H = back.height
for y in range(H):
    # From the parapet down : the mist (its colour, then nothing)
    k = max(0.0, min(1.0, (y - 640) / (H - 700)))
    for x in range(back.width):
        r, g, b, a = p[x, y]
        if a and k:
            m = min(1.0, k * 1.1)
            p[x, y] = (int(r + (150 - r) * m * 0.8), int(g + (162 - g) * m * 0.8), int(b + (190 - b) * m * 0.8), int(a * (1 - k ** 1.6)))
back.save("Menu/roof_back.png")
from PIL import ImageFilter
glow = Image.open(f"{sys.argv[1]}/floor_glow.png").convert("RGBA")
halo = glow.filter(ImageFilter.GaussianBlur(7))
halo.putalpha(halo.getchannel("A").point(lambda a: min(255, int(a * 1.5))))
halo.alpha_composite(glow)
halo.save("Menu/tower_glow.png")
Image.open(f"{sys.argv[1]}/gate_tower.png").save("Menu/landmarks/fleche.png")
Image.open(f"{sys.argv[1]}/gate_ground.png").save("Menu/landmarks/fleche_ground.png")
Image.open(f"{sys.argv[1]}/roof_front.png").convert("RGBA").save("Menu/roof_front.png")
PY
