"""The neutral structures (Levels/outpost.miniska, Levels/camp.miniska ; where they stand : tools/route-lab show <seed>) : an outpost and a camp put on
the open field. The outpost's crate : the material of its land and fibre, once, its map painting where its small dungeons are. The camp's canvas :
noted without its pigment, finished with it, a dab more on the palette."""
from caselib import PLACE, _quiet, _scene

SEEDS = 1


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
    fresh = g.eval('Dev.reply((Carnet.claimed("poste_3"): string))') == "false"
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
    if g.eval(f'Dev.reply((Carnet.claimed("palette_{land}"): string))') == "true":
        t.check("finished before, in this warm game", True)
        return
    _put(g, "camp", ["place", x, y, land])
    for item in range(21, 25):
        g.eval(f'Bag.remove({item}, Bag.count({item}))\nDev.reply("")')
    dabs = int(g.eval('Dev.reply(Character.endurance())').split()[1])
    _use(g, x, y)
    t.check("without its pigment : not finished", g.eval(f'Dev.reply((Carnet.claimed("palette_{land}"): string))') == "false")
    for item in range(21, 25):
        g.eval(f'Bag.add({item}, 1)\nDev.reply("")')
    _use(g, x, y)
    g.wait(300)
    t.check("finished : a dab more", g.eval(f'Dev.reply((Carnet.claimed("palette_{land}"): string))') == "true"
            and int(g.eval('Dev.reply(Character.endurance())').split()[1]) == dabs + 1)
    t.check("its pigment spent", sum(_num(g, f"Bag.count({i})") for i in range(21, 25)) == 3)
