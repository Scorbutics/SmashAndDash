"""The way home (Levels/home.miniska) : free, from anywhere, from the menu of the trainer (its options, the last row) : out of the pit of save1
that tools/pits found (w_246_259 : a notch, a cliff on three sides, a rock on the fourth), back in front of the workshop of the start village."""
from caselib import _num, _quiet, _scene

PIT = (9879, 10387)


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [PIT]


def _home(g):
    """In front of the door of the workshop : its map, its block (Map.homeMap)."""
    name = g.eval("Dev.reply(Map.homeMap())")
    return name, _num(g, "Map.homeX()"), _num(g, "Map.homeY()")


def out_of_a_pit(g, t):
    """Trapped in the pit : the menu, the options, the way home, yes : in front of the workshop."""
    g.warp(f"w_{PIT[0] // 40}_{PIT[1] // 40}", PIT[0] % 40, PIT[1] % 40)
    g.wait(400)
    _scene(g, t.seed)
    name, x, y = _home(g)
    t.check("a way home", name != "", name)
    # The menu (Tab), its tab of the options (the fourth), its last row (after the 5 settings), yes
    g.press("Tab", 3)
    g.wait(400)
    for key, times in (("S", 3), ("D", 1), ("S", 5)):
        for _ in range(times):
            g.press(key, 3)
            g.wait(150)
    g.press("Return", 3)
    for _ in range(20):
        g.wait(300)
        if g.talking():
            g.press("Return", 3)
        elif g.where()[2] == name:
            break
    _quiet(g)
    at = g.where()
    t.check("in front of the workshop", at[2] == name, (at, name, x, y))
