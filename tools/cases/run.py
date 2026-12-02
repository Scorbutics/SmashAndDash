"""The run (WorldState::trainerRuns) : earned at the first Croquis, then outdoors only in a region painted at least 10 % (WorldState::RunShare) :
a new region is crossed at a walk ; in a room, always."""
from caselib import ROOM, _num, _quiet, _scene

SEEDS = 1


def _runs(g):
    return g.eval("Dev.reply((Character.runs(): string))") == "true"


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    g.eval('Character.give("run")\nDev.reply("")')
    # (A region little painted : the first of these, east of the start, in the world (512 chunks) ; what is painted is kept in a game kept
    # warm, the next one then)
    for k in range(3, 31):
        g.warp(f"w_{253 + 8 * k}_{247 + 8 * (k % 5)}", 20, 20)
        g.wait(600)
        _quiet(g)
        if _num(g, "Map.painted()") < 10:
            return


def regions(g, t):
    """A new region : walked ; painted enough : run ; a room : run."""
    share = _num(g, "Map.painted()")
    t.check("a new region, little painted", share < 10, share)
    t.check("crossed at a walk", not _runs(g))
    g.eval('Map.paint(0)\nDev.reply("")')
    g.wait(1500)
    t.check("painted : it runs", _runs(g), _num(g, "Map.painted()"))
    g.warp(*ROOM)
    g.wait(400)
    t.check("in a room : it runs", _runs(g))
