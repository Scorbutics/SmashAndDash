"""Climbing (GridMovementSystem::climb) : pushed against the face of the terrace above (its foot, its rim : the bits of the cliffs), the
trainer hops up onto it, one terrace at a time. save1 : at the foot of a terrace, climbed north (tools/spots.py pit)."""
import spots
from caselib import S, _quiet

SEEDS = 1
X, Y = S["pit"]


def _at(g):
    return tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())


def pit(g, t):
    """Out of the pit : up its face, north."""
    g.speed(4)
    g.warp(*spots.at(S["pit"]))
    g.wait(600)
    _quiet(g)
    before = _at(g)
    g.press("w", 40)
    g.wait(800)
    t.check("in the pit", before == (X, Y), before)
    t.check("up the terrace", _at(g)[1] <= Y - 3 and bool(t.logs("Climb : up a terrace")), _at(g))
    t.shot("up")
