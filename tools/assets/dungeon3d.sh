#!/usr/bin/env bash
# The inside of the giant tree (tools/render3d/scenes/dungeon_tree.js) : its chipset (Resources/Dungeon/arbre.png, .col, .mask,
# .prop : a cell for each dungeon::Tile) and what stands in its rooms (Sprites/Charsets/pnj910 to 920.png)
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/dungeon3d
rm -rf "$work"; mkdir -p Resources/Dungeon/arbre/Scripts
node tools/render3d/render.mjs dungeon_tree --out "$work" >/dev/null
touch Resources/Dungeon/arbre/scripts.txt Resources/Dungeon/arbre/Scripts/.keep
node tools/render3d/render.mjs landmark_tree --out "$work" >/dev/null
mkdir -p Menu/landmarks && cp "$work/landmark_tree.png" Menu/landmarks/arbre.png
node tools/render3d/render.mjs landmarks --out "$work" >/dev/null
for kind in forge grotte atelier fleche; do
	# (The tower : tools/assets/tower3d.sh)
	if [ "$kind" != fleche ]; then cp "$work/landmark_$kind.png" "Menu/landmarks/$kind.png"; fi
	node tools/render3d/render.mjs dungeon_tree --option theme=$kind --out "$work/$kind" >/dev/null
	mkdir -p "Resources/Dungeon/$kind/Scripts"; touch "Resources/Dungeon/$kind/scripts.txt" "Resources/Dungeon/$kind/Scripts/.keep"
done
python3 - "$work" <<'PY'
import sys
from PIL import Image
work, KEY, COLUMNS, ROWS = sys.argv[1], (190, 151, 255), 30, 16
TILES = [("floor", 0, 0), ("knot", 0, 0), ("walltop", 1, 0), ("wallface", 1, 0), ("log", 1, 1), ("up", 0, 0), ("down", 0, 0), ("mat", 0, 0), ("spring", 1, 1), ("mushroom", 1, 1)] + [(f"edge{k}", 1, 0) for k in range(8)] + [(f"water{k}", 1, 0) for k in range(16)]
def flat(image):
    image = image.convert("RGBA")
    out = Image.new("RGB", image.size, KEY)
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                out.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    return out
for kind in ("arbre", "forge", "grotte", "atelier", "fleche"):
    chip = Image.new("RGB", (COLUMNS * 48, ROWS * 48), KEY)
    col = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
    mask = Image.new("RGB", (COLUMNS * 4, ROWS * 4), (0, 0, 0))
    prop = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
    # (From the column 6 : the first ones are the water of every chipset, Floors.h FirstColumn)
    own = [(f"t{k}", k >= 5, 0) for k in range(10)] + [("void", 1, 0), ("clear", 0, 0)] if kind == "fleche" else []
    for k, (name, solid, stands) in enumerate(TILES + own):
        # (Rows of 24)
        row, i = k // 24, 6 + k % 24
        picture = Image.new('RGB', (48, 48), KEY) if name in ('void', 'clear') else flat(Image.open(f"{work}/{'' if kind == 'arbre' else kind + '/'}tile_{name}.png"))
        chip.paste(picture, (i * 48, row * 48))
        col.putpixel((i, row), (0, 0, 0) if solid else (255, 255, 255))
        prop.putpixel((i, row), (0, 1 if stands else 0, 0))   # an object that stands on its block (tiles.py tile_base 0), else flat
        if solid:
            for cy in range(4):
                for cx in range(4):
                    # A wall : its whole block ; an object : where it is drawn
                    cell = picture.crop((cx * 12, cy * 12, cx * 12 + 12, cy * 12 + 12))
                    drawn = sum(1 for y in range(12) for x in range(12) if cell.getpixel((x, y)) != KEY)
                    # (A log : it closes its block, what is beside it closes the way with it : nobody slips between them)
                    if not stands or drawn > 48 or (name == 'log' and not (cy == 0 and cx in (0, 3))):
                        mask.putpixel((i * 4 + cx, row * 4 + cy), (255, 255, 255))
    for image, suffix in ((chip, ""), (col, ".col"), (mask, ".mask"), (prop, ".prop")):
        image.save(f"Resources/Dungeon/{kind}.png{suffix}", "PNG")
# (921 : nothing drawn, the trunk of the tree outside and its hollow, which block : the tree is a landmark, drawn over)
for n in [n for n in range(910, 981) if n != 957] + list(range(989, 998)) + list(range(1014, 1042)) + list(range(1043, 1053)) + [1054, 1055, 1056]:
    frame = flat(Image.open(f"{work}/pnj{n}.png")) if n != 921 else Image.new("RGB", (72, 72), KEY)
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        for column in range(6):
            sheet.paste(frame, (column * 72, row * 72))
    sheet.save(f"Sprites/Charsets/pnj{n}.png")
Image.open(f"{work}/trapink.png").convert("RGBA").save("Menu/ink.png")
# The round boat of the Marees, around the hero as it is (0.png) : 1001
hero = Image.open("Sprites/Charsets/0.png").convert("RGB")
back, front = (Image.open(f"{work}/boat{k}.png").convert("RGBA") for k in range(2))
sheet = Image.new("RGB", (432, 576), KEY)
for row in range(8):
    for column in range(6):
        # (It bobs)
        dy = (0, 1, 0, -1, 0, 1)[column]
        frame = Image.new("RGBA", (72, 72), (0, 0, 0, 0))
        frame.alpha_composite(back)
        who = hero.crop((0, row * 72, 72, row * 72 + 72)).convert("RGBA")
        who.putdata([(0, 0, 0, 0) if p[:3] == KEY else p for p in who.getdata()])
        # (Standing in it : its feet are hidden)
        frame.alpha_composite(who.crop((0, 6, 72, 72)), (0, 0))
        frame.alpha_composite(front)
        moved = Image.new("RGBA", (72, 72), (0, 0, 0, 0))
        moved.paste(frame, (0, dy))
        sheet.paste(flat(moved), (column * 72, row * 72))
sheet.save("Sprites/Charsets/1001.png")
# The traps (981 to 984 : their rows are their states ; 985 to 988, gliding : out) : Gameplay/Mobs/System/TrapSystem
for k in range(8):
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        frame = flat(Image.open(f"{work}/trap{k}_{min(row, 2) if k < 4 else 2}.png"))
        for column in range(6):
            sheet.paste(frame, (column * 72, row * 72))
    sheet.save(f"Sprites/Charsets/pnj{981 + k}.png")
# The pits of the tower (1042) : nothing, then seen (its second row)
sheet = Image.new("RGB", (432, 576), KEY)
for column in range(6):
    sheet.paste(flat(Image.open(f"{work}/pit1.png")), (column * 72, 72))
sheet.save("Sprites/Charsets/pnj1042.png")
# The slabs of the charge (1053)
sheet = Image.new("RGB", (432, 576), KEY)
for row in range(8):
    for column in range(6):
        sheet.paste(flat(Image.open(f"{work}/slab1.png")), (column * 72, row * 72))
sheet.save("Sprites/Charsets/pnj1053.png")
PY
