#!/usr/bin/env python3
"""A crack in the paint of the world (Levels/crack.miniska, Sprites/Charsets/pnj1061.png) : a patch of paint gone dry, its cracks, a flake
lifted showing an older painting under it (a deep blue, gold) ; the colour key around, the same frame in every cell of the sheet.
Usage : crack_sprite.py"""
import math
import random

from PIL import Image, ImageDraw

KEY = (190, 151, 255)
CELL = 72


def frame():
    rnd = random.Random(61)
    image = Image.new("RGB", (CELL, CELL), KEY)
    d = ImageDraw.Draw(image)
    # (The block : its 48 px at the bottom of the cell, the feet on the row 64)
    cx, cy = 36, 50
    patch = [(cx + math.cos(a) * (15 + rnd.random() * 4), cy + math.sin(a) * (10 + rnd.random() * 3)) for a in [k * math.pi / 8 for k in range(16)]]
    d.polygon(patch, fill=(214, 196, 150))
    # The older painting under the lifted flake : a storm sky, a gold stroke
    d.polygon([(cx - 6, cy - 6), (cx + 7, cy - 4), (cx + 5, cy + 5), (cx - 5, cy + 4)], fill=(44, 62, 118))
    d.line([(cx - 4, cy + 1), (cx + 4, cy - 2)], fill=(232, 186, 74), width=2)
    # The flake, curled up from it
    d.polygon([(cx + 7, cy - 4), (cx + 12, cy - 11), (cx + 9, cy + 1), (cx + 5, cy + 5)], fill=(236, 222, 184), outline=(90, 74, 52))
    # The cracks
    for k in range(7):
        a = rnd.random() * math.pi * 2
        x, y = cx + math.cos(a) * 6, cy + math.sin(a) * 4
        for _ in range(3):
            a += (rnd.random() - 0.5) * 1.2
            nx, ny = x + math.cos(a) * 4, y + math.sin(a) * 3
            d.line([(x, y), (nx, ny)], fill=(70, 56, 40), width=1)
            x, y = nx, ny
    d.polygon(patch, outline=(120, 100, 70))
    return image


if __name__ == "__main__":
    sheet = Image.new("RGB", (432, 576), KEY)
    f = frame()
    for row in range(576 // CELL):
        for col in range(432 // CELL):
            sheet.paste(f, (col * CELL, row * CELL))
    sheet.save("Sprites/Charsets/pnj1061.png")
    print("Sprites/Charsets/pnj1061.png")
