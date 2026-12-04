#!/usr/bin/env bash
# The palette of the trainer (its endurance : Graphic/GUI/PaletteGauge) in the look of the game, into Menu/palette : a board for each count of
# dabs (3 to 15, its sockets), a ball of paint for each colour (tools/render3d/scenes/palette.js) ; the balls in their own colours (the warm light of
# the world greys a blue : a gauge reads by its colours). Needs npm install --prefix tools/render3d.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/palette3d
rm -rf "$work"
node tools/render3d/render.mjs palette --out "$work" >/dev/null
mkdir -p Menu/palette
python3 - "$work" <<'PY'
import sys
from PIL import Image
work = sys.argv[1]
for n in range(3, 16):
    Image.open(f"{work}/board_{n}.png").save(f"Menu/palette/board_{n}.png", optimize=True)
# (Its own colour, through the light and the shadow of the render : the ink and the glint kept)
COLOURS = ["#4c9a2a", "#e6a01e", "#c8321e", "#2c6ad4", "#7d3fc4", "#1fa88f", "#e8701a", "#8cc63c", "#a8324e", "#5ab4e0", "#c8963c", "#e8d84a", "#4a3a8a", "#e898b8", "#3c8a5a"]
for k, hexa in enumerate(COLOURS):
    base = [int(hexa[i:i + 2], 16) for i in (1, 3, 5)]
    ball = Image.open(f"{work}/ball_{k}.png").convert("RGBA")
    pixels = ball.load()
    for y in range(ball.height):
        for x in range(ball.width):
            r, g, b, a = pixels[x, y]
            if a == 0:
                continue
            light = (0.3 * r + 0.59 * g + 0.11 * b) / 255
            if light < 0.24 or light > 0.9:
                continue
            t = min(1.0, (light - 0.24) / 0.5)
            pixels[x, y] = tuple(min(255, round(c * (0.64 + 0.5 * t))) for c in base) + (a,)
    ball.save(f"Menu/palette/ball_{k}.png", optimize=True)
PY
ls -l Menu/palette
