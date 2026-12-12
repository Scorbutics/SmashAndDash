#!/usr/bin/env bash
# The inside of the dungeons (tools/render3d/scenes/dungeon_tree.js) : the chipset of each kind (Resources/Dungeon/<kind>.png, .col, .mask,
# .prop : a cell for each dungeon::Tile), what stands in their rooms (Sprites/Charsets/pnj910 to 920.png...) and their outside (Menu/landmarks).
# The base's kinds (atelier, fleche, hantee) ; a pack's : its scenes packs/<pack>/tools/render3d/scenes/dungeon_<kind>.js (its tiles, its own
# characters : its envoy, its boat) and landmark_<kind>.js (its masterpiece, the door of its small dungeons), rendered into the pack
#   tools/assets/dungeon3d.sh --kind <pack> <kind>   that kind of a pack alone (its scene dungeon_<kind>.js : its tiles), nothing else again
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/dungeon3d
if [ "${1:-}" = "--kind" ]; then
	pack="${2%/}"; kind="$3"
	[ -f "$pack/tools/render3d/scenes/dungeon_$kind.js" ] || { echo "dungeon3d.sh : no $pack/tools/render3d/scenes/dungeon_$kind.js" >&2; exit 1; }
	rm -rf "$work/$kind"
	mkdir -p "$pack/Resources/Dungeon/$kind/Scripts"
	touch "$pack/Resources/Dungeon/$kind/scripts.txt" "$pack/Resources/Dungeon/$kind/Scripts/.keep"
	node tools/render3d/render.mjs "../pack/$(basename "$pack")/scenes/dungeon_$kind" --option theme=$kind --out "$work/$kind" >/dev/null
	DUNGEON_ONLY=1 exec python3 - "$work" "$kind=$pack" < <(sed -n '/^python3 - "\$work"/,/^PY$/p' "$0" | sed '1d;$d')
fi
rm -rf "$work"
kinds=()
for kind in atelier fleche hantee; do
	mkdir -p "Resources/Dungeon/$kind/Scripts"
	touch "Resources/Dungeon/$kind/scripts.txt" "Resources/Dungeon/$kind/Scripts/.keep"
	kinds+=("$kind=.")
done
node tools/render3d/render.mjs dungeon_tree --out "$work" >/dev/null
node tools/render3d/render.mjs landmarks --out "$work" >/dev/null
cp "$work/landmark_atelier.png" "Menu/landmarks/atelier.png"
# (The tower : tools/assets/tower3d.sh ; the haunted cave of the Etude, World/Dungeon/Cave : no landmark)
for kind in atelier fleche hantee; do
	node tools/render3d/render.mjs dungeon_tree --option theme=$kind --out "$work/$kind" >/dev/null
