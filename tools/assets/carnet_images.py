#!/usr/bin/env python3
"""The pictures of the Carnet (Data/Ui/menu.miniska, Data/Carnet.h) : for a species, its portrait painted (caught) and its ink
sketch (seen), from the big view of its 3D scene (tools/render3d/scenes/chromis/<id>.js, a pack's scenes/monsters/<id>.js : rendered by charsets3d.sh).

The sketch : the ink of the outlines kept, sumi ; the shading a grey wash, lighter where the painting is light ; no colour.

Usage : carnet_images.py <big view.png> <id> [--out Menu/carnet]
"""
import argparse
import os

from PIL import Image, ImageFilter

SIZE = 300
INK = (40, 36, 30)
WASH = (74, 68, 58)


def sketch(painted):
    # The lines : where the paint changes (its edges, the outline of the drawing) and its own ink ; a light wash under them
    lum = painted.convert("L")
    alpha = painted.getchannel("A")
    edges = lum.filter(ImageFilter.SMOOTH).filter(ImageFilter.FIND_EDGES)
    outline = alpha.filter(ImageFilter.FIND_EDGES)
    result = Image.new("RGBA", painted.size, (0, 0, 0, 0))
    source = painted.load()
    e = edges.load()
    o = outline.load()
    target = result.load()
    for y in range(painted.height):
        for x in range(painted.width):
            r, g, b, a = source[x, y]
            if a == 0 and o[x, y] == 0:
                continue
            l = 0.3 * r + 0.59 * g + 0.11 * b
            line = max(e[x, y] * 3, o[x, y], 255 if l < 70 else 0)
            if line > 60:
                target[x, y] = INK + (min(255, line),)
            elif a > 0:
                wash = max(0.0, min(1.0, (225 - l) / 160))
                target[x, y] = WASH + (int(a * (0.05 + 0.28 * wash)),)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("big")
    parser.add_argument("id")
    parser.add_argument("--out", default="Menu/carnet")
    args = parser.parse_args()
    os.makedirs(args.out, exist_ok=True)
    painted = Image.open(args.big).convert("RGBA")
    # Cropped to the drawing, square, then its size
    box = painted.getbbox()
    if box:
        x0, y0, x1, y1 = box
        side = max(x1 - x0, y1 - y0) + 8
        cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
        painted = painted.crop((cx - side // 2, cy - side // 2, cx - side // 2 + side, cy - side // 2 + side))
    painted = painted.resize((SIZE, SIZE), Image.LANCZOS)
    painted.save(os.path.join(args.out, f"{args.id}.png"))
    sketch(painted).save(os.path.join(args.out, f"{args.id}_sketch.png"))


if __name__ == "__main__":
    main()
