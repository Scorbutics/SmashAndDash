#!/usr/bin/env python3
"""The lava of the volcano of the Forges and its crust, the stream of its spring and its dry bed (the kind of peak lava :
Data/World/peaks/lava.ini ; the base's SCRIPTING.md "The peaks") : 2 x 2 cells of 48 pixels each, seamless as a whole, drawn as the world
is (toon bands, an ink line) : Resources/Peaks/lava/lava.png, crust.png, stream.png, bed.png, the textures of the band, the arc opened,
the stream and its bed (a block draws the quarter of its place in the world, their rims added). Seeded : the same files each time.

  packs/forges/tools/assets/lava.py [--out <folder>]
"""
import argparse
import math
import os
import random

from PIL import Image

TILE = 96
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


def periodic_noise(rng, cells):
    """Value noise on a grid of cells x cells, wrapped : seamless over TILE pixels ; [y][x]"""
    grid = [[rng.random() for _ in range(cells)] for _ in range(cells)]
    out = []
    for y in range(TILE):
        ty = y / TILE * cells
        j0 = int(ty)
        fy = ty - j0
        fy = fy * fy * (3 - 2 * fy)
        row = []
        for x in range(TILE):
            tx = x / TILE * cells
            i0 = int(tx)
            fx = tx - i0
            fx = fx * fx * (3 - 2 * fx)
            a, b = grid[j0 % cells][i0 % cells], grid[j0 % cells][(i0 + 1) % cells]
            c, d = grid[(j0 + 1) % cells][i0 % cells], grid[(j0 + 1) % cells][(i0 + 1) % cells]
            row.append((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy)
        out.append(row)
    return out


def fbm(rng, octaves):
    layers = [(periodic_noise(rng, cells), w) for cells, w in octaves]
    weight = sum(w for _, w in octaves)
    return [[sum(layer[y][x] * w for layer, w in layers) / weight for x in range(TILE)] for y in range(TILE)]


def voronoi(points, x, y):
    """The nearest and second nearest distances of a pixel to the points (wrapped), the nearest"""
    best, second, which = 1e9, 1e9, 0
    for k, (px, py) in enumerate(points):
        dx = abs(x + 0.5 - px)
        dy = abs(y + 0.5 - py)
        d = math.hypot(min(dx, TILE - dx), min(dy, TILE - dy))
        if d < best:
            best, second, which = d, best, k
        elif d < second:
            second = d
    return best, second, which


def rgb(text):
    return tuple(int(text[i:i + 2], 16) for i in (1, 3, 5))


def lava(rng):
    heat = fbm(rng, [(5, 1.0), (10, 0.55), (20, 0.25)])
    low = min(min(r) for r in heat)
    high = max(max(r) for r in heat)
    bands = [(0.0, "#a82a1a"), (0.30, "#d44a1c"), (0.52, "#f07424"), (0.72, "#ffa634"), (0.88, "#ffd862")]
    # Floating islands of crust, an ink line around them
    points = [(rng.random() * TILE, rng.random() * TILE) for _ in range(7)]
    sizes = [2.0 + rng.random() * 4.0 for _ in points]
    wobble = periodic_noise(rng, 14)
    image = Image.new("RGB", (TILE, TILE))
    for y in range(TILE):
        for x in range(TILE):
            h = (heat[y][x] - low) / (high - low)
            colour = bands[0][1]
            for start, c in bands:
                if h >= start:
                    colour = c
            near, _, which = voronoi(points, x, y)
            radius = sizes[which] * (0.8 + 0.4 * wobble[y][x])
            if near < radius - 2.2:
                colour = "#5e3830"
            elif near < radius:
                colour = "#4c2c2a"
            elif near < radius + 1.2:
                colour = "#2c1618"
            image.putpixel((x, y), rgb(colour))
    return image


def crust(rng):
    # (Plates of about the same size : a jittered grid of 5 x 5)
    step = TILE / 5
    points = [((i + 0.2 + 0.6 * rng.random()) * step, (j + 0.2 + 0.6 * rng.random()) * step) for j in range(5) for i in range(5)]
    shade = [0.85 + 0.3 * rng.random() for _ in points]
    light = fbm(rng, [(7, 1.0), (14, 0.4)])
    base = rgb("#3c3444")
    lift = rgb("#1a1418")
    image = Image.new("RGB", (TILE, TILE))
    for y in range(TILE):
        for x in range(TILE):
            near, second, which = voronoi(points, x, y)
            edge = second - near
            if edge < 0.55:
                colour = rgb("#ffc04a")
            elif edge < 1.3:
                colour = rgb("#ff7a26")
            elif edge < 2.4:
                colour = rgb("#7a2a1c")
            else:
                colour = tuple(min(255, int(c * shade[which] + (l if light[y][x] > 0.58 else 0))) for c, l in zip(base, lift))
            image.putpixel((x, y), colour)
    return image


def stream(rng):
    # (Toon bands of the water, the foam of its ripples in light streaks)
    depth = fbm(rng, [(4, 1.0), (8, 0.5)])
    ripple = fbm(rng, [(12, 1.0), (24, 0.5)])
    low = min(min(r) for r in depth)
    high = max(max(r) for r in depth)
    image = Image.new("RGB", (TILE, TILE))
    for y in range(TILE):
        for x in range(TILE):
            h = (depth[y][x] - low) / (high - low)
            colour = "#3f7fa8" if h < 0.35 else "#5a9cc0" if h < 0.7 else "#78b6d2"
            r = ripple[y][x]
            if 0.60 < r < 0.63:
                colour = "#e8f4f4"
            elif 0.57 < r < 0.60 or 0.63 < r < 0.66:
                colour = "#a6d4e2"
            image.putpixel((x, y), rgb(colour))
    return image


def bed(rng):
    # (Pebbles, a jittered grid of 6 x 6, on a dry sand ; an ink line around each)
    step = TILE / 6
    points = [((i + 0.15 + 0.7 * rng.random()) * step, (j + 0.15 + 0.7 * rng.random()) * step) for j in range(6) for i in range(6)]
    sizes = [3.5 + 3.0 * rng.random() for _ in points]
    tones = [rng.choice(["#9a8c7c", "#887a6c", "#b0a28e", "#7a6e64"]) for _ in points]
    sand = fbm(rng, [(9, 1.0)])
    image = Image.new("RGB", (TILE, TILE))
    for y in range(TILE):
        for x in range(TILE):
            near, _, which = voronoi(points, x, y)
            if near < sizes[which] - 1.2:
                colour = tones[which]
            elif near < sizes[which]:
                colour = "#3a302c"
            else:
                colour = "#c2a47e" if sand[y][x] > 0.5 else "#b49670"
            image.putpixel((x, y), rgb(colour))
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", default=os.path.join(ROOT, "Resources", "Peaks", "lava"))
    args = parser.parse_args()
    os.makedirs(args.out, exist_ok=True)
    rng = random.Random(1793)
    for name, draw in (("lava", lava), ("crust", crust), ("stream", stream), ("bed", bed)):
        image = draw(rng)
        path = os.path.join(args.out, name + ".png")
        image.save(path, optimize=True)
        print(path)


if __name__ == "__main__":
    main()
