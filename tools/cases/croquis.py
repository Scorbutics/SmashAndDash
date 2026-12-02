"""The first Croquis, "la passerelle" (World/Dungeon/Croquis, Levels/croquis.miniska, Levels/croquis_room.miniska) : its room as at the start
(a stroke, the bridges sketched, the pot there), its gaps hold, solved in its order (the pot first), a wrong order started again. The trainer
walked by the game (Walker), the easels talked to."""
from caselib import _quiet, _scene

# The room : where it is entered, the easels of the bridges A, B, C, the pot, the canvas (World/Dungeon/Croquis Plan)
START = (8, 10)
EASELS = {0: (7, 10), 1: (9, 4), 2: (9, 8)}
POT = (2, 9)
CANVAS = (13, 3)


def _state(g):
    return g.eval('Dev.reply((Engine.variable("croquis_traits"): string) + " " + (Engine.variable("croquis_pont_0"): string) + (Engine.variable("croquis_pont_1"): string)'
                  ' + (Engine.variable("croquis_pont_2"): string) + " " + (Engine.variable("croquis_pot"): string))')


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    # As at the start : a stroke, the bridges sketched, the pot there ; in the room, at its door
    for name, value in (("croquis_traits", 1), ("croquis_pot", 0), ("croquis_pont_0", 0), ("croquis_pont_1", 0), ("croquis_pont_2", 0)):
        g.set(name, value)
    g.warp("w_croquis", *START)
    g.wait(400)
    _quiet(g)


def _use(g, at):
    reply = g.eval(f"Dev.reply(Walker.use({at[0]}, {at[1]}, -1))", timeout=120)
    _quiet(g)
    return reply


def gaps_hold(g, t):
    """Nothing painted : no way to the island of the pot, nor to the canvas."""
    t.check("the island out of reach", g.eval(f"Dev.reply(Walker.to({POT[0] + 1}, {POT[1]}))", timeout=120) != "arrived")
    _quiet(g)
    g.warp("w_croquis", *START)
    g.wait(300)
    t.check("the canvas out of reach", g.eval(f"Dev.reply(Walker.to({CANVAS[0]}, {CANVAS[1] + 1}))", timeout=120) != "arrived")


def solved(g, t):
    """The bridge to the pot, the pot (two strokes), the two bridges to the canvas, the canvas : finished, the trainer runs."""
    for at, wanted in ((EASELS[0], "0 100 0"), (POT, "2 100 1"), (EASELS[2], "1 101 1"), (EASELS[1], "0 111 1")):
        _use(g, at)
        t.check(f"after {at}", _state(g) == wanted, (_state(g), wanted))
    t.check("the canvas reached", _use(g, CANVAS) == "done")
    t.check("finished, the run given", g.eval('Dev.reply((Carnet.claimed("croquis_1"): string) + " " + (Carnet.claimed("course"): string))') == "true true")


def wrong_order(g, t):
    """The bridge to the canvas first : no stroke left for the next one ; its easel starts it again (all as at the start, at the door)."""
    _use(g, EASELS[2])
    t.check("painted, no stroke left", _state(g) == "0 001 0", _state(g))
    _use(g, EASELS[1])
    t.check("started again", _state(g) == "1 000 0", _state(g))
    t.check("at the door", g.where()[:2] == START, g.where())
