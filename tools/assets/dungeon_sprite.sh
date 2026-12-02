#!/usr/bin/env bash
# Some of the characters of the dungeons again (tools/render3d/scenes/dungeon_tree.js : Sprites/Charsets/pnj<n>.png), as
# tools/assets/dungeon3d.sh packs them, without making the rest again. Usage : dungeon_sprite.sh <n>...
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/dungeon_sprite
rm -rf "$work"; mkdir -p "$work"
node tools/render3d/render.mjs dungeon_tree --out "$work" >/dev/null
python3 - "$work" "$@" <<'PY'
import sys
from PIL import Image
work, KEY = sys.argv[1], (190, 151, 255)
def flat(image):
    image = image.convert("RGBA")
    out = Image.new("RGB", image.size, KEY)
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                out.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    return out
for n in sys.argv[2:]:
    frame = flat(Image.open(f"{work}/pnj{n}.png"))
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        for column in range(6):
            sheet.paste(frame, (column * 72, row * 72))
    sheet.save(f"Sprites/Charsets/pnj{n}.png")
    print(f"Sprites/Charsets/pnj{n}.png")
PY
