"""The neutral structures (Levels/outpost.miniska, Levels/camp.miniska ; where they stand : tools/route-lab show <seed>) : an outpost and a camp put on
the open field. The outpost's crate : the material of its land and fibre, once, its map painting where its small dungeons are. The camp's canvas :
noted without its pigment, finished with it, a dab more on the palette."""
from caselib import PLACE, S, _quiet, _scene
from sadlib import land_key

SEEDS = 1


def _warm_blocks(g):
    # (The valley's places : their regions written in the save the warm games start from)
    return [tuple(S["valley"][what]) for what in ("outpost", "camp", "lookout")]


def _put(g, script, args):
    g.eval(f'Engine.script("./Levels/{script}.miniska", [{", ".join(chr(34) + str(a) + chr(34) for a in args)}])\nDev.reply("")')


def _use(g, x, y):
    from sadlib import Failure
    got = g.eval(f'Dev.reply(Walker.use({x}, {y}, -1))', timeout=120)
    _quiet(g)
    # (Not reached : what stands in the way says why, not the crate)
    if not got.startswith("done"):
        raise Failure(f"Walker.use {x} {y} : {got} ; walls around : " + g.script("tools/agent/walls.miniska", "11", "9", str(x - 5), str(y - 4)))
    return got


def _num(g, expression):
    return int(g.eval(f'Dev.reply(({expression}): string)'))


def _origin(g):
    cx, cy = (int(v) for v in PLACE[0].split("_")[1:3])
    return cx * 40 + PLACE[1], cy * 40 + PLACE[2]


def outpost(g, t):
    """Its crate once : 2 of the material of its land (the Marees : pearls), 3 fibres, the places of its small dungeons painted."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    x, y = _origin(g)
    x, y = x - 4, y - 3
    # (Its land : the Marees ; its small dungeons, far : 60 blocks away)
    fresh = g.eval('Dev.reply((Carnet.claimed("poste_marees"): string))') == "false"
    _put(g, "outpost", ["place", x, y, 3, x + 60, y, x, y + 60])
    pearls, fibres = _num(g, "Bag.count(13)"), _num(g, "Bag.count(20)")
    _use(g, x, y)
    got = (_num(g, "Bag.count(13)") - pearls, _num(g, "Bag.count(20)") - fibres)
    t.check("its crate", got == ((2, 3) if fresh else (0, 0)), got)
    if fresh:
        t.check("its map painted", g.eval(f'Dev.reply((Map.paintedAt({x + 60}, {y}): string) + (Map.paintedAt({x}, {y + 60}): string))') == "truetrue")
    _use(g, x, y)
    t.check("once", _num(g, "Bag.count(13)") - pearls == (2 if fresh else 0))


def camp(g, t):
    """Without the pigment of its ground : noted, nothing more ; with it : the canvas finished, the pigment spent, a dab more."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    x, y = _origin(g)
    x, y = x + 4, y - 3
    land = 2
    if g.eval(f'Dev.reply((Carnet.claimed("palette_{land_key(g, land)}"): string))') == "true":
        t.check("finished before, in this warm game", True)
        return
    _put(g, "camp", ["place", x, y, land])
    for item in range(21, 25):
        g.eval(f'Bag.remove({item}, Bag.count({item}))\nDev.reply("")')
    dabs = int(g.eval('Dev.reply(Character.endurance())').split()[1])
    _use(g, x, y)
    t.check("without its pigment : not finished", g.eval(f'Dev.reply((Carnet.claimed("palette_{land_key(g, land)}"): string))') == "false")
    for item in range(21, 25):
        g.eval(f'Bag.add({item}, 1)\nDev.reply("")')
    _use(g, x, y)
    g.wait(300)
    t.check("finished : a dab more", g.eval(f'Dev.reply((Carnet.claimed("palette_{land_key(g, land)}"): string))') == "true"
            and int(g.eval('Dev.reply(Character.endurance())').split()[1]) == dabs + 1)
    t.check("its pigment spent", sum(_num(g, f"Bag.count({i})") for i in range(21, 25)) == 3)


