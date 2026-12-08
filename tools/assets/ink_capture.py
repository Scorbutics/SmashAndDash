#!/usr/bin/env python3
"""ink_capture : the capture style of the base (Data/Capture/style.ini : painted, not thrown) : the trainer's brush paints a ring of
sumi ink on the ground around the creature, it closes, trembles, then it sets (caught) or breaks (it broke free). Writes, in
Sprites/Capture (src/src/Game/Gameplay/Capture/CaptureStyle.h) :
  vessel.png          6 frames of 32 x 32 : the ring painted on the ground, the brush going round (seen from above at a slant : an
                      ellipse), the last one closed, its seal in it
  vessel-open.png     32 x 32 : the ring broken, its ink spattered
  vessel-burst.png    64 x 64 : a splash of ink wash, scaled and faded by the game (the creature comes out of it)
  mark.png            16 x 16 : a small enso, the mark of a species caught (Data/Ui/hud)

  tools/assets/ink_capture.py [root]     (default : the repository)
"""
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

# Sumi ink, a little warm ; the wash of the burst, its blue grey
INK = (34, 30, 36)
WASH = (70, 82, 104)
# Drawn this much bigger, then reduced : the edges of the brush soft
SS = 8
FRAMES = 6


def stroke(draw, points, widths, colour, alpha):
    """A brush stroke along points, each its width (the hairs : discs overlapping)."""
    for (x, y), w in zip(points, widths):
        r = max(0.5, w / 2.0)
        draw.ellipse((x - r, y - r, x + r, y + r), fill=colour + (alpha,))


def ring_points(cx, cy, rx, ry, start, end, steps, rng, wobble=0.04):
    points = []
    for i in range(steps + 1):
        a = start + (end - start) * i / steps
        k = 1.0 + wobble * math.sin(a * 3.0 + 0.7) + rng.uniform(-0.01, 0.01)
        points.append((cx + rx * k * math.cos(a), cy + ry * k * math.sin(a)))
    return points


def ring(progress, size, rng, broken=False):
    """The ring at "progress" (0 .. 1 of its turn) on a square of "size" pixels, its bottom on the ground."""
    big = size * SS
    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    cx, cy = big / 2.0, big * 0.70
    rx, ry = big * 0.44, big * 0.22
    start = math.pi * 0.62
    turn = 2.0 * math.pi * 1.06 * progress
    steps = max(2, int(260 * progress))
    points = ring_points(cx, cy, rx, ry, start, start + turn, steps, rng)
    widths = []
    for i in range(len(points)):
        u = i / max(1, len(points) - 1)
        # Pressed at its start, full, lifted at its end (the end of what is painted so far : the brush is there)
        w = big * 0.11 * (min(1.0, u * 6.0 + 0.35)) * (1.0 - 0.55 * max(0.0, u - 0.8) / 0.2 if progress >= 1.0 else 1.0)
        widths.append(w)
    if broken:
        # Its turn cut in three, pieces pushed out
        keep = []
        for i, (p, w) in enumerate(zip(points, widths)):
            a = i / max(1, len(points) - 1)
            if 0.12 < a % 0.34 < 0.3:
                push = 1.0 + 0.18 * math.sin(a * 9.0)
                keep.append(((cx + (p[0] - cx) * push, cy + (p[1] - cy) * push), w * 0.8))
        stroke(draw, [k[0] for k in keep], [k[1] for k in keep], INK, 235)
        for _ in range(9):
            a = rng.uniform(0, 2 * math.pi)
            d = rng.uniform(1.15, 1.5)
            x, y = cx + rx * d * math.cos(a), cy + ry * d * math.sin(a)
            r = big * rng.uniform(0.015, 0.035)
            draw.ellipse((x - r, y - r, x + r, y + r), fill=INK + (220,))
    else:
        stroke(draw, points, widths, INK, 240)
        if progress >= 1.0:
            # Its seal in it : a small square stamp, cinnabar
            s = big * 0.07
            draw.rectangle((cx - s, cy - s * 0.55, cx + s, cy + s * 0.55), fill=(168, 52, 40, 230))
    return image.resize((size, size), Image.LANCZOS)


def burst(size, rng):
    big = size * SS
    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    c = big / 2.0
    # A wash, soft at its edge, and drops thrown out of it
    for k in range(14):
        r = big * (0.36 - 0.02 * k)
        draw.ellipse((c - r, c - r, c + r, c + r), fill=WASH + (int(10 + 9 * k),))
    for _ in range(22):
        a = rng.uniform(0, 2 * math.pi)
        d = big * rng.uniform(0.28, 0.47)
        r = big * rng.uniform(0.012, 0.04)
        x, y = c + d * math.cos(a), c + d * math.sin(a)
        draw.ellipse((x - r, y - r, x + r, y + r), fill=INK + (200,))
    image = image.filter(ImageFilter.GaussianBlur(big * 0.008))
    return image.resize((size, size), Image.LANCZOS)


def mark(size, rng):
    big = size * SS
    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    c = big / 2.0
    points = ring_points(c, c, big * 0.36, big * 0.36, math.pi * 0.62, math.pi * 0.62 + 2 * math.pi * 0.92, 200, rng, wobble=0.03)
    widths = [big * 0.16 * min(1.0, i / 30.0 + 0.4) * (1.0 - 0.6 * max(0.0, i / 200.0 - 0.75) / 0.25) for i in range(len(points))]
    stroke(draw, points, widths, INK, 255)
    s = big * 0.1
    draw.rectangle((c - s, c - s, c + s, c + s), fill=(168, 52, 40, 255))
    return image.resize((size, size), Image.LANCZOS)


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    folder = os.path.join(root, "Sprites", "Capture")
    os.makedirs(folder, exist_ok=True)
    frames = Image.new("RGBA", (32 * FRAMES, 32), (0, 0, 0, 0))
    for k in range(FRAMES):
        frames.alpha_composite(ring((k + 1) / FRAMES, 32, random.Random(7)), (32 * k, 0))
    frames.save(os.path.join(folder, "vessel.png"))
    ring(1.0, 32, random.Random(7), broken=True).save(os.path.join(folder, "vessel-open.png"))
    burst(64, random.Random(11)).save(os.path.join(folder, "vessel-burst.png"))
    mark(16, random.Random(5)).save(os.path.join(folder, "mark.png"))


if __name__ == "__main__":
    sys.exit(main())
