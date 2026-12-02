"""The crossings of the borders of the painted world (World/Borders, Levels/crossing.miniska) : the one into the Marees, closed until its
stones are painted summer ; the seasons of its region never open it ; painted, walked both ways."""
import math
import os

from caselib import _num, _scene

# (Borders : the valley, the Marees ; the bit of the summer)
VALLEY, MAREES, SUMMER = 4, 3, 2
# The drop of paint of the summer (Data/Items/8.ini)
DROP = 8


def _crossing(g):
    """The crossing from the valley into the Marees : its index, its middle, its stones (blocks of the world)."""
    path = f"{g.folder}/Saves/save1/World/borders.txt"
    lines = open(path).read().split("\n")
    first = next(i for i, line in enumerate(lines) if line.startswith("crossings")) + 1
    for k, line in enumerate(lines[first:first + int(lines[first - 1].split()[1])]):
        a, b, ax, ay, sax, say, sbx, sby, tints = map(int, line.split()[:9])
        if a == VALLEY and b == MAREES and tints == SUMMER:
            return k, (ax, ay), (sax, say), (sbx, sby)
    raise RuntimeError("no crossing into the Marees")


def _bank(stone, middle, far=2):
    """A block on the bank of a stone, a little further from the paper."""
    dx, dy = stone[0] - middle[0], stone[1] - middle[1]
    n = math.hypot(dx, dy) or 1
    return round(stone[0] + dx / n * far), round(stone[1] + dy / n * far)


def _warp(g, x, y):
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(400)


def _walk(g, x, y):
    return g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=120)


def _paint(g, k, season):
    """The variable of the crossing (0 : none, 1 + a season), read again as the chunks come again."""
    g.set(f"passage_{k}", season)


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    t.data = _crossing(g)


def closed(g, t):
    """Never painted : no way from the valley to the other bank."""
    k, middle, a, b = t.data
    _paint(g, k, 0)
    _warp(g, *_bank(a, middle))
    got = _walk(g, *_bank(b, middle))
    t.check("no way across", got.startswith("no way"), got)


def seasons(g, t):
    """The region in summer, in winter : the crossing keeps its own season (no bed, no ice)."""
    k, middle, a, b = t.data
    _paint(g, k, 0)
    region = f"season_{middle[0] // 320}_{middle[1] // 320}"
    for season in (2, 4):
        g.set(region, season)
        _warp(g, *_bank(a, middle))
        got = _walk(g, *_bank(b, middle))
        t.check(f"closed with the region in {'summer' if season == 2 else 'winter'}", got.startswith("no way"), got)
    g.set(region, 0)


def painted(g, t):
    """Its stone painted summer (the tint known, a drop the first time) : walked across, and back."""
    k, middle, a, b = t.data
    _paint(g, k, 0)
    g.eval(f'Carnet.claim("teinte_1")\nBag.add({DROP}, 1)\nDev.reply("")')
    _warp(g, *_bank(a, middle))
    used = g.eval(f"Dev.reply(Walker.use({a[0]}, {a[1]}, -1))", timeout=120)
    t.check("the stone painted summer", _num(g, f'Engine.variable("passage_{k}")') == SUMMER, (used, _num(g, f'Engine.variable("passage_{k}")')))
    got = _walk(g, *_bank(b, middle))
    t.check("across", got == "arrived", got)
    back = _walk(g, *_bank(a, middle))
    t.check("and back", back == "arrived", back)
