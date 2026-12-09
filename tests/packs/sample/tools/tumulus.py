#!/usr/bin/env python3
"""The sample pack's kind of dungeon, the barrow (Data/Dungeons/tumulus.ini, like=grotte) and its ability, the moss (Data/Dungeons/abilities/
moss.ini) : their pictures made from the base's, recoloured (a pack draws its own ; these show where each goes) :
- Resources/Dungeon/tumulus.png (+ .col, .mask, .prop, its folder of tile scripts) : the grotte's tileset in the stones and the heather of the heath ;
- Menu/landmarks/tumulus.png : its entrance outdoors, the grotte's in the same colours ;
- Menu/landmarks/tumulus_petit.png : its small dungeons, the grotte's ;
- Sprites/Charsets/pnj1300.png : the moss curtain on its doors, the base's brambles (pnj1062) in moss greens ;
and its tower, the watchtower (Data/Dungeons/vigie.ini, like=fleche) : Resources/Dungeon/vigie.png (the fleche's tileset in the greys and blues of
the winds), Menu/landmarks/vigie.png and vigie_ground.png (the fleche's, so).
The colour key (190 151 255) and the transparent pixels kept. python3 tests/packs/sample/tools/tumulus.py"""
import colorsys
import os
import shutil

from PIL import Image

KEY = (190, 151, 255)
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
PACK = os.path.abspath(os.path.join(HERE, ".."))


def recolour(source, target, hue, saturation, light=1.0):
    """Each pixel turned to the hue "hue" (0 .. 1), its saturation times "saturation", its value times "light" ; the key and the transparent kept."""
    image = Image.open(source)
    mode = image.mode
    image = image.convert("RGBA")
    pixels = image.load()
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = pixels[x, y]
            if a == 0 or (r, g, b) == KEY:
                continue
            h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            r, g, b = colorsys.hsv_to_rgb(hue, min(1.0, s * saturation), min(1.0, v * light))
            pixels[x, y] = (round(r * 255), round(g * 255), round(b * 255), a)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    (image if mode == "RGBA" else image.convert(mode if mode != "P" else "RGB")).save(target)


def main():
    dungeon = f"{PACK}/Resources/Dungeon"
    recolour(f"{ROOT}/Resources/Dungeon/grotte.png", f"{dungeon}/tumulus.png", 0.78, 0.45, 0.95)
    for extension in (".col", ".mask", ".prop"):
        shutil.copyfile(f"{ROOT}/Resources/Dungeon/grotte.png{extension}", f"{dungeon}/tumulus.png{extension}")
    shutil.copytree(f"{ROOT}/Resources/Dungeon/grotte", f"{dungeon}/tumulus", dirs_exist_ok=True)
    recolour(f"{ROOT}/Menu/landmarks/grotte.png", f"{PACK}/Menu/landmarks/tumulus.png", 0.78, 0.45, 0.95)
    recolour(f"{ROOT}/Menu/landmarks/grotte_petit.png", f"{PACK}/Menu/landmarks/tumulus_petit.png", 0.78, 0.45, 0.95)
    recolour(f"{ROOT}/Resources/Dungeon/fleche.png", f"{dungeon}/vigie.png", 0.58, 0.35, 1.0)
    for extension in (".col", ".mask", ".prop"):
        shutil.copyfile(f"{ROOT}/Resources/Dungeon/fleche.png{extension}", f"{dungeon}/vigie.png{extension}")
    shutil.copytree(f"{ROOT}/Resources/Dungeon/fleche", f"{dungeon}/vigie", dirs_exist_ok=True)
    for name in ("", "_ground"):
        recolour(f"{ROOT}/Menu/landmarks/fleche{name}.png", f"{PACK}/Menu/landmarks/vigie{name}.png", 0.58, 0.35, 1.0)
    recolour(f"{ROOT}/Sprites/Charsets/pnj1062.png", f"{PACK}/Sprites/Charsets/pnj1300.png", 0.27, 1.1, 0.85)


if __name__ == "__main__":
    main()
