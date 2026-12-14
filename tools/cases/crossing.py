"""The crossings of the borders of the painted world (World/Borders, Levels/crossing.miniska) : those out of the valley, each closed until
its stones are painted the season it needs (spring the rift, summer the water, winter the cliff), then walked both ways ; the seasons of
its region never open the one into the Marees. (The autumn's, the thicket, was the Pinceaux's : their way in is now the ford of their
miasm, tools/case miasm, tools/ford-walk.)"""
import math
import os

from caselib import _num, _quiet, _scene, _stone

# (Borders : the valley, the Marees ; the bit of the summer)
# (The valley : its number after the most lands there may be, borders::ValleyNumber)
VALLEY, MAREES = 8, 3
# The drops of paint, a season each (Data/Items/7.ini the spring .. 10.ini the winter)
DROP_FIRST = 7
# (Their dice change nothing : nothing wild around, Map.scene ; the walks of the Walker are the same)
SEEDS = 1


def _crossing(g, wanted=None):
    """The crossing out of the valley that needs these tints (a bit a season ; None : the first one, the summer's none since the Marees are an
    island) : its index, its middle, its stones (blocks of the world), its tints."""
    path = f"{g.folder}/Saves/save1/World/borders.txt"
    lines = open(path).read().split("\n")
    first = next(i for i, line in enumerate(lines) if line.startswith("crossings")) + 1
    for k, line in enumerate(lines[first:first + int(lines[first - 1].split()[1])]):
        a, b, ax, ay, sax, say, sbx, sby, tints = map(int, line.split()[:9])
        if a == VALLEY and (tints == wanted or wanted is None and tints & (tints - 1) == 0):
            return k, (ax, ay), (sax, say), (sbx, sby), tints
    raise RuntimeError(f"no crossing out of the valley for the tints {wanted}")


# (Half the band of paper, and a little more : a block of a bank on the way through ; World/Borders Paper)
OUT = 8 + 5


def _start(g):
    words = next(line for line in open(f"{g.folder}/Saves/save1/World/borders.txt") if line.startswith("start")).split()
    return int(words[1]), int(words[2])


def _exit(g, middle, side):
    """The way through out on a bank (-1 : the valley's, 1 : the other one), on its line : the walls of the walker are the blocks, the
    terraces of a bank can be jumped down, not up (it does not jump) : its own blocks are the ones it can always walk to."""
    sx, sy = _start(g)
    dx, dy = middle[0] - sx, middle[1] - sy
    n = math.hypot(dx, dy) or 1
    x, y = round(middle[0] + side * dx / n * OUT), round(middle[1] + side * dy / n * OUT)
    # (A block free there : the nearest, a bank has its trees, its rims)
    for r in range(0, 5):
        for j in range(-r, r + 1):
            for i in range(-r, r + 1):
                if max(abs(i), abs(j)) == r and g.eval(f"Dev.reply((Map.blockFree({x + i}, {y + j}): string))") == "true":
                    return x + i, y + j
    return x, y


def _closed(g, middle):
    """Along the way through, from a bank to the other, a block is not free on foot (the obstacle, the water, the paper) : asked to the game, the
    blocks one by one (cheaper than a walk that looks everywhere for a way)."""
    (ax, ay), (bx, by) = _exit(g, middle, -1), _exit(g, middle, 1)
    steps = max(abs(bx - ax), abs(by - ay))
    blocks = {(round(ax + (bx - ax) * k / steps), round(ay + (by - ay) * k / steps)) for k in range(steps + 1)}
    # (Map.blockFree : free for a swimmer too, on the water ; the water closes a way on foot)
    free = lambda x, y: g.eval(f"Dev.reply((Map.blockFree({x}, {y}): string))") == "true"
    water = lambda x, y: g.eval(f"Dev.reply((Map.blockHasProperty(0, {x}, {y}, 1): string))") == "true"
    return any(not free(x, y) or water(x, y) for x, y in sorted(blocks))


def _bank(stone, middle, far=2):
    """A block on the bank of a stone, a little further from the paper."""
    dx, dy = stone[0] - middle[0], stone[1] - middle[1]
    n = math.hypot(dx, dy) or 1
    return round(stone[0] + dx / n * far), round(stone[1] + dy / n * far)


