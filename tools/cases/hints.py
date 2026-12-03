"""The hints of the world (Levels/hints.miniska), never an arrow : a traveller of the roads tells the rumour of the nearest Etude not crossed
(where two lands meet, which way, about how far : Levels/people.miniska) ; the stone of a crossing tells what lies beyond it (its land, what
it holds) and the colour it waits for."""
from caselib import _quiet, _scene, VILLAGE

SEEDS = 1


def _talk(g, script, args, until):
    """A script as the action key starts it, its messages read until one has "until" (then the rest closed)."""
    quoted = ", ".join(f'"{a}"' for a in args)
    g.eval(f'Engine.script("./Levels/{script}.miniska", [{quoted}])\nDev.reply("")')
    for _ in range(40):
        g.wait(250)
        if g.talking():
            g.press("Return", 3)


def traveller(g, t):
    """A useful traveller far in the Beyond (nothing nearer to tell) : the rumours of the roads, one of them the nearest Etude."""
    g.speed(4)
    g.warp(*VILLAGE)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    # (The dice of a traveller choose its rumour among those of the roads : a few of them, the useful ones)
    for roll in (0, 2, 4, 6):
        _talk(g, "people", ["talk", "2", "12200", "9900", str(roll), "", "", ""], "Étude")
    _quiet(g)
    rumour = [line for line in t.logs("Dialog :") if "Étude" in line]
    t.check("the rumour of an Etude", bool(rumour) and ("vers" in rumour[0] or "près" in rumour[0]), rumour)
    t.check("never a number of steps", rumour and "pas d'ici" not in rumour[0].split("Étude")[-1], rumour)


def stone(g, t):
    """The stone of the first crossing out of the valley : what lies beyond, no season named."""
    g.speed(4)
    g.warp(*VILLAGE)
    g.wait(500)
    before = g.eval('Dev.reply((Engine.variable("passage_0"): string))')
    _talk(g, "crossing", ["use", "0", "15", "0"], "Au-delà")
    _quiet(g)
    told = [line for line in t.logs("Dialog :") if "Au-delà" in line or "Gravé" in line]
    t.check("what lies beyond", any("Au-delà" in line for line in told), told)
    t.check("no season engraved", not any("Gravé" in line for line in told), told)
    t.check("the colour it waits for", any("Elle attend la couleur" in line for line in t.logs("Dialog :")), t.logs("Dialog :")[-4:])
    g.set("passage_0", int(before))
