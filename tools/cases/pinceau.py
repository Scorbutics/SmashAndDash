"""The Pinceau des saisons (Levels/season.miniska ; Data/Items/52) : on the open field, a season known with its drop painted (the region takes it, the
drop spent), the season already there refused ; on save1's peak of the Racines, refused (its winter stays)."""
import spots
from caselib import PLACE, S, _quiet, _scene

SEEDS = 1
Drops = 7


def _warm_blocks(g):
    return [tuple(S["peak"])]


def _season(g):
    return int(g.eval("Dev.reply((Map.season(): string))"))


def _refused(g, season):
    return g.eval(f'Seasons = import "wd:Levels/season"\nDev.reply(Seasons.refused({season}))')


def _paint(g, season):
    """Painted as from the bag (tools/agent/paint.miniska, apart : its message closed here)."""
    g.eval(f'Engine.script("./tools/agent/paint.miniska", ["{season}"])\nDev.reply("")')
    g.wait(1200)
    _quiet(g)


def paint(g, t):
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    g.eval("".join(f'Carnet.claim("teinte_{s}")\nBag.add({Drops + s}, 1)\n' for s in range(4)) + 'Dev.reply("")')
    here = _season(g)
    other = (here + 1) % 4
    drops = int(g.eval(f"Dev.reply((Bag.count({Drops + other}): string))"))
    got = _refused(g, other)
    _paint(g, other)
    t.check("painted : the region takes it, its drop spent", got == "" and _season(g) == other
            and int(g.eval(f"Dev.reply((Bag.count({Drops + other}): string))")) == drops - 1, (got, _season(g)))
    t.check("the season already there : refused", _refused(g, other) != "")
    # (Back as it was, for the other cases of this warm game)
    _paint(g, here)


def peak(g, t):
    g.speed(10)
    # (Its region in winter, as its maps are entered : the Pinceau does not take it away)
    x, y = S["peak_climb"]
    g.set(f"season_{x // 320}_{y // 320}", 4)
    g.warp(*spots.at(S["peak_climb"]))
    g.wait(600)
    _quiet(g)
    g.eval("".join(f'Carnet.claim("teinte_{s}")\nBag.add({Drops + s}, 1)\n' for s in range(4)) + 'Dev.reply("")')
    got = _refused(g, 0)
    _paint(g, 0)
    t.check("a peak keeps its winter", "pic" in got and _season(g) == 3, (got, _season(g)))
