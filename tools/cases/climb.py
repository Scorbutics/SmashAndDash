"""Climbing (GridMovementSystem::climb) : pushed against the face of the terrace above (its foot, its rim : the bits of the cliffs), the
trainer hops up onto it, one terrace at a time. save1 : a pit the walker once had no way out of (tools/pits), at (10061, 9844), its terrace
3 blocks north (10061, 9841)."""
from caselib import _quiet

SEEDS = 1


def _at(g):
    return tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())


def pit(g, t):
    """Out of the pit : up its face, north."""
    g.speed(4)
    g.warp("w_251_246", 21, 4)
    g.wait(600)
    _quiet(g)
    before = _at(g)
    g.press("w", 40)
    g.wait(800)
    t.check("in the pit", before == (10061, 9844), before)
    t.check("up the terrace", _at(g)[1] <= 9841 and bool(t.logs("Climb : up a terrace")), _at(g))
    t.shot("up")
