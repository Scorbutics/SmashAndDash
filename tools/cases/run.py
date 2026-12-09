"""The run (WorldState::trainerRuns) : earned at the first Croquis, then always (a new region, little painted, too). Running is loud
(Data/Battle/encounters heard, WorldState::heardFar) : in a zone well above the team, the wild chromis see a running trainer from farther."""
import spots
from caselib import RAT, ROOM, _num, _quiet, _scene, _team, S

SEEDS = 1


def _runs(g):
    return g.eval("Dev.reply((Character.runs(): string))") == "true"


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    g.eval('Character.give("run")\nDev.reply("")')


def regions(g, t):
    """A new region, little painted : it runs ; a room : it runs."""
    for k in range(3, 31):
        g.warp(f"w_{S['start'][0] // 40 + 8 * k}_{S['start'][1] // 40 + 8 * (k % 5)}", 20, 20)
        g.wait(600)
        _quiet(g)
        if _num(g, "Map.painted()") < 10:
            break
    t.check("a new region, little painted : it runs", _runs(g), _num(g, "Map.painted()"))
    g.warp(*ROOM)
    g.wait(400)
    t.check("in a room : it runs", _runs(g))


def loud(g, t):
    """A team far below its zone, the trainer running there : heard from farther (the log of WorldState::refreshHeard) ; walking : not."""
    _team(g, RAT, level=2)
    g.warp(*spots.at(S["farther"]))
    g.wait(800)
    _scene(g, t.seed, quiet=True)
    g.eval('Character.setMovement(Engine.entity("trainer"), "walk")\nDev.reply("")')
    for key in ("d", "a"):
        g.press(key, 12)
    t.check("walking : not heard farther", not t.logs("Run : the trainer runs"))
    # (A full palette : a case before, in this warm game, may have left it empty, a peak, a blizzard)
    g.eval('Character.setEndurance(10000)\nCharacter.setMovement(Engine.entity("trainer"), "run")\nDev.reply("")')
    for key in ("d", "a", "d"):
        g.press(key, 12)
    t.check("running far below its zone : heard farther", bool(t.logs("Run : the trainer runs")))
    g.eval('Character.setMovement(Engine.entity("trainer"), "walk")\nDev.reply("")')
