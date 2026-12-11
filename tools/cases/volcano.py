"""The volcano of the Forges (World/Dungeon/Places volcanoes, Levels/lava.miniska ; SCRIPTING.md "The volcano") : save1's (tools/spots.py volcano).
In the season of its spring's region (never spring of itself) : its lava molten, a wall, the bed of its stream dry, the action key facing the lava
tells it and writes a note ; that region painted in spring : its stream runs, the arc it floods a crust, walked across to the inside.
Its rings closed in every world : tools/route-lab volcanoes (ctest -R sad_volcano)."""
import spots
from caselib import PLACE, S, _quiet, _scene

SEEDS = 1
Region = 320


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    v = S["volcano"]
    return [tuple(v["by"]), tuple(v["inside"]), tuple(v["spring"])]


def _lava(g, x, y):
    return int(g.eval(f"Dev.reply((Map.lava({x}, {y}): string))"))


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
    # (Closed all round : tools/route-lab volcanoes ; the Walker's way goes through the chunks not loaded, the lava drawn as they come)
    free = g.eval(f"Dev.reply((Map.blockFree({faced[0]}, {faced[1]}): string))")
    t.check("the lava a wall", free == "false", free)
    g.eval(f'Character.setDirection(Engine.entity("trainer"), {faced[2]})\nDev.reply("")')
    g.press("Return", 20)
    g.wait(500)
    told = [line for line in t.logs("Dialog :") if "lave coule" in line]
    _quiet(g)
    noted = g.eval('Dev.reply((Carnet.claimed("note_lave_forges"): string))') == "true"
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
