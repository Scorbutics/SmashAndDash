#!/usr/bin/env python3
"""The ghosts of the haunted cave (SCRIPTING.md "The Etudes" ; tools/render3d/scenes/cave.js) as sheets of Sprites/Charsets (6 x 8 frames of
72 px, the colour key around) :
  pnj1057  a restless colour, awake : it bobs (columns 0 to 2, again 3 to 5), the same in every row (it always faces the trainer)
  pnj1058  asleep, painted : outlined, the leaves of the autumn on it, still
  pnj1059  a pencilled outline of a ghost (line without colour) : where one is to be lured, drawn on the floor of its room (Map.trap)
The cells of the cave (floor, chasm, ice, rock, mouth, curtain) go to Resources/Etude (cave_<name>). Usage : ghosts.py"""
import os
import subprocess
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from carnet_images import sketch  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
KEY = (190, 151, 255)
WORK = os.path.join(ROOT, "build", "ghosts3d")
BOB = [0, -3, -5]


def keyed(path):
    """The render, its colour key as transparency."""
    image = Image.open(path).convert("RGBA")
    px = image.load()
    for y in range(image.height):
        for x in range(image.width):
            if px[x, y][:3] == KEY:
                px[x, y] = (0, 0, 0, 0)
    return image


def flat(image):
    out = Image.new("RGB", image.size, KEY)
    px, o = image.load(), out.load()
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = px[x, y]
            if a >= 128:
                o[x, y] = (188, 151, 255) if (r, g, b) == KEY else (r, g, b)
    return out


def sheet(frames, name):
    out = Image.new("RGB", (432, 576), KEY)
    for row in range(8):
        for column in range(6):
            out.paste(frames[column % len(frames)], (column * 72, row * 72))
    out.save(os.path.join(ROOT, "Sprites", "Charsets", name))


def main():
    os.makedirs(WORK, exist_ok=True)
    subprocess.run(["node", os.path.join(ROOT, "tools", "render3d", "render.mjs"), "cave", "--out", WORK], check=True, stdout=subprocess.DEVNULL)
    awake, asleep = keyed(f"{WORK}/awake.png"), keyed(f"{WORK}/asleep.png")
    bobbing = []
    for dy in BOB:
        frame = Image.new("RGBA", (72, 72), (0, 0, 0, 0))
        frame.alpha_composite(awake, (0, 0) if dy == 0 else (0, 0))
        moved = Image.new("RGBA", (72, 72), (0, 0, 0, 0))
        moved.paste(frame, (0, dy), frame)
        bobbing.append(flat(moved))
    sheet(bobbing, "pnj1057.png")
    sheet([flat(asleep)], "pnj1058.png")
    # The outline : the pencil of the sketch, no wash (only its lines, lighter)
    lines = sketch(awake)
    px = lines.load()
    for y in range(lines.height):
        for x in range(lines.width):
            r, g, b, a = px[x, y]
            px[x, y] = (70, 64, 56, 255) if a > 110 else (0, 0, 0, 0)
    sheet([flat(lines)], "pnj1059.png")
    for name in ("floor", "chasm", "ice", "rock", "mouth", "curtain"):
        Image.open(f"{WORK}/{name}.png").convert("RGB").save(os.path.join(ROOT, "Resources", "Etude", f"cave_{name}.png"))
    print("pnj1057 (awake), pnj1058 (asleep), pnj1059 (outline), Resources/Etude/cave_floor, chasm, ice, rock, mouth, curtain")


if __name__ == "__main__":
    main()
