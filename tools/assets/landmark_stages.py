#!/usr/bin/env python3
"""The unfinished masterpieces (Graphic/GUI/Landmarks : Menu/landmarks/<kind>_<strokes>.png, drawn while their faction has fewer than 2
strokes : Levels/etude.miniska), made from their painted picture (Menu/landmarks/<kind>.png), the only source :
  <kind>_0.png  the ink sketch on pale paper (the sketch of the Carnet : carnet_images.sketch), its doorway blank, its door only pencilled
  <kind>_1.png  the same, its foot painted : a brush stroke rising from the ground, its ragged edge (the doorway still pencilled)
Usage : landmark_stages.py [kind...]  (default : arbre) ; landmark_stages.py --white : the white tower (blanche.png)
"""
import math
import glob
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from carnet_images import sketch  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
PAPER = (246, 240, 226)
BLANK = (240, 233, 214)
INK = (70, 62, 52, 220)
HATCH = (90, 80, 68, 120)
# How high the paint of the first stroke rises (of the height of the picture)
FOOT = 0.42


def doorway(picture):
    """The dark of its doorway : the blob around the middle of its foot."""
    p = picture.load()
    dark = lambda x, y: p[x, y][3] > 200 and sum(p[x, y][:3]) < 200
    seed = next(((picture.width // 2, y) for y in range(int(picture.height * 0.9), int(picture.height * 0.5), -1) if dark(picture.width // 2, y)), None)
    mask = Image.new("L", picture.size, 0)
    if seed is None:
        return mask
    m = mask.load()
    stack, seen = [seed], {seed}
    while stack:
        x, y = stack.pop()
        m[x, y] = 255
        for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if n not in seen and 0 <= n[0] < picture.width and 0 <= n[1] < picture.height and dark(*n):
                seen.add(n)
                stack.append(n)
    return mask.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1))


def pencilled(picture, hollow):
    """The doorway blank, the door only drawn : the pencil along its edge, a hatch at its foot."""
    out = picture.copy()
    out.paste(Image.new("RGBA", picture.size, BLANK + (255,)), (0, 0), hollow)
    box = hollow.getbbox()
    if box is None:
        return out
    edge = hollow.point(lambda v: 255 if v > 128 else 0).filter(ImageFilter.FIND_EDGES).filter(ImageFilter.MaxFilter(3))
    out.paste(Image.new("RGBA", picture.size, INK), (0, 0), edge)
    d = ImageDraw.Draw(out)
    for x in range(box[0] + 6, box[2] - 3, 7):
        d.line((x, box[3] - 3, x - 8, box[3] - 16), fill=HATCH, width=1)
    return out


def rising(size, frac, seed=1):
    """A brush stroke from the foot up to frac of the height, its edge ragged."""
    w, h = size
    mask = Image.new("L", size, 0)
    r = random.Random(seed)
    top = int(h * (1 - frac))
    points = [(0, h)] + [(x, top + int(14 * math.sin(x / 28.0 + seed)) + r.randint(-10, 10)) for x in range(0, w + 15, 15)] + [(w, h)]
    ImageDraw.Draw(mask).polygon(points, fill=255)
    return mask.filter(ImageFilter.GaussianBlur(4))


def home(kind):
    """Where a kind's pictures are : the pack whose Data/Dungeons/<kind>.ini it is (a pack that comes with the game), else the base."""
    for pack in sorted(glob.glob(os.path.join(ROOT, "packs", "*"))):
        if os.path.exists(os.path.join(pack, "Data", "Dungeons", kind + ".ini")):
            return pack
    return ROOT


def stages(kind):
    folder = os.path.join(home(kind), "Menu", "landmarks")
    painted = Image.open(os.path.join(folder, kind + ".png")).convert("RGBA")
    alpha = painted.getchannel("A")
    paper = Image.new("RGBA", painted.size, PAPER + (0,))
    paper.putalpha(alpha.point(lambda v: 235 if v > 8 else 0))
    sketched = Image.alpha_composite(paper, sketch(painted))
    hollow = doorway(painted)
    pencilled(sketched, hollow).save(os.path.join(folder, kind + "_0.png"))
    foot = sketched.copy()
    foot.paste(painted, (0, 0), Image.composite(rising(painted.size, FOOT), Image.new("L", painted.size, 0), alpha))
    pencilled(foot, hollow).save(os.path.join(folder, kind + "_1.png"))
    print(f"{kind}_0.png, {kind}_1.png")


def white():
    """The white tower (SCRIPTING.md "The ending") : the tower of the storms as the ancients left it, scraped to the paper : its ink sketch
    only (Menu/landmarks/blanche.png, from fleche.png)."""
    folder = os.path.join(ROOT, "Menu", "landmarks")
    painted = Image.open(os.path.join(folder, "fleche.png")).convert("RGBA")
    alpha = painted.getchannel("A")
    paper = Image.new("RGBA", painted.size, PAPER + (0,))
    paper.putalpha(alpha.point(lambda v: 235 if v > 8 else 0))
    Image.alpha_composite(paper, sketch(painted)).save(os.path.join(folder, "blanche.png"))
    print("blanche.png")


if __name__ == "__main__":
    if sys.argv[1:] == ["--white"]:
        white()
        sys.exit(0)
    for kind in sys.argv[1:] or ["arbre"]:
        stages(kind)
