#!/usr/bin/env bash
# The pictures of the exploration abilities (tools/render3d/scenes/abilities.js) : the bramble bush (Sprites/Charsets/pnj1062.png, Levels/bramble.miniska),
# the cracked boulder and its hollow open (pnj1063, pnj1064, Levels/boulder.miniska), a fossil in a cliff (pnj1065, Levels/fossil.miniska), the cairn of a peak (pnj1066, Levels/peak.miniska),
# an updraft, a dark burrow, a standing stone (pnj1067 to 1069 : Levels/glide, burrow, spirit), an ice wall and a chain into a basin (pnj1070, 1071 :
# the abilities in the masterpieces, Levels/abilities.miniska), the old outpost and the painter's camp (Menu/landmarks/poste.png,
# campement.png)
# and the door of the small dungeons of the base (Menu/landmarks/atelier_petit.png, Graphic/GUI/Landmarks)
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/abilities3d
rm -rf "$work"; mkdir -p "$work"
node tools/render3d/render.mjs abilities --out "$work" >/dev/null
# (The door of the small dungeons of the base's kind ; a pack's kind : its scene landmark_<kind>.js, tools/assets/dungeon3d.sh)
cp "$work/landmark_atelier.png" "Menu/landmarks/atelier_petit.png"
# (The crevasse of the ice cave of a massif : World/Dungeon/DungeonFiles IceSiteOf)
cp "$work/landmark_glace.png" "Menu/landmarks/glace.png"
# (The neutral structures : the old outpost, the painter's camp ; Levels/outpost.miniska, Levels/camp.miniska)
for kind in poste campement chateau mine tour champignons epave serre; do cp "$work/landmark_$kind.png" "Menu/landmarks/$kind.png"; done
python3 - "$work" <<'PY'
import sys
from PIL import Image
work, KEY = sys.argv[1], (190, 151, 255)
# (The colour key around it, as tools/assets/dungeon3d.sh packs the characters of the dungeons : 8 rows of 6 frames of 72 px)
for n in (1062, 1063, 1064, 1065, 1066, 1067, 1068, 1069, 1070, 1071, 1072, 1073):
    image = Image.open(f"{work}/pnj{n}.png").convert("RGBA")
    frame = Image.new("RGB", image.size, KEY)
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                frame.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        for column in range(6):
            sheet.paste(frame, (column * 72, row * 72))
    sheet.save(f"Sprites/Charsets/pnj{n}.png")
PY
echo "Sprites/Charsets/pnj1062 to 1073.png, Menu/landmarks/atelier_petit.png"
