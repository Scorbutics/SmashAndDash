#!/usr/bin/env python3
"""ui_paper : the sketchbook of the interface (Menu/default_theme/paper_*.png) : sheets and scraps of torn watercolour paper, the
pencil, the washes, the strokes of the brush. The colours are those of the theme (Data/Ui/theme.ini) ; what is tinted when it is
drawn (washes, strokes) is white here.
  tools/tilegen/ui_paper.py [root]"""
import math
import os
import random
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

SS = 3


def theme(root):
    colors = {}
    for line in open(os.path.join(root, "Data/Ui/theme.ini"), encoding="utf-8"):
        if "= #" in line:
            name, value = (p.strip() for p in line.split("="))
            colors[name] = tuple(int(value[i:i + 2], 16) for i in (1, 3, 5))
    return colors


def wave(seed, period, octaves):
    """A periodic noise of a length (0 .. 1)."""
    rng = random.Random(seed)
    layers = [(a, n, [rng.random() for _ in range(n)]) for a, n in octaves]
    total = sum(a for a, _, _ in layers)

    def at(t):
        value = 0
        for a, n, grid in layers:
            x = (t % period) / period * n
            i, f = int(x) % n, x - int(x)
            f = f * f * (3 - 2 * f)
            value += a * (grid[i] * (1 - f) + grid[(i + 1) % n] * f)
        return value / total
    return at


def outline(size, corner, inset, amplitude, seed, octaves):
    """A rectangle whose sides wander, the same over each middle (a 9-slice repeats it) : its points, SS times bigger."""
    middle = size - 2 * corner
    sides = [wave(seed + k, middle, octaves) for k in range(4)]
    d = lambda k, t: (inset + amplitude * (sides[k](t - corner) - 0.5) * 2) * SS
    points = []
    span = range(int(inset), int(size - inset) + 1)
    points += [(t * SS, d(0, t)) for t in span]
    points += [(size * SS - d(1, t), t * SS) for t in span]
    points += [(t * SS, size * SS - d(2, t)) for t in reversed(span)]
    points += [(d(3, t), t * SS) for t in reversed(span)]
    return points


def shape(size, points):
    mask = Image.new("L", (size * SS, size * SS))
    ImageDraw.Draw(mask).polygon(points, fill=255)
    return mask.resize((size, size), Image.LANCZOS)


TORN = [(1.0, 9), (0.7, 31), (0.55, 83)]


def strips(length, seed, low, high):
    """The strips of reed side by side over a length : where each starts, its tone (-1 .. 1). They end where they start again."""
    rng = random.Random(seed)
    widths = []
    while sum(widths) < length:
        widths.append(rng.randint(low, high))
    widths[-1] -= sum(widths) - length
    if widths[-1] < low // 2 and len(widths) > 1:
        widths[-2] += widths.pop()
    at = 0
    for w in widths:
        yield at, w, rng.uniform(-1, 1)
        at += w