def _warp(g, x, y, seed=1):
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(400)
    # (Nothing wild around, the dice as given : what the case before left in this game does not change the walk)
    _scene(g, seed, quiet=True)


def _walk(g, x, y, middle=None):
    # (What happened on the way, a message on the block arrived at : closed first, or it holds the trainer)
    _quiet(g)
    # (Through the middle of the way : a way of 4 directions hugs the stairs of the walls of a diagonal way, and catches their corners)
    if middle is not None:
        got = g.eval(f"Dev.reply(Walker.to({middle[0]}, {middle[1]}))", timeout=120)
        if got != "arrived":
            return got
        _quiet(g)
    return g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=120)


def _talk(g, k, tints):
    """The stone of a crossing painted the season it needs (its one tint : as chosen at the stone, Levels/crossing.miniska paint)."""
    _stone(g, k, (tints & -tints).bit_length() - 1, tints)
    g.wait(1500)


def _paint(g, k, season):
    """The variable of the crossing (0 : none, 1 + a season), read again as the chunks come again."""
    g.set(f"passage_{k}", season)


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    t.data = _crossing(g)


def seasons(g, t):
    """The region in summer, in winter : the crossing keeps its own season (no bed, no ice)."""
    k, middle, a, b, tints = t.data
    _paint(g, k, 0)
    region = f"season_{middle[0] // 320}_{middle[1] // 320}"
    for season in (2, 4):
        g.set(region, season)
        _warp(g, *_exit(g, middle, -1))
        t.check(f"closed with the region in {'summer' if season == 2 else 'winter'}", _closed(g, middle))
    g.set(region, 0)


def painted(g, t):
    """Its stone painted its season (the tint known, a drop the first time ; its script, as talked to) : walked across, and back."""
    k, middle, a, b, tints = t.data
    season = tints.bit_length() - 1
    _paint(g, k, 0)
    _warp(g, *_exit(g, middle, -1))
    t.check("closed", _closed(g, middle))
    g.eval(f'Carnet.claim("teinte_{season}")\nBag.add({DROP_FIRST + season}, 1)\nDev.reply("")')
    _talk(g, k, tints)
    t.check("the stone painted its season", _num(g, f'Engine.variable("passage_{k}")') == season + 1, _num(g, f'Engine.variable("passage_{k}")'))
    got = _walk(g, *_exit(g, middle, 1), middle=middle)
    t.check("across", got == "arrived", got)
    # (From the other bank, set there : the end of a walk can leave the body against the corner of a wall)
    _warp(g, *_exit(g, middle, 1))
    back = _walk(g, *_exit(g, middle, -1), middle=middle)
    t.check("and back", back == "arrived", back)


def _through(season):
    """A crossing out of the valley : closed, then its stone painted (its tint known, a drop), walked across and back."""
    def play(g, t):
        # (A land behind a moat has no crossing out of the valley : its ford, tools/ford-walk ; the Pinceaux behind their miasm, the autumn)
        try:
            k, middle, a, b, _ = _crossing(g, 1 << season)
        except RuntimeError as e:
            return t.skip(f"{e} (a land behind its moat : tools/ford-walk)")
        _paint(g, k, 0)
        _warp(g, *_exit(g, middle, -1))
        t.check("closed", _closed(g, middle))
        g.eval(f'Carnet.claim("teinte_{season}")\nBag.add({DROP_FIRST + season}, 1)\nDev.reply("")')
        _warp(g, *_exit(g, middle, -1))
        _talk(g, k, 1 << season)
        t.check("its stone painted", _num(g, f'Engine.variable("passage_{k}")') == season + 1, _num(g, f'Engine.variable("passage_{k}")'))
        got = _walk(g, *_exit(g, middle, 1), middle=middle)
        t.check("across", got == "arrived", got)
        # (From the other bank, set there : the end of a walk can leave the body against the corner of a wall)
        _warp(g, *_exit(g, middle, 1))
        back = _walk(g, *_exit(g, middle, -1), middle=middle)
        t.check("and back", back == "arrived", back)
    play.__doc__ = _through.__doc__
    return play


rift = _through(0)
cliff = _through(3)
