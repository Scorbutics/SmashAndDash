#!/usr/bin/env bash
# The tileset of the cave under the frozen lake (Resources/Dungeon/lac.png, .col, .mask, .prop), its own as the tower's : every cell of
# dungeon::Tile drawn by tools/render3d/scenes/lake.js (the tiles of every dungeon in its stone, what the season makes of its water, its
# floors and wall faces a season : LakeFloor, LakeFace) ; the thin ice of the lake above, the mouth on its islet (Resources/Etude/lake_*.png)
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/lake3d
rm -rf "$work"; mkdir -p "$work" Resources/Dungeon/lac/Scripts
touch Resources/Dungeon/lac/scripts.txt Resources/Dungeon/lac/Scripts/.keep
node tools/render3d/render.mjs lake --out "$work" >/dev/null
python3 - "$work" <<'PY'
import sys
from PIL import Image
work, KEY, COLUMNS, ROWS = sys.argv[1], (190, 151, 255), 30, 16
# (Floors.h : the order of dungeon::Tile ; name, it blocks, it stands on its block (an object : its mask where it is drawn) ; None : no cell)
TILES = [("floor", 0, 0), ("knot", 0, 0), ("walltop", 1, 0), ("wallface", 1, 0), ("log", 1, 1), ("up", 0, 0), ("down", 0, 0), ("mat", 0, 0),
         ("spring", 1, 1), ("mushroom", 1, 1)] + [(f"edge{k}", 1, 0) for k in range(8)] + [(f"water{k}", 1, 0) for k in range(16)] \
        + [None] * 12 + [("ice", 0, 0), ("bed", 0, 0), ("lily", 0, 0), ("leaves", 0, 0), ("icewall", 1, 0)] \
        + [(f"sfloor{s}_{v}", 0, 0) for s in range(4) for v in range(4)] + [(f"sface{s}", 1, 0) for s in range(4)]
def flat(image):
    image = image.convert("RGBA")
    out = Image.new("RGB", image.size, KEY)
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                out.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    return out
chip = Image.new("RGB", (COLUMNS * 48, ROWS * 48), KEY)
col = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
mask = Image.new("RGB", (COLUMNS * 4, ROWS * 4), (0, 0, 0))
prop = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
for k, tile in enumerate(TILES):
    if tile is None:
        continue
    name, solid, stands = tile
    row, i = k // 24, 6 + k % 24
    picture = flat(Image.open(f"{work}/{name}.png"))
    chip.paste(picture, (i * 48, row * 48))
    col.putpixel((i, row), (0, 0, 0) if solid else (255, 255, 255))
    prop.putpixel((i, row), (0, 1 if stands else 0, 0))
    if solid:
        for cy in range(4):
            for cx in range(4):
                cell = picture.crop((cx * 12, cy * 12, cx * 12 + 12, cy * 12 + 12))
                drawn = sum(1 for y in range(12) for x in range(12) if cell.getpixel((x, y)) != KEY)
                if not stands or drawn > 48:
                    mask.putpixel((i * 4 + cx, row * 4 + cy), (255, 255, 255))
for image, suffix in ((chip, ""), (col, ".col"), (mask, ".mask"), (prop, ".prop")):
    image.save(f"Resources/Dungeon/lac.png{suffix}", "PNG")
# The lake above in winter : a cell of the Etudes (World/WorldStreamer stageLake)
Image.open(f"{work}/thinice.png").convert("RGB").save("Resources/Etude/lake_thin_ice.png")
Image.open(f"{work}/mouth.png").save("Resources/Etude/lake_mouth.png")
# A sheet to look at : every cell, 2 x
sheet = chip.crop((6 * 48, 0, 30 * 48, 4 * 48)).resize((24 * 96, 4 * 96), Image.NEAREST)
sheet.save(f"{work}/sheet.png")
PY
echo "Resources/Dungeon/lac.png ($work/sheet.png)"
