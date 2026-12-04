"""The peaks (World/Dungeon/Places peaks, Levels/peak.miniska ; the ability Climb) : save1's peak of the Racines (tools/spots.py peak, peak_climb) :
always in winter ; the palette not refilled there ; a terrace of its slopes not climbed without the crampons (the ice told), climbed with them ;
its summit's cairn, once."""
import spots
from caselib import S, _quiet

SEEDS = 1
Crampons = 51


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [tuple(S["peak"]), tuple(S["peak_climb"])]


def _at(g):
    return tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())


def climb(g, t):
    """Winter ; no crampons : the terrace not climbed, the ice told ; the crampons : climbed ; the palette not refilled on the way."""
    g.speed(4)
    x, y = S["peak_climb"]
    g.eval(f"Bag.remove({Crampons}, Bag.count({Crampons}))\nDev.reply(\"\")")
    g.warp(*spots.at(S["peak_climb"]))
    g.wait(600)
    _quiet(g)
    t.check("winter on the peak", g.eval("Dev.reply((Map.season(): string))") == "3")
    g.eval("Character.setEndurance(500)\nDev.reply(\"\")")
    g.eval('Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
    g.press("w", 40)
    g.wait(900)
    told = [line for line in t.logs("Dialog :") if "crampons" in line]
    _quiet(g)
    t.check("no crampons : not climbed, the ice told", _at(g)[1] > y - 3 and bool(t.logs("Climb : refused, the ice")) and bool(told), (_at(g), told))
    g.eval(f"Bag.add({Crampons}, 1)\nDev.reply(\"\")")
    g.warp(*spots.at(S["peak_climb"]))
    g.wait(600)
    g.eval("Character.setEndurance(250)\nDev.reply(\"\")")
    g.eval('Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
    g.press("w", 40)
    g.wait(900)
    t.check("the crampons : climbed", _at(g)[1] <= y - 3, _at(g))
    g.wait(3000)
    level = int(g.eval("Dev.reply(Character.endurance())").split()[0])
    t.check("the cold : the palette not refilled", level <= 150, level)


def summit(g, t):
    """Its cairn : the view once (frost colours), then only the wind."""
    g.speed(10)
    x, y = S["peak"]
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40 + 3)
    g.wait(500)
    _quiet(g)
    land = 1
    fresh = g.eval(f'Dev.reply((Carnet.claimed("sommet_{land}"): string))') == "false"
    frost = int(g.eval("Dev.reply((Bag.count(23)): string)"))
    found = g.eval(f'Dev.reply((Engine.exists(Engine.entity("sommet_{land}")): string))') == "true"
    t.check("its cairn", found)
    if not found:
        return
    cx, cy = (int(v) for v in g.eval(f'e = Engine.entity("sommet_{land}")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split())
    # (Right below it : walked on, the generator keeps it so ; not a terrace lower, climbed with crampons only)
    g.warp(f"w_{cx // 40}_{cy // 40}", cx % 40, cy % 40 + 1)
    g.wait(400)
    g.eval(f"Dev.reply(Walker.use({cx}, {cy}, -1))", timeout=120)
    _quiet(g)
    t.check("the view, once", int(g.eval("Dev.reply((Bag.count(23)): string)")) == frost + (3 if fresh else 0))