done
# The kinds of the packs (the scenes of a pack are served at /pack/<pack>/ by render.mjs)
for scene in packs/*/tools/render3d/scenes/dungeon_*.js; do
	[ -f "$scene" ] || continue
	pack=${scene%%/tools/*}; kind=$(basename "$scene" .js); kind=${kind#dungeon_}
	mkdir -p "$pack/Resources/Dungeon/$kind/Scripts" "$pack/Sprites/Charsets"
	touch "$pack/Resources/Dungeon/$kind/scripts.txt" "$pack/Resources/Dungeon/$kind/Scripts/.keep"
	node tools/render3d/render.mjs "../pack/$(basename "$pack")/scenes/dungeon_$kind" --option theme=$kind --out "$work/$kind" >/dev/null
	kinds+=("$kind=$pack")
done
# A pack's own characters, no kind of its own (its envoy : scenes/characters.js, a theme of the base's dungeon scene) : into its Sprites/Charsets
for scene in packs/*/tools/render3d/scenes/characters.js; do
	[ -f "$scene" ] || continue
	pack=${scene%%/tools/*}
	mkdir -p "$pack/Sprites/Charsets"
	node tools/render3d/render.mjs "../pack/$(basename "$pack")/scenes/characters" --option theme=characters --out "$work/characters_$(basename "$pack")" >/dev/null
	kinds+=("characters_$(basename "$pack")=$pack")
done
for scene in packs/*/tools/render3d/scenes/landmark_*.js; do
	[ -f "$scene" ] || continue
	pack=${scene%%/tools/*}; kind=$(basename "$scene" .js); kind=${kind#landmark_}
	mkdir -p "$pack/Menu/landmarks"
	node tools/render3d/render.mjs "../pack/$(basename "$pack")/scenes/landmark_$kind" --out "$work/landmarks/$kind" >/dev/null
	cp "$work/landmarks/$kind/landmark_$kind.png" "$pack/Menu/landmarks/$kind.png"
	cp "$work/landmarks/$kind/petit_$kind.png" "$pack/Menu/landmarks/${kind}_petit.png"
done
python3 - "$work" "${kinds[@]}" <<'PY'
import configparser
import glob
import os
import re
import sys
from PIL import Image
work, KEY, COLUMNS, ROWS = sys.argv[1], (190, 151, 255), 30, 16
# (Each kind and where its pictures go : "." the base, else its pack)
HOME = dict(a.split("=", 1) for a in sys.argv[2:])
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
for kind, home in HOME.items():
    if kind.startswith("characters_"):
        continue
    chip = Image.new("RGB", (COLUMNS * 48, ROWS * 48), KEY)
    col = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
    mask = Image.new("RGB", (COLUMNS * 4, ROWS * 4), (0, 0, 0))
    prop = Image.new("RGB", (COLUMNS, ROWS), (0, 0, 0))
    # (From the column 6 : the first ones are the water of every chipset, Floors.h FirstColumn)
    own = [(f"t{k}", k >= 5, 0) for k in range(10)] + [("void", 1, 0), ("clear", 0, 0)] if kind == "fleche" else []
    for k, (name, solid, stands) in enumerate(TILES + own):
        # (Rows of 24)
        row, i = k // 24, 6 + k % 24
        picture = Image.new('RGB', (48, 48), KEY) if name in ('void', 'clear') else flat(Image.open(f"{work}/{kind}/tile_{name}.png"))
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
        image.save(f"{home}/Resources/Dungeon/{kind}.png{suffix}", "PNG")
# (One kind alone, --kind : its chipset only)
if os.environ.get("DUNGEON_ONLY"):
    sys.exit(0)
# (921 : nothing drawn, the trunk of the tree outside and its hollow, which block : the tree is a landmark, drawn over)
# (931 to 933 : the envoys of the packs, drawn in their theme)
def still(frame, out):
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        for column in range(6):
            sheet.paste(frame, (column * 72, row * 72))
    sheet.save(out)
for n in [n for n in range(910, 981) if n != 957 and os.path.exists(f"{work}/pnj{n}.png") or n == 921] + list(range(989, 998)) + list(range(1014, 1042)) + list(range(1043, 1053)) + [1054, 1055, 1056]:
    still(flat(Image.open(f"{work}/pnj{n}.png")) if n != 921 else Image.new("RGB", (72, 72), KEY), f"Sprites/Charsets/pnj{n}.png")
# The characters of a pack's theme : into its Sprites/Charsets ; its boat (boat0, boat1 : the sprite of its faction's boat_sprite)
BOATS = {}
for kind, home in HOME.items():
    if home == ".":
        continue
    for path in sorted(glob.glob(f"{work}/{kind}/pnj*.png")):
        still(flat(Image.open(path)), f"{home}/Sprites/Charsets/{os.path.basename(path)}")
    if os.path.exists(f"{work}/{kind}/boat0.png"):
        for ini in glob.glob(f"{home}/Data/World/factions/*.ini"):
            found = re.search(r"^boat_sprite=(\d+)", open(ini, encoding="utf-8").read(), re.M)
            if found:
                BOATS[f"{home}/Sprites/Charsets/{found.group(1)}.png"] = f"{work}/{kind}"
Image.open(f"{work}/trapink.png").convert("RGBA").save("Menu/ink.png")
# A round boat, around the hero as it is (0.png)
hero = Image.open("Sprites/Charsets/0.png").convert("RGB")
for out, folder in BOATS.items():
    back, front = (Image.open(f"{folder}/boat{k}.png").convert("RGBA") for k in range(2))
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
    sheet.save(out)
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
# The plates of the crates (1074)
sheet = Image.new("RGB", (432, 576), KEY)
for row in range(8):
    for column in range(6):
        sheet.paste(flat(Image.open(f"{work}/slab2.png")), (column * 72, row * 72))
sheet.save("Sprites/Charsets/pnj1074.png")
PY
