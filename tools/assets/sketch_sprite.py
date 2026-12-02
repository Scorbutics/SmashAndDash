#!/usr/bin/env python3
"""A sheet of a Pokemon as a sketch (line without colour) : its outline and its inner lines in pencil, nothing painted ; the colour key
around (Sprites/Charsets). The master of the frozen lake asleep under the ice (Levels/lake.miniska : pnj1060, from 144.png).
Usage : sketch_sprite.py <species> <pnj number>"""
import sys

from PIL import Image, ImageFilter

KEY = (190, 151, 255)
INK = (58, 66, 84)


def sketch(source, out):
    image = Image.open(source).convert("RGB")
    w, h = image.size
    px = image.load()
    inside = [[px[x, y] != KEY for x in range(w)] for y in range(h)]
    grey = image.convert("L").filter(ImageFilter.FIND_EDGES).load()
    result = Image.new("RGB", (w, h), KEY)
    rp = result.load()
    for y in range(h):
        for x in range(w):
            if not inside[y][x]:
                continue
            edge = any(not (0 <= x + dx < w and 0 <= y + dy < h) or not inside[y + dy][x + dx] for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            # (Its outline ; inside, the strong changes of its shading : the lines of its drawing)
            if edge or grey[x, y] > 70:
                rp[x, y] = INK
    result.save(out)


if __name__ == "__main__":
    species, number = sys.argv[1], sys.argv[2]
    sketch(f"Sprites/Charsets/{species}.png", f"Sprites/Charsets/pnj{number}.png")
    print(f"Sprites/Charsets/pnj{number}.png")
