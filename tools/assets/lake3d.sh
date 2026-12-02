#!/usr/bin/env bash
# The chipset of the cave under the frozen lake (Resources/Dungeon/lac.png, .col, .mask, .prop) : the cave of the Marees (grotte.png, its
# cells as they are) and the tiles of the lake (tools/render3d/scenes/lake.js : dungeon::Tile LakeIce .. LakeIceWall, from the cell 46) ;
# the thin ice of the lake above (Resources/Etude/lake_thin_ice.png)
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/lake3d
rm -rf "$work"; mkdir -p "$work" Resources/Dungeon/lac/Scripts
touch Resources/Dungeon/lac/scripts.txt Resources/Dungeon/lac/Scripts/.keep
node tools/render3d/render.mjs lake --out "$work" >/dev/null
python3 - "$work" <<'PY'
import sys
from PIL import Image
work, KEY = sys.argv[1], (190, 151, 255)
# (Floors.h : LakeIce = TowerClear + 1 = 46 ; a cell k at the column 6 + k % 24, the row k // 24)
TILES = [("ice", 46, 0), ("bed", 47, 0), ("lily", 48, 0), ("leaves", 49, 0), ("icewall", 50, 1)]
chip = Image.open("Resources/Dungeon/grotte.png").convert("RGB")
col = Image.open("Resources/Dungeon/grotte.png.col").convert("RGB")
mask = Image.open("Resources/Dungeon/grotte.png.mask").convert("RGB")
prop = Image.open("Resources/Dungeon/grotte.png.prop").convert("RGB")
for name, k, solid in TILES:
    row, i = k // 24, 6 + k % 24
    image = Image.open(f"{work}/{name}.png").convert("RGBA")
    picture = Image.new("RGB", image.size, KEY)
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                picture.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    chip.paste(picture, (i * 48, row * 48))
    col.putpixel((i, row), (0, 0, 0) if solid else (255, 255, 255))
    prop.putpixel((i, row), (0, 0, 0))
    for cy in range(4):
        for cx in range(4):
            mask.putpixel((i * 4 + cx, row * 4 + cy), (255, 255, 255) if solid else (0, 0, 0))
for image, suffix in ((chip, ""), (col, ".col"), (mask, ".mask"), (prop, ".prop")):
    image.save(f"Resources/Dungeon/lac.png{suffix}", "PNG")
# The lake above in winter : a cell of the Etudes (World/WorldStreamer stageLake)
Image.open(f"{work}/thinice.png").convert("RGB").save("Resources/Etude/lake_thin_ice.png")
PY
echo "Resources/Dungeon/lac.png"
