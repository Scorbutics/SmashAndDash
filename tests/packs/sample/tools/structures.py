#!/usr/bin/env python3
"""The structures of the sample pack (Resources/Worldgen/structures/<name>.png, [Structure <name>] in Data/World/biomes.ini) : drawn here,
flat shapes and an ink outline, 48 pixels a block. The first row is the roof (drawn over the player : the colour key 190 151 255 where it
is not), the others the walls, opaque (they stand on the ground). python3 tests/packs/sample/tools/structures.py"""
import os

from PIL import Image, ImageDraw

KEY = (190, 151, 255)
BLOCK = 48
SCALE = 4
INK = (46, 38, 44)
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Resources", "Worldgen", "structures")


def canvas(w, h):
    big = Image.new("RGB", (w * BLOCK * SCALE, h * BLOCK * SCALE), KEY)
    return big, ImageDraw.Draw(big)


def box(d, x0, y0, x1, y1, fill, ink=INK, width=3):
    s = BLOCK * SCALE
    d.rectangle([x0 * s, y0 * s, x1 * s - 1, y1 * s - 1], fill=fill, outline=ink, width=width * SCALE)


def done(big, name):
    # (Down to 48 a block, no blend with the key : the key stays the key)
    small = big.resize((big.width // SCALE, big.height // SCALE), Image.NEAREST)
    os.makedirs(OUT, exist_ok=True)
    small.save(os.path.join(OUT, name + ".png"))


def hall():
    """A stepped hall of stone, its shrine on top, its door in the middle of the lowest step : 5 x 5."""
    big, d = canvas(5, 5)
    stone, top, moss, dark = (170, 160, 140), (196, 186, 164), (122, 108, 132), (92, 80, 70)
    # (The roof : the shrine, a slate cap)
    box(d, 1.5, 0.35, 3.5, 1.2, (150, 140, 124))
    box(d, 1.3, 0.15, 3.7, 0.55, (84, 90, 108))
    # The steps, the widest the lowest
    box(d, 0, 1, 5, 5, stone)
    box(d, 0, 1, 5, 1.35, top)
    box(d, 0.5, 1.35, 4.5, 3, stone)
    box(d, 0.5, 1.35, 4.5, 1.65, moss)
    box(d, 0.5, 3, 4.5, 3.3, top)
    # (Stones of the walls)
    for row, (x0, x1, y0, y1) in enumerate(((0.1, 4.9, 3.4, 4.9), (0.6, 4.4, 1.8, 2.9))):
        for k in range(int((y1 - y0) / 0.45)):
            y = y0 + k * 0.45
            d.line([(x0 * BLOCK * SCALE, y * BLOCK * SCALE), (x1 * BLOCK * SCALE, y * BLOCK * SCALE)], fill=(140, 130, 112), width=2 * SCALE)
    # The stairs up its middle, the door at their foot
    box(d, 2.1, 1.6, 2.9, 3.6, (180, 172, 154), width=2)
    for k in range(8):
        y = 1.75 + k * 0.23
        d.line([(2.1 * BLOCK * SCALE, y * BLOCK * SCALE), (2.9 * BLOCK * SCALE, y * BLOCK * SCALE)], fill=INK, width=2 * SCALE)
    box(d, 2.05, 3.6, 2.95, 5, dark)
    d.ellipse([2.05 * BLOCK * SCALE, 3.35 * BLOCK * SCALE, 2.95 * BLOCK * SCALE, 3.95 * BLOCK * SCALE], fill=dark, outline=INK, width=3 * SCALE)
    done(big, "hall")


def moot():
    """The moot-house : the centre of the villages of the heath, a long house of stone under heather thatch, 6 x 5, its door at 3."""
    big, d = canvas(6, 5)
    thatch, ridge, wall, dark = (132, 104, 140), (104, 80, 112), (178, 168, 146), (92, 80, 70)
    # (The roof : its ridge and the top of its thatch)
    d.polygon([(0.2 * BLOCK * SCALE, 1.1 * BLOCK * SCALE), (1.0 * BLOCK * SCALE, 0.2 * BLOCK * SCALE), (5.0 * BLOCK * SCALE, 0.2 * BLOCK * SCALE),
               (5.8 * BLOCK * SCALE, 1.1 * BLOCK * SCALE)], fill=ridge, outline=INK, width=3 * SCALE)
    box(d, 0, 1, 6, 5, wall)
    box(d, 0, 1, 6, 2.6, thatch)
    for k in range(12):
        x = 0.25 + k * 0.48
        d.line([(x * BLOCK * SCALE, 1.1 * BLOCK * SCALE), ((x - 0.1) * BLOCK * SCALE, 2.5 * BLOCK * SCALE)], fill=ridge, width=2 * SCALE)
    # Its windows, its door, a sign of a healing hand over it
    for x in (0.7, 4.7):
        box(d, x, 3.2, x + 0.6, 3.9, (230, 214, 150), width=2)
    box(d, 3.1, 3.3, 3.9, 5, dark)
    d.ellipse([3.25 * BLOCK * SCALE, 2.75 * BLOCK * SCALE, 3.75 * BLOCK * SCALE, 3.2 * BLOCK * SCALE], fill=(210, 80, 80), outline=INK, width=2 * SCALE)
    done(big, "moot")


if __name__ == "__main__":
    hall()
    moot()
