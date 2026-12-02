#!/usr/bin/env python3
"""A crack in the paint of the world (Levels/crack.miniska, Sprites/Charsets/pnj1061.png) : rendered in 3D (tools/render3d/scenes/crack.js :
a patch of dry paint, its cracks, a flake curled up showing an older painting), the same frame in every cell of the sheet, the colour key
around. Usage : crack_sprite.py"""
import os
import subprocess

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
KEY = (190, 151, 255)
CELL = 72


if __name__ == "__main__":
    work = os.path.join(ROOT, "build", "crack3d")
    os.makedirs(work, exist_ok=True)
    subprocess.run(["node", os.path.join(ROOT, "tools/render3d/render.mjs"), "crack", "--out", work], check=True, stdout=subprocess.DEVNULL)
    image = Image.open(os.path.join(work, "crack.png")).convert("RGBA")
    frame = Image.new("RGB", (CELL, CELL), KEY)
    for y in range(CELL):
        for x in range(CELL):
            r, g, b, a = image.getpixel((x, y))
            if a >= 128:
                frame.putpixel((x, y), (188, 151, 255) if (r, g, b) == KEY else (r, g, b))
    sheet = Image.new("RGB", (432, 576), KEY)
    for row in range(576 // CELL):
        for col in range(432 // CELL):
            sheet.paste(frame, (col * CELL, row * CELL))
    sheet.save(os.path.join(ROOT, "Sprites/Charsets/pnj1061.png"))
    print("Sprites/Charsets/pnj1061.png")
