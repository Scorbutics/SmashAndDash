#!/usr/bin/env bash
# The character sheets of the chromis in the look of the game (Sprites/Charsets/<id>.png) : the 3D scenes
# tools/render3d/scenes/monsters/<id>.js rendered (tools/render3d/render.mjs, the Okami brush), the colour key around
# them (and the pictures of their page in the Carnet : Menu/carnet, carnet_images.py), their feet on the row 64 of the frames (the standing frame of each direction ; the walk moved with it). The hero : scenes/hero.js (0.png) and hero_surf.js (1000.png).
# The people (pnj1 to pnj7, the peddlers pnj1010 to 1013) : scenes/people.js ; the balls on the ground (pnj11, pnj900) : scenes/items.js.
# Needs npm install --prefix tools/render3d.
#   tools/assets/charsets3d.sh [id ...]   (default : every scene of monsters/, the people, the balls ; "hero" : the hero
#   and its surfing sheet)
set -euo pipefail
cd "$(dirname "$0")/../.."
ids=("$@")
if [ ${#ids[@]} -eq 0 ]; then
	ids=($( (ls tools/render3d/scenes/monsters tools/render3d/scenes/chromis 2>/dev/null) | sed -n 's/^\([0-9]*\)\.js$/\1/p' | sort -n) pnj{1..7} pnj{1010..1013} pnj11 pnj900)
fi
work=build/charsets3d
for id in "${ids[@]}"; do
	if [ "$id" = hero ]; then
		set -- "hero 0 no" "hero_surf 1000 no"
	else
		case "$id" in
		pnj11) set -- "items $id no ball=plain" ;;
		pnj900) set -- "items $id no ball=item" ;;
		pnj*) set -- "people $id no who=${id#pnj}" ;;
		# (The chromis of the base : scenes/chromis ; the species of a pack : scenes/monsters)
		*) if [ -f "tools/render3d/scenes/chromis/$id.js" ]; then set -- "chromis/$id $id yes"; else set -- "monsters/$id $id yes"; fi ;;
		esac
	fi
	for entry in "$@"; do
		read -r scene out align option <<<"$entry"
		rm -rf "$work/$out"
		node tools/render3d/render.mjs "$scene" --out "$work/$out" ${option:+--option "$option"} >/dev/null
		# (A ball : its one frame, repeated in the whole sheet)
		picture=sheet
		if [ "$scene" = items ]; then picture=frame; fi
		python3 - "$work/$out/$picture.png" "Sprites/Charsets/$out.png" "$align" <<'PY'
import sys
sys.path.insert(0, "tools/assets")
from PIL import Image
sheet = Image.open(sys.argv[1]).convert("RGBA")
if sheet.size == (72, 72):
    frame, sheet = sheet, Image.new("RGBA", (432, 576))
    for y in range(0, 576, 72):
        for x in range(0, 432, 72):
            sheet.paste(frame, (x, y))
pixels = sheet.load()
# No pixel half transparent : the colour key where nothing is drawn (the frames of the sheet not rendered too)
for y in range(sheet.height):
    for x in range(sheet.width):
        if pixels[x, y][3] < 128:
            pixels[x, y] = (190, 151, 255, 255)
        elif pixels[x, y][:3] == (190, 151, 255):
            # (A drawn pixel of the colour of the key would be a hole : the purple of a rat's fur)
            pixels[x, y] = (188, 151, 255, 255)
        else:
            pixels[x, y] = pixels[x, y][:3] + (255,)
# The feet on the row 64 (align_feet.py), the frames of the walk of a row moved together (by the standing frame, the column
# 1) : the hops and the bobs of the walk stay ; never above the top of the frame
if sys.argv[3] == "yes":
    key = (190, 151, 255, 255)
    aligned = Image.new("RGBA", sheet.size, key)
    for row in range(8):
        drawn = []
        for column in range(3):
            frame = sheet.crop((column * 72, row * 72, column * 72 + 72, row * 72 + 72))
            f = frame.load()
            ys = [y for y in range(72) for x in range(72) if f[x, y] != key]
            drawn.append((frame, ys))
        if not drawn[1][1]:
            continue
        shift = 64 - max(drawn[1][1])
        top = min(min(ys) for _, ys in drawn if ys)
        shift = max(shift, -top)
        for column, (frame, ys) in enumerate(drawn):
            moved = Image.new("RGBA", (72, 72), key)
            moved.paste(frame, (0, shift))
            aligned.paste(moved, (column * 72, row * 72))
    sheet = aligned
sheet.save(sys.argv[2])
PY
		# The pictures of its page in the Carnet (painted, sketched), from its big view
		if [ "$align" = yes ]; then
			python3 tools/assets/carnet_images.py "$(ls "$work/$out/"*_big.png | head -1)" "$out"
		fi
		echo "Sprites/Charsets/$out.png"
	done
done
