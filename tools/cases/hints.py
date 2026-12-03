"""The hints of the world (Levels/hints.miniska), never an arrow : a sign tells the rumour of the nearest Etude not crossed (where two lands
meet, which way, about how far) ; the stone of a crossing tells what lies beyond it (its land, what it holds), never the season it needs."""
from caselib import _quiet, _scene

SEEDS = 1


def _talk(g, script, args, until):
    """A script as the action key starts it, its messages read until one has "until" (then the rest closed)."""
    quoted = ", ".join(f'"{a}"' for a in args)
    g.eval(f'Engine.script("./Levels/{script}.miniska", [{quoted}])\nDev.reply("")')
    for _ in range(40):
        g.wait(250)
        if g.talking():
            g.press("Return", 3)


def sign(g, t):
    g.speed(4)
    g.warp("w_253_247", 20, 20)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    _talk(g, "sign", ["Bourg Clair"], "Étude")
    _quiet(g)
    rumour = [line for line in t.logs("Dialog :") if "Étude" in line]
    t.check("the rumour of an Etude", bool(rumour) and ("vers" in rumour[0] or "près" in rumour[0]), rumour)
    t.check("never a number of steps", rumour and "pas d'ici" not in rumour[0].split("Étude")[-1], rumour)


def stone(g, t):
    """The stone of the first crossing out of the valley : what lies beyond, no season named."""
    g.speed(4)
    g.warp("w_253_247", 20, 20)
    g.wait(500)
    before = g.eval('Dev.reply((Engine.variable("passage_0"): string))')
    _talk(g, "crossing", ["use", "0", "15", "0"], "Au-delà")
    _quiet(g)
    told = [line for line in t.logs("Dialog :") if "Au-delà" in line or "Gravé" in line]
    t.check("what lies beyond", any("Au-delà" in line for line in told), told)
    t.check("no season engraved", not any("Gravé" in line for line in told), told)
    g.set("passage_0", int(before))
