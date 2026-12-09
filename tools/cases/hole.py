"""The blank holes (World/Dungeon/Places hole, Levels/hole.miniska) : the blank hole of save1 nearest its start (tools/spots.py hole). In
it : the place is the hole (Map.place 4), the brush paints nothing ; its heart, fought with no way to flee, beaten : cleared (tache_<x>_<y>),
its colours back, a drop of each season."""
from caselib import SPARK, _num, _quiet, _scene, _team, S

SEEDS = 1
X, Y = S["hole"]
NAME = f"tache_{X}_{Y}"


def heart(g, t):
    g.speed(4)
    g.set(NAME, 0)
    _team(g, SPARK, SPARK, SPARK, level=80)
    g.warp(f"w_{X // 40}_{(Y + 6) // 40}", X % 40, (Y + 6) % 40)
    g.wait(900)
    _scene(g, t.seed, quiet=True)
    t.check("in a blank hole", _num(g, "Map.place()") == 4, _num(g, "Map.place()"))
    g.wait(1500)
    t.check("the brush paints nothing", g.eval(f"Dev.reply((Map.paintedAt({X}, {Y + 6}): string))") == "false")
    t.check("its heart", g.eval(f'Dev.reply((Engine.exists(Engine.entity("{NAME}")): string))') == "true")
    t.shot("hole")
    drops = _num(g, "Bag.count(7)")
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.use({X}, {Y}, -1))", timeout=180)
    _quiet(g)
    g.wait(1500)
    _quiet(g)
    t.check("fought, no fleeing", bool(t.logs("Battle : ")) and not t.logs("fled"), got)
    t.check("cleared", _num(g, f'Engine.variable("{NAME}")') == 1 and _num(g, "Bag.count(7)") == drops + 1, (_num(g, f'Engine.variable("{NAME}")'), _num(g, "Bag.count(7)")))
    t.check("no more a hole", _num(g, "Map.place()") != 4)
    t.shot("cleared")
    g.set(NAME, 0)
