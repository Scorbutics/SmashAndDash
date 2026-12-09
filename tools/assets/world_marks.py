#!/usr/bin/env python3
"""The small pictures the engine asks for by number, made here (no source to credit) :
  Sprites/Animations/13.png  the shadow under the characters (ska ShadowSystem : 2 frames of 32 x 12, drawn at half alpha) : an oval
  Sprites/Animations/2.png   the bubble over the trainer as it jumps into the water or out (Levels/surf.miniska, Character.playAnimation 2) :
                             4 frames of 48 x 48, a bubble of paper that swells, its "!" painted in vermilion
  Sprites/nosuchfile.png     what ska draws for a picture it cannot find (NOSUCHFILE) : 64 x 64, a sheet of paper crossed out, plain to see
On the colour key of the game (190, 151, 255) ; hard pixels (the pixel art of the characters).
Usage : world_marks.py   (from anywhere : it writes into the repository)"""
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KEY = (190, 151, 255, 255)
INK = (34, 30, 38, 255)
PAPER = (250, 244, 228, 255)
RED = (214, 60, 44, 255)
GOLD = (246, 178, 64, 255)


def oval(d, box, fill):
    d.ellipse(box, fill=fill)


def shadow():
    out = Image.new("RGBA", (64, 12), KEY)
    d = ImageDraw.Draw(out)
    for k in range(2):
        oval(d, (k * 32 + 2, 1, k * 32 + 29, 10), INK)
    return out


def bubble():
    out = Image.new("RGBA", (4 * 48, 48), KEY)
    d = ImageDraw.Draw(out)
    # (Its width, its height, how much of the "!" shows)
    for k, (w, h, mark) in enumerate(((36, 12, 0), (38, 18, 1), (40, 26, 2), (42, 34, 3))):
        x0, y1 = k * 48 + (48 - w) // 2, 42
        y0 = y1 - h
        d.rounded_rectangle((x0, y0, x0 + w - 1, y1 - 1), radius=min(6, h // 2), fill=PAPER, outline=INK, width=2)
        # Its tail, down to the trainer
        tx = k * 48 + 20
        d.polygon([(tx, y1 - 2), (tx + 7, y1 - 2), (tx + 2, y1 + 4)], fill=PAPER)
        d.line([(tx, y1 - 1), (tx + 2, y1 + 4), (tx + 7, y1 - 1)], fill=INK, width=2)
        cx = k * 48 + 24
        if mark == 1:
            d.rectangle((cx - 1, y0 + 6, cx + 1, y0 + 10), fill=RED)
        elif mark >= 2:
            top, bottom = y0 + 5, y1 - (9 if mark == 3 else 7)
            d.polygon([(cx - 3, top), (cx + 3, top), (cx + 1, bottom), (cx - 1, bottom)], fill=RED)
            d.line([(cx, top + 1), (cx, bottom - 2)], fill=GOLD, width=1)
            if mark == 3:
                d.rectangle((cx - 1, y1 - 6, cx + 1, y1 - 4), fill=RED)
    return out


def missing():
    out = Image.new("RGBA", (64, 64), KEY)
    d = ImageDraw.Draw(out)
    d.rectangle((6, 4, 57, 59), fill=PAPER, outline=INK, width=2)
    # Its corner folded
    d.polygon([(46, 4), (57, 15), (46, 15)], fill=(214, 204, 182, 255), outline=INK)
    # Crossed out, in red
    d.line([(14, 14), (49, 51)], fill=RED, width=5)
    d.line([(49, 14), (14, 51)], fill=RED, width=5)
    return out


def main():
    shadow().save(os.path.join(ROOT, "Sprites/Animations/13.png"))
    bubble().save(os.path.join(ROOT, "Sprites/Animations/2.png"))
    missing().save(os.path.join(ROOT, "Sprites/nosuchfile.png"))
    print("Sprites/Animations/13.png, 2.png, Sprites/nosuchfile.png")


main()
