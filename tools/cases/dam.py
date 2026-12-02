"""The dam (Levels/dam.miniska, WorldStreamer::stageDam) : the crossing between the Racines and the Marees, closed ; from the bank of the
Racines its handwheel (their basin high), its stone painted spring, across the lilies to its crest ; there its stone painted summer, across
the bed of the Marees : done (open for good, the stroke trait_1_3), and back."""
import math

from caselib import _num, _quiet, _scene

RACINES, MAREES = 1, 3
SEEDS = 1


def _dam(g):
    """Its index, its middle, the stones of the bank of the Racines and of the Marees."""
    lines = open(f"{g.folder}/Saves/save1/World/borders.txt").read().split("\n")
    first = next(i for i, line in enumerate(lines) if line.startswith("crossings")) + 1
    for k, line in enumerate(lines[first:first + int(lines[first - 1].split()[1])]):
        a, b, ax, ay, sax, say, sbx, sby = map(int, line.split()[:8])
        if {a, b} == {RACINES, MAREES}:
            stones = {a: (sax, say), b: (sbx, sby)}
            return k, (ax, ay), stones[RACINES], stones[MAREES]
    raise RuntimeError("no dam")


def _free(g, x, y):
    for r in range(0, 5):
        for j in range(-r, r + 1):
            for i in range(-r, r + 1):
                if max(abs(i), abs(j)) == r and g.eval(f"Dev.reply((Map.blockFree({x + i}, {y + j}): string))") == "true" \
                        and g.eval(f"Dev.reply((Map.blockHasProperty(0, {x + i}, {y + j}, 1): string))") == "false":
                    return x + i, y + j
    return x, y


def _end(g, middle, stone, other):
    """The bank of a stone, on the way through : beyond its end (the way runs from a stone to the other)."""
    dx, dy = stone[0] - other[0], stone[1] - other[1]
    n = math.hypot(dx, dy) or 1
    return _free(g, round(middle[0] + dx / n * 11), round(middle[1] + dy / n * 11))


def _warp(g, x, y, seed=1):
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(400)
    _scene(g, seed)


def _walk(g, x, y):
    # (Along the water, the trainer brushes it : the message of the surf, once a game (Levels/surf.miniska told), holds it ; closed, on)
    for _ in range(3):
        _quiet(g)
        got = g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=120)
        if got == "arrived" or not g.talking():
            break
    _quiet(g)
    return got


def _use(g, x, y):
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.use({x}, {y}, -1))", timeout=120)
    _quiet(g)
    return got


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    k, middle, racines, marees = _dam(g)
    for name in (f"passage_{k}", f"barrage_{k}", f"barrage_{k}_fini", f"barrage_{k}_depuis"):
        g.set(name, 0)
    g.eval('Carnet.claim("teinte_0")\nCarnet.claim("teinte_1")\nBag.add(7, 1)\nBag.add(8, 1)\nDev.reply("")')
    t.data = k, middle, racines, marees


def crossed(g, t):
    """Closed ; the handwheel, spring, the lilies to the crest ; summer there, the bed to the bank of the Marees : done ; and back."""
    k, middle, racines, marees = t.data
    start, goal = _end(g, middle, racines, marees), _end(g, middle, marees, racines)
    _warp(g, *start)
    t.check("closed", _walk(g, *goal) != "arrived")
    _warp(g, *start)
    _use(g, racines[0] + 1, racines[1])
    t.check("the basin of the Racines high", _num(g, f'Engine.variable("barrage_{k}")') == 1)
    _use(g, *racines)
    t.check("the stone painted spring", _num(g, f'Engine.variable("passage_{k}")') == 1)
    # (The crest : its deck around its stone, the nearest free block on foot ; from the end of the way, as who comes from the bank)
    crest = _free(g, *middle)
    _warp(g, *start)
    t.check("across the lilies to the crest", _walk(g, *crest) == "arrived", crest)
    _use(g, *middle)
    t.check("the stone of the crest painted summer", _num(g, f'Engine.variable("passage_{k}")') == 2)
    t.check("across the bed", _walk(g, *goal) == "arrived")
    t.check("done", _num(g, f'Engine.variable("barrage_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_1_3"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _walk(g, *start) == "arrived")
