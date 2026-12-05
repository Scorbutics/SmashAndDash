"""The peaks (World/Dungeon/Places peaks, Levels/peak.miniska ; the ability Climb) : save1's peak of the Racines (tools/spots.py peak, peak_climb) :
always in winter ; the palette not refilled there ; a terrace of its slopes not climbed without the crampons (the ice told), climbed with them ;
its summit's cairn, once."""
import spots
from caselib import FIRE, PLACE, S, _quiet, _scene, _team

SEEDS = 1
Crampons = 51


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [tuple(S["peak"]), tuple(S["peak_climb"]), tuple(S["beyond_summit"])]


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


Beyond = 5


def beyond(g, t):
    """A peak of the Beyond (save1's, the square of the start ; an end-game zone) : the snows ; its blizzard takes the paint, told as the trainer
    steps on it ; its cairn guarded by a boss (the battle played by the AI of the warm game), beaten : 3 drops of each season, 3000 coins, the view."""
    g.speed(10)
    x, y = S["beyond_summit"]
    g.eval(f"Bag.add({Crampons}, 1)\nDev.reply(\"\")")
    # (Off the peak first : its blizzard is told as the trainer steps on it, a warm game may be there already)
    g.warp(*PLACE)
    g.wait(300)
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40 + 1)
    g.wait(500)
    told = [line for line in t.logs("Dialog :") if "blizzard" in line]
    _scene(g, t.seed, quiet=True)
    t.check("the snows", g.eval(f"Dev.reply((Map.biome({x}, {y}): string))") == "2")
    zone = int(g.eval("Dev.reply((Map.zoneLevel(): string))"))
    g.eval("Character.setEndurance(500)\nDev.reply(\"\")")
    g.wait(6000)
    level = int(g.eval("Dev.reply(Character.endurance())").split()[0])
    # (The palette does not refill on a peak : whatever went is the blizzard, at whatever speed the game ran)
    t.check("its blizzard : the paint goes, told", level < 500 and bool(told), (level, told))
    name = f"sommet_{x}_{y}"
    if g.eval(f'Dev.reply((Carnet.claimed("{name}"): string))') == "true":
        return t.check("its view taken before, in this warm game", True)
    # (Its own team, healed : a warm game may have left another one, weak against the ice, or K.O.)
    _team(g, FIRE, level=90)
    drops = int(g.eval("Dev.reply((Bag.count(7)): string)"))
    g.eval(f'Engine.script("./Levels/peak.miniska", ["use", "place", "{x}", "{y}", "{Beyond}", "{zone}"])\nDev.reply("")')
    for _ in range(90):
        g.wait(1000)
        _quiet(g)
        if g.eval(f'Dev.reply((Carnet.claimed("gardien_{name}"): string))') == "true":
            break
    g.wait(300)
    _quiet(g)
    t.check("its guardian beaten : the drops of the seasons, the view", int(g.eval("Dev.reply((Bag.count(7)): string)")) == drops + 3
            and g.eval(f'Dev.reply((Carnet.claimed("{name}"): string))') == "true")
    # (Then the legend of the snows on its cairn as it is talked to again, the team healed : Artikodin, once in the game, Levels/peak.miniska legend)
    _team(g, FIRE, level=90)
    g.eval(f'Engine.script("./Levels/peak.miniska", ["use", "place", "{x}", "{y}", "{Beyond}", "{zone}"])\nDev.reply("")')
    for _ in range(90):
        if g.eval('Dev.reply((Carnet.claimed("artikodin"): string))') == "true":
            break
        g.wait(1000)
        _quiet(g)
    t.check("then Artikodin on its cairn, met", g.eval('Dev.reply((Carnet.claimed("artikodin"): string))') == "true", t.logs("Wild pokemon 144") or t.logs("Battle : the side"))
