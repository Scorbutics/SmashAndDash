"""The volcano of the Forges (a kind of peak of their pack : packs/forges/Data/World/peaks/lava.ini, Levels/peaks/lava.miniska ; World/Dungeon/Places
rings, SCRIPTING.md "The peaks") : save1's (tools/spots.py volcano).
In the season of its spring's region (never spring of itself) : its lava molten, a wall, the bed of its stream dry, the action key facing the lava
tells it and writes a note ; that region painted in spring : its stream runs, the arc it floods a crust, walked across to the inside. Its summit :
a crater (a pool of lava in its crust), its cairn out of it, the view in the colours of the fire, a chromis of the fire at home there.
Its rings closed in every world : tools/route-lab rings (ctest -R sad_peak_rings)."""
import spots
from caselib import PLACE, S, _quiet, _scene

SEEDS = 1
Region = 320


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    v = S["volcano"]
    return [tuple(v["by"]), tuple(v["inside"]), tuple(v["spring"]), tuple(v["summit"])]


def _lava(g, x, y):
    return int(g.eval(f"Dev.reply((Map.ring({x}, {y}): string))"))


def _season(g, spring):
    """The season of the region of the spring : spring (1 + 0), or its own (0) ; read as its chunks come (a warp away and back)."""
    sx, sy = S["volcano"]["spring"]
    g.eval(f'Engine.setVariable("season_{sx // Region}_{sy // Region}", {1 if spring else 0})\nDev.reply("")')
    g.warp(*PLACE)
    g.wait(300)
    g.warp(*spots.at(S["volcano"]["by"]))
    g.wait(500)


def _flooded(g):
    """The block of the ring beside the block before it, and the side the trainer faces it from (0 down, 1 right, 2 up, 3 left)."""
    x, y = S["volcano"]["by"]
    for side, (dx, dy) in enumerate(((0, 1), (1, 0), (0, -1), (-1, 0))):
        if _lava(g, x + dx, y + dy) in (1, 2):
            return x + dx, y + dy, side
    return None


def closed(g, t):
    """Its own season : the lava a wall, the bed dry ; the action key facing it : told, a note."""
    g.speed(10)
    _season(g, False)
    _scene(g, t.seed, quiet=True)
    sx, sy = S["volcano"]["spring"]
    t.check("the bed of its stream dry", _lava(g, sx, sy) == 4, _lava(g, sx, sy))
    faced = _flooded(g)
    t.check("the lava molten before it", faced is not None and _lava(g, faced[0], faced[1]) == 1, faced)
    if faced is None:
        return
    # (Closed all round : tools/route-lab rings ; the Walker's way goes through the chunks not loaded, the lava drawn as they come)
    free = g.eval(f"Dev.reply((Map.blockFree({faced[0]}, {faced[1]}): string))")
    t.check("the lava a wall", free == "false", free)
    g.eval(f'Character.setDirection(Engine.entity("trainer"), {faced[2]})\nDev.reply("")')
    g.press("Return", 20)
    g.wait(500)
    told = [line for line in t.logs("Dialog :") if "lave coule" in line]
    _quiet(g)
    noted = g.eval(f'Dev.reply((Carnet.claimed("note_mot_note.lave_sommet_{Forges}"): string))') == "true"
    t.check("told, noted", bool(told) and noted, (told, noted))


def spring(g, t):
    """Its spring's region in spring : the stream runs, the arc it floods a crust, walked across to the inside."""
    g.speed(10)
    _season(g, True)
    _scene(g, t.seed, quiet=True)
    sx, sy = S["volcano"]["spring"]
    t.check("its stream running", _lava(g, sx, sy) == 3, _lava(g, sx, sy))
    faced = _flooded(g)
    t.check("the lava before it a crust", faced is not None and _lava(g, faced[0], faced[1]) == 2, faced)
    ix, iy = S["volcano"]["inside"]
    got = g.eval(f"Dev.reply(Walker.to({ix}, {iy}))", timeout=180)
    _quiet(g)
    t.check("walked across to the inside", got == "arrived", got)


Forges = 2
Ochre = 24


def summit(g, t):
    """Its crater near the summit : its pool (5) in its rim (6) ; its cairn out of it ; the view once : the colours of the fire (Ocre)."""
    g.speed(10)
    x, y = S["volcano"]["summit"]
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    # (A row a request : the kinds of the blocks within 9 of the summit)
    kinds = ""
    for j in range(-9, 10):
        row = ' + " " + '.join(f"(Map.ring({x + i}, {y + j}): string)" for i in range(-9, 10))
        kinds += g.eval(f"Dev.reply({row})").replace(" ", "")
    t.check("its crater : a pool in its rim", "5" in kinds and "6" in kinds, kinds)
    found = g.eval(f'Dev.reply((Engine.exists(Engine.entity("sommet_{Forges}")): string))') == "true"
    t.check("its cairn", found)
    if not found:
        return
    cx, cy = (int(v) for v in g.eval(f'e = Engine.entity("sommet_{Forges}")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split())
    t.check("its cairn out of the crater", _lava(g, cx, cy) == 0 and _lava(g, cx, cy + 1) == 0, (cx, cy))
    fresh = g.eval(f'Dev.reply((Carnet.claimed("sommet_{Forges}"): string))') == "false"
    ochre = int(g.eval(f"Dev.reply((Bag.count({Ochre})): string)"))
    g.warp(f"w_{cx // 40}_{cy // 40}", cx % 40, cy % 40 + 1)
    g.wait(400)
    g.eval(f"Dev.reply(Walker.use({cx}, {cy}, -1))", timeout=120)
    _quiet(g)
    t.check("the view : the colours of the fire", fresh and int(g.eval(f"Dev.reply((Bag.count({Ochre})): string)")) == ochre + 3, (fresh, ochre))