def valley(g, t):
    """The valley's (World/Dungeon/Places valleyNeutrals, DungeonFiles ValleySiteOf) : its small dungeon, the first Croquis' light at its door ;
    its outpost's crate (raw pigment, fibre, its map), its lookout tower open to all (its view), its camp's canvas (a dab more)."""
    import glob
    import os
    g.speed(10)
    world = glob.glob(f"{g.folder}/Saves/*/World")[0]

    def at(name):
        path = f"{world}/{name}.landmark"
        return tuple(int(v) for v in open(path).read().split()) if os.path.exists(path) else None

    door = at("w_atelier_petit_80")
    t.check("its small dungeon", door is not None)
    t.check("the first Croquis' light at its door", at("w_croquis") == door, (at("w_croquis"), door))
    lookout = tuple(S["valley"]["lookout"])
    towers = [p for p in glob.glob(f"{world}/w_tour_*.landmark") if abs(int(open(p).read().split()[0]) - lookout[0]) < 30]
    places = {"outpost": at("w_poste_8"), "camp": at("w_campement_8"), "lookout": tuple(int(v) for v in open(towers[0]).read().split()) if towers else None}
    t.check("its outpost, camp, lookout", all(places.values()), places)
    if not all(places.values()):
        return

    def go(x, y):
        g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40 + 3)
        g.wait(400)
        _scene(g, t.seed, quiet=True)

    x, y = places["outpost"]
    go(x, y)
    fresh = g.eval('Dev.reply((Carnet.claimed("poste_vallee"): string))') == "false"
    pigments, fibres = _num(g, "Bag.count(14)"), _num(g, "Bag.count(20)")
    _use(g, x, y)
    got = (_num(g, "Bag.count(14)") - pigments, _num(g, "Bag.count(20)") - fibres)
    t.check("the outpost's crate", got == ((2, 3) if fresh else (0, 0)), got)
    x, y = places["lookout"]
    go(x, y)
    _use(g, x, y)
    t.check("the lookout's view", g.eval(f'Dev.reply((Carnet.claimed("tour_{x}_{y}"): string))') == "true" and g.eval(f'Dev.reply((Map.paintedAt({x}, {y + 30}): string))') == "true")
    x, y = places["camp"]
    go(x, y)
    if g.eval('Dev.reply((Carnet.claimed("palette_vallee"): string))') == "true":
        return t.check("its camp finished before, in this warm game", True)
    for item in range(21, 25):
        g.eval(f'Bag.add({item}, 1)\nDev.reply("")')
    dabs = int(g.eval('Dev.reply(Character.endurance())').split()[1])
    _use(g, x, y)
    g.wait(300)
    t.check("the camp's canvas : a dab more", g.eval('Dev.reply((Carnet.claimed("palette_vallee"): string))') == "true"
            and int(g.eval('Dev.reply(Character.endurance())').split()[1]) == min(15, dabs + 1))


def closed(g, t):
    """The tent of an outpost is walked into by neither of its sides, however the player comes at it : between the blockers of its
    picture, one above the other, included."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    x, y = _origin(g)
    x, y = x - 4, y - 3
    _put(g, "outpost", ["place", x, y, 3, x + 60, y, x, y + 60])
    g.wait(300)
    inside = []
    for bx, towards in ((x + 3, "A"), (x - 3, "D")):
        for key in ("W", "S"):
            for steps in range(1, 17):
                g.warp(f"w_{bx // 40}_{y // 40}", bx % 40, y % 40)
                g.press(key, steps)
                g.press(towards, 50)
                g.close()
                # (Its feet, 22 pixels square at the bottom of its block : their middle within the walls of the tent)
                px, py = g.position()
                if (x - 1) * 48 <= px + 24 <= (x + 2) * 48 and y * 48 - 12 <= py + 36 <= (y + 1) * 48:
                    inside.append((towards, key, steps))
    t.check("no way in by a side", not inside, inside[:6])