def papyrus(middle, seed, strength=1.0):
    """The weave of a papyrus, middle x middle, that repeats : strips of reed laid across, others laid along over them, each
    with its sharp fibres, its darker joint, some flecks. 128 : as it is. Nothing is blurred."""
    rng = random.Random(seed)
    values = [[0.0] * middle for _ in range(middle)]
    # Under : the strips that go down, seen through the others. Over : those that go across
    for across, force, low, high in ((False, 0.55, 17, 30), (True, 1.0, 13, 24)):
        for at, width, tone in strips(middle, seed + (1 if across else 2), low, high):
            fibres = [rng.gauss(0, 1) for _ in range(width)]
            starts = [rng.randrange(middle) for _ in range(width)]
            for k in range(width):
                joint = -9.0 if k == 0 else (4.5 if k == 1 else 0.0)
                base = force * (tone * 4.2 + fibres[k] * 3.4 + joint)
                row = (at + k) % middle
                # A fibre swells and thins along its strip : segments, sharp ends
                t, gain = 0, 1.0
                while t < middle:
                    run = rng.randint(18, 90)
                    gain = rng.uniform(0.45, 1.35)
                    for u in range(t, min(middle, t + run)):
                        w = (starts[k] + u) % middle
                        if across:
                            values[row][w] += base * gain
                        else:
                            values[w][row] += base * gain
                    t += run
    # Single fibres, darker or paler, a pixel wide
    for _ in range(middle * middle // 900):
        x, y, length = rng.randrange(middle), rng.randrange(middle), rng.randint(8, 46)
        force = rng.choice((-15, -11, -8, 9, 12))
        across, drift, slip = rng.random() < 0.72, rng.uniform(-0.05, 0.05), 0.0
        for u in range(length):
            slip += drift
            a, b = (x + u) % middle, int(y + slip) % middle
            if across:
                values[b][a] += force
            else:
                values[a][b] += force
    # Flecks of bark
    for _ in range(middle * middle // 5200):
        x, y, dark = rng.randrange(middle), rng.randrange(middle), rng.uniform(16, 34)
        for u in range(rng.randint(2, 5)):
            values[y][(x + u) % middle] -= dark
    tile = Image.new("L", (middle, middle))
    tile.putdata([max(0, min(255, int(128 + v * strength))) for line in values for v in line])
    return tile


def grain(size, corner, seed, strength=1.0):
    middle = size - 2 * corner
    tile = papyrus(middle, seed, strength)
    out = Image.new("L", (size, size))
    for y in range(corner - middle, size, middle):
        for x in range(corner - middle, size, middle):
            out.paste(tile, (x, y))
    return out


def fray(size, corner, inset, seed):
    """The ends of the fibres that stick out of the cut sides (a mask), more of them at the left and the right."""
    rng = random.Random(seed)
    middle = size - 2 * corner
    out = Image.new("L", (size, size))
    draw = ImageDraw.Draw(out)
    for side in range(4):
        for k in range(middle // (4 if side < 2 else 9)):
            at = rng.randrange(middle)
            length = rng.choice((1, 1, 2, 2, 3, 4) if side < 2 else (1, 1, 2))
            tone = rng.randrange(150, 256)
            for base in range(corner + at - middle, size, middle):
                if not inset + 2 < base < size - inset - 2:
                    continue
                edge = inset - length
                far = size - 1 - inset
                line = {0: (edge, base, inset + 2, base), 1: (far - 2, base, far + length, base),
                        2: (base, edge, base, inset + 2), 3: (base, far - 2, base, far + length)}[side]
                draw.line(line, fill=tone)
    return out


def multiply(color, light):
    return Image.merge("RGB", [light.point(lambda v, c=c: max(0, min(255, int(c * (0.5 + v / 256))))) for c in color])


def paper(size, corner, color, ink, seed, inset=7, torn=1.5, shadow=80, strength=1.0):
    weave = grain(size, corner, seed, strength)
    mask = ImageChops.lighter(shape(size, outline(size, corner, inset, torn, seed, TORN)), fray(size, corner, inset, seed + 70))
    # The cut side : the fibres, paler
    core = shape(size, outline(size, corner, inset + 1.6, torn * 1.1, seed + 50, TORN))
    body = multiply(color, weave)
    # Browned towards its edges, strip by strip
    # (A small piece : hardly, else it looks like a board)
    big = corner > 30
    deep = shape(size, outline(size, corner, inset + (4 if big else 2.6), torn * (2.0 if big else 1.4), seed + 90, TORN))
    older = shape(size, outline(size, corner, inset + (9 if big else 5), torn * (3.2 if big else 2.2), seed + 95, TORN))
    for m, tint in ((deep, (226, 212, 188) if big else (232, 220, 198)), (older, (242, 235, 220) if big else (247, 242, 230))):
        brown = ImageChops.multiply(body, Image.new("RGB", (size, size), tint))
        body = Image.composite(body, brown, m)
    rim = multiply(tuple(min(255, int(v * 1.05 + 4)) for v in color), weave)
    sheet = Image.composite(body, rim, core)
    out = Image.new("RGBA", (size, size), ink + (0,))
    cast = ImageChops.offset(mask, 1, 3).filter(ImageFilter.GaussianBlur(1.1)).point(lambda v: v * shadow // 255)
    out.putalpha(cast)
    sheet.putalpha(mask)
    out.alpha_composite(sheet)
    # A line of ink where it lies on what is under it
    edge = ImageChops.subtract(mask, mask.filter(ImageFilter.MinFilter(3))).point(lambda v: int(v * 0.52))
    line = Image.new("RGBA", (size, size), ink + (0,))
    line.putalpha(edge)
    out.alpha_composite(line)
    return out


def pencil(size, corner, color, seed, inset=4.0):
    """A frame drawn with a pencil : two passes that do not quite meet."""
    out = Image.new("L", (size * SS, size * SS))
    for k, (weight, alpha, off) in enumerate(((1.25, 190, 0.0), (0.7, 105, 1.3))):
        layer = Image.new("L", out.size)
        points = outline(size, corner, inset + off, 0.55, seed + 20 * k, [(1.0, 3), (0.35, 11)])
        ImageDraw.Draw(layer).line(points + points[:1], fill=alpha, width=max(1, round(weight * SS)))
        out = ImageChops.lighter(out, layer)
    out = out.resize((size, size), Image.LANCZOS)
    tooth = Image.effect_noise((size, size), 60).point(lambda v: max(120, min(255, v + 80)))
    out = ImageChops.multiply(out, tooth)
    return Image.merge("RGBA", [Image.new("L", (size, size), c) for c in color] + [out])


def wash(size, corner, seed, inset=6, strength=150):
    """A wash of watercolour on the papyrus : it dries in flat steps, its edge sharp and dark, and the fibres take more or less of
    it. White : tinted when drawn."""
    ring = [(1.0, 5), (0.5, 13), (0.25, 41)]
    mask = shape(size, outline(size, corner, inset, 2.0, seed, ring))
    edge = shape(size, outline(size, corner, inset + 1.4, 2.0, seed, ring))
    second = shape(size, outline(size, corner, inset + 4.5, 2.4, seed + 30, ring))
    alpha = Image.new("L", (size, size), min(255, int(strength * 1.75)))
    alpha.paste(int(strength * 1.12), (0, 0), edge)
    alpha.paste(strength, (0, 0), second)
    fibres = grain(size, corner, seed + 3, 1.5).point(lambda v: max(0, min(255, 226 - int((v - 128) * 2.0))))
    alpha = ImageChops.multiply(ImageChops.multiply(alpha, fibres), mask)
    white = Image.new("L", (size, size), 255)
    return Image.merge("RGBA", [white, white, white, alpha])


def bloom(size, seed, strength=190):
    """A blot of watercolour, round, its edge ragged and darker where it dried, a second pool inside (a season spreading from the
    canvas of a Croquis : Graphic/GUI/SeasonWash). White : tinted when drawn."""
    octaves = [(1.0, 5), (0.6, 11), (0.35, 29), (0.2, 61)]

    def blot(radius, amplitude, salt):
        edge = wave(seed + salt, 1.0, octaves)
        points = []
        for k in range(720):
            t = k / 720.0
            r = (radius + amplitude * (edge(t) - 0.5) * 2) * SS
            points.append((size * SS / 2 + r * math.cos(2 * math.pi * t), size * SS / 2 + r * math.sin(2 * math.pi * t)))
        return shape(size, points)

    radius = size * 0.42
    mask = blot(radius, size * 0.06, 0)
    inner = blot(radius - size * 0.03, size * 0.06, 0)
    pool = blot(radius * 0.6, size * 0.08, 7)
    alpha = Image.new("L", (size, size), min(255, int(strength * 1.3)))
    alpha.paste(int(strength * 0.8), (0, 0), inner)
    alpha.paste(strength, (0, 0), pool)
    fibres = grain(size, 0, seed + 3, 1.5).point(lambda v: max(0, min(255, 226 - int((v - 128) * 2.0))))
    alpha = ImageChops.multiply(ImageChops.multiply(alpha, fibres), mask).filter(ImageFilter.GaussianBlur(1.2))
    white = Image.new("L", (size, size), 255)
    return Image.merge("RGBA", [white, white, white, alpha])


def stroke(w, h, seed, dry, both=False, waver=0.09):
    """A stroke of a flat brush : full, then its hairs run dry ("dry" : how much of it). White : tinted when drawn."""
    rng = random.Random(seed)
    W, H = w * 2, h * 4
    img = Image.new("L", (W, H))
    draw = ImageDraw.Draw(img)
    hairs = max(10, int(h * 1.5))
    bend = wave(seed + 1, W * 2, [(1, 4), (0.4, 9)])
    for k in range(hairs):
        v = (k + 0.5) / hairs
        side = abs(v * 2 - 1)
        start = W * (0.004 + 0.03 * side ** 4 + rng.random() * 0.006)
        if both:
            start += W * dry * 0.35 * rng.random() ** 1.6
        stop = W * (1 - dry * rng.random() ** 1.15 * (0.5 + 0.5 * side) - 0.012 * side)
        thick = H / hairs * (1.5 if rng.random() < 0.9 else 0.8)
        y = H * (0.07 + 0.86 * v)
        points = []
        x = start
        while x < stop:
            points.append((x, y + (bend(x) - 0.5) * H * waver))
            x += 12
        points.append((stop, y + (bend(stop) - 0.5) * H * waver))
        if len(points) < 2:
            continue
        draw.line(points, fill=255, width=max(1, int(thick)))
        # (The hair lifts before its end)
        for _ in range(3):
            if rng.random() < 0.55:
                at = stop - rng.random() * W * dry * 0.7
                draw.line([(at, y), (at + W * dry * 0.16 * rng.random(), y)], fill=0, width=max(1, int(thick * 0.7)))
    img = img.resize((w, h), Image.LANCZOS)
    streaks = Image.new("L", (w, h))
    for y in range(h):
        x, tone_ = 0, rng.randrange(206, 250)
        while x < w:
            run = rng.randint(20, 120)
            streaks.paste(max(196, min(255, tone_ + rng.randint(-9, 9))), (x, y, min(w, x + run), y + 1))
            x += run
    tone = streaks
    white = Image.new("L", (w, h), 255)
    return Image.merge("RGBA", [tone.point(lambda v: min(255, v + 10))] * 3 + [ImageChops.multiply(img, white)])


def hatch(w, h, color, seed):
    """The pencil of what is empty : fine slanted lines, uneven."""
    rng = random.Random(seed)
    img = Image.new("L", (w * 3, h * 3))
    draw = ImageDraw.Draw(img)
    for x in range(-h * 3, w * 3 + h * 3, 15):
        a = x + rng.uniform(-2, 2)
        draw.line([(a, h * 3 + 4), (a + h * 3 * 0.7 + rng.uniform(-3, 3), -4)], fill=rng.randrange(85, 150), width=2)
    img = img.resize((w, h), Image.LANCZOS)
    return Image.merge("RGBA", [Image.new("L", (w, h), c) for c in color] + [img])


def rule(w, h, color, seed):
    """A line of pencil, w x h."""
    img = Image.new("L", (w * 3, h * 3))
    at = wave(seed, w * 3, [(1, 5), (0.3, 17)])
    ImageDraw.Draw(img).line([(x, h * 1.5 + (at(x) - 0.5) * h * 1.4) for x in range(0, w * 3, 4)], fill=170, width=3)
    img = ImageChops.multiply(img.resize((w, h), Image.LANCZOS), Image.effect_noise((w, h), 60).point(lambda v: max(110, min(255, v + 70))))
    return Image.merge("RGBA", [Image.new("L", (w, h), c) for c in color] + [img])


def fold(w, h, ink):
    """The fold of an open book : a soft shade."""
    img = Image.new("L", (w, 1))
    img.putdata([int(54 * math.exp(-((x - w / 2) / (w * 0.17)) ** 2) + (40 if abs(x - w // 2) < 1 else 0)) for x in range(w)])
    return Image.merge("RGBA", [Image.new("L", (w, h), c) for c in ink] + [img.resize((w, h))])


def tail(w, h, color, ink):
    """The tail of a balloon : it hangs from the scrap over it."""
    img = Image.new("RGBA", (w * SS, h * SS))
    points = [(SS, 0), (w * SS - SS, 0), (w * SS * 0.22, h * SS - SS)]
    draw = ImageDraw.Draw(img)
    draw.polygon(points, fill=color + (255,))
    draw.line([points[0], points[2], points[1]], fill=ink + (190,), width=3)
    return img.resize((w, h), Image.LANCZOS)


def write(root):
    random.seed(4)
    c = theme(root)
    out = os.path.join(root, "Menu", "default_theme")
    ink, graphite, sheet = c["ink"], c["graphite"], c["paper.sheet"]
    bar = stroke(512, 24, 9, 0.07)
    files = {
        "paper_sheet": paper(512, 40, sheet, ink, 3),
        "paper_scrap": paper(256, 24, sheet, ink, 21, inset=6, torn=1.2, shadow=95),
        "paper_tab": paper(256, 24, c["paper.tab"], ink, 37, inset=6, torn=1.1, shadow=80, strength=1.1),
        "pencil": pencil(256, 24, graphite, 5),
        "wash": wash(256, 24, 11),
        "wash_thin": wash(256, 24, 19, strength=92),
        "bloom": bloom(512, 41),
        "stroke_bar": bar,
        "stroke_bar_left": bar.transpose(Image.FLIP_LEFT_RIGHT),
        "stroke_banner": stroke(720, 110, 15, 0.2, both=True, waver=0.05),
        "stroke_line": stroke(360, 12, 27, 0.35, waver=0.3),
        "hatch": hatch(512, 24, graphite, 6),
        "rule": rule(512, 6, graphite, 8),
        "fold": fold(72, 8, ink),
        "tail": tail(22, 18, sheet, ink),
    }
    for name, img in files.items():
        img.save(os.path.join(out, name + ".png"), optimize=True)
    return files


if __name__ == "__main__":
    made = write(sys.argv[1] if len(sys.argv) > 1 else ".")
    print(f"{len(made)} images")
