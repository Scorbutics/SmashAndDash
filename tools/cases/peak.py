"""The peaks (World/Dungeon/Places peaks, Levels/peak.miniska ; the ability Climb) : save1's peak of the Racines (tools/spots.py peak, peak_climb) :
always in winter ; the palette not refilled there ; a terrace of its slopes not climbed without the crampons (the ice told), climbed with them ;
its summit's cairn, once."""
import spots
from sadlib import name as species_name
from caselib import SP, FIRE, PLACE, S, _quiet, _scene, _team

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
    # (Its region in winter : a peak lives the seasons of its region, read as its maps are entered)
    g.set(f"season_{x // 320}_{y // 320}", 4)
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
    # (Then the legend of the snows on its cairn as it is talked to again, the team healed : the legend, once in the game, Levels/peak.miniska legend)
    _team(g, FIRE, level=90)
    g.eval(f'Engine.script("./Levels/peak.miniska", ["use", "place", "{x}", "{y}", "{Beyond}", "{zone}"])\nDev.reply("")')
    for _ in range(90):
        if t.logs(f"Un {species_name(SP['SNOW_LEGEND'])} sauvage") and not g.fighting():
            break
        g.wait(1000)
        _quiet(g)
    _quiet(g)
    # (Met : its fight played to its end ; won or lost, the dice of the fight say : lost, it waits on its cairn)
    t.check("then the legend on its cairn, its fight", bool(t.logs(f"Un {species_name(SP['SNOW_LEGEND'])} sauvage")) and bool(t.logs("Battle : the side")), t.logs("Battle : the side"))


def ice(g, t):
    """The massif of a peak of the Beyond : its ice slides (the trainer goes on once the key is let go), its ground does not (WorldStreamer
    footingAt, GridMovementSystem IceAccel, IceDecel)."""
    g.speed(10)
    sx, sy = S["beyond_summit"]
    g.warp(f"w_{sx // 40}_{sy // 40}", sx % 40, sy % 40 + 1)
    _quiet(g)
    run = g.eval(f'best = ""\nfor(y = {sy - 60}\n y < {sy + 60}\n y = y + 1) do\nfor(x = {sx - 60}\n x < {sx + 60}\n x = x + 1) do\n'
                 'if best == "" && Map.footing(x, y) == 1\nk = 0\nwhile k < 14 && Map.footing(x + k, y) == 1 && Map.blockFree(x + k, y) do\nk = k + 1\nend\n'
                 'if k >= 14\nbest = (x: string) + " " + (y: string)\nend\nend\nend\nend\nDev.reply(best)')
    t.check("a run of its ice", bool(run))
    if not run:
        return
    x, y = (int(v) for v in run.split())
    column = lambda: int(g.eval('Dev.reply((Map.blockX(Engine.entity("trainer")): string))'))

    def slide(block):
        g.warp(f"w_{block[0] // 40}_{block[1] // 40}", block[0] % 40, block[1] % 40)
        _scene(g, t.seed, quiet=True)
        g.press("D", 30)
        released = column()
        g.wait(2000)
        return column() - released

    on_ice = slide((x, y))
    t.check("on its ice, let go : it slides on", on_ice >= 2, on_ice)
    on_ground = slide(tuple(S["place"]))
    t.check("on the ground, let go : it stops", on_ground <= 1, on_ground)


def cave(g, t):
    """The ice cave of the massif of the Beyond (World/Dungeon/DungeonFiles IceSiteOf) : its crevasse near the summit, its rooms of ice that
    slide (WorldState::footing : the frozen lake's ice of its chipset). Played on foot : tools/dungeon-play <run> --id w_glace_<rx>_<ry>."""
    _cave(g, t, S["beyond_summit"])


def land_cave(g, t):
    """The ice cave of the peak of a land (its kind the snow built in, PeakKind cave : Places::iceCaveAt) : the same, near its summit."""
    _cave(g, t, S["peak"])


def _cave(g, t, summit):
    import glob
    import os
    g.speed(10)
    sx, sy = summit
    g.warp(f"w_{sx // 40}_{sy // 40}", sx % 40, sy % 40 + 1)
    _quiet(g)
    world = glob.glob(f"{g.folder}/Saves/*/World")[0]
    rx, ry = sx // 320, sy // 320
    path = f"{world}/w_glace_{rx}_{ry}.landmark"
    t.check("its crevasse, near the summit", os.path.exists(path))
    if not os.path.exists(path):
        return
    cx, cy = (int(v) for v in open(path).read().split())
    t.check("within 40 blocks of the summit", abs(cx - sx) + abs(cy - sy) <= 80, (cx, cy, sx, sy))
    # (Half of its fight rooms are ice : on one of its floors)
    found, floor = "", 0
    for floor in range(len(glob.glob(f"{world}/w_glace_{rx}_{ry}_[0-9]"))):
        g.warp(f"w_glace_{rx}_{ry}_{floor}", 42, 26)
        found = g.eval('r = ""\nfor(y = 0\n y < 39\n y = y + 1) do\nfor(x = 0\n x < 68\n x = x + 1) do\n'
                       'if r == "" && Map.footing(x, y) == 1 && Map.footing(x, y + 6) == 1 && Map.blockFree(x, y + 6)\nr = (x: string) + " " + (y: string)\nend\nend\nend\nDev.reply(r)')
        if found:
            break
    t.check("its rooms of ice", bool(found))
    if not found:
        return
    x, y = (int(v) for v in found.split())
    g.warp(f"w_glace_{rx}_{ry}_{floor}", x, y)
    g.wait(300)
    row = lambda: int(g.eval('Dev.reply((Map.blockY(Engine.entity("trainer")): string))'))
    g.press("S", 25)
    released = row()
    g.wait(2000)
    t.check("its ice, let go : it slides on", row() - released >= 2, (released, row()))


def crevasse(g, t):
    """A crevasse of the massif of the Beyond (WorldStreamer::crevasseAt : a crack drawn in its snow) : walked onto, the snow gives way, the
    trainer lands in the first floor of its ice cave (Levels/crevasse.miniska, <cave>.entry)."""
    _crevasse(g, t, S["beyond_summit"])


def land_crevasse(g, t):
    """A crevasse of the peak of a land : the same, into its own ice cave."""
    _crevasse(g, t, S["peak"])


def _crevasse(g, t, summit):
    g.speed(10)
    sx, sy = summit
    g.warp(f"w_{sx // 40}_{sy // 40}", sx % 40, sy % 40 + 1)
    _quiet(g)
    found = g.eval(f'r = ""\nfor(y = {sy - 60}\n y < {sy + 60}\n y = y + 1) do\nfor(x = {sx - 60}\n x < {sx + 60}\n x = x + 1) do\n'
                   'if r == "" && Map.footing(x, y) == 3 && Map.blockFree(x, y + 1) && Map.blockFree(x, y + 2) && Map.footing(x, y + 1) == 0\n'
                   'r = (x: string) + " " + (y: string)\nend\nend\nend\nDev.reply(r)')
    t.check("its crevasses", bool(found))
    if not found:
        return
    x, y = (int(v) for v in found.split())
    g.warp(f"w_{x // 40}_{(y + 2) // 40}", x % 40, (y + 2) % 40)
    _scene(g, t.seed, quiet=True)
    g.press("W", 40)
    _quiet(g)
    g.wait(500)
    t.check("walked onto, it falls into its ice cave", g.where()[2].startswith(f"w_glace_{sx // 320}_{sy // 320}_"), g.where())
