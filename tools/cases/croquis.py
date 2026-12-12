"""The Croquis (World/Dungeon/Croquis, Levels/croquis.miniska, Levels/croquis_room.miniska). The first one, "la passerelle" : its room as at
the start (a stroke, the bridges sketched, the pot there), its gaps hold, solved in its order (the pot first), a wrong order started again.
The one of each land : solved by the way tools/croquis/solve.py finds, its tint taught. The trainer walked by the game (Walker), the easels
talked to."""
import os
import re
import subprocess
import sys

from caselib import _closed, _quiet, _scene
from sadlib import land_key

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "croquis"))
import solve  # noqa: E402

SEASONS = {0: "Pinceaux", 1: "Racines", 2: "Forges", 3: "Marees"}
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")


_SMALLS = {}


def _smalls():
    """The first small dungeon of each land in save1's world (seed 7), where its Croquis stands : {land : (x, y)} (tools/route-lab show)."""
    if _SMALLS:
        return _SMALLS
    out = subprocess.run([os.path.join(ROOT, "build", "bin", "sad_route_lab"), "show", "7"], capture_output=True, text=True, timeout=120).stdout
    found = {}
    for name, x, y in re.findall(r"^  (\w+) 0 : (-?\d+) (-?\d+)", out, re.M):
        land = {v: k for k, v in SEASONS.items()}.get(name)
        if land is not None:
            found[land] = (int(x), int(y))
    _SMALLS.update(found)
    return found


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return list(_smalls().values())


def _conf(g, ident):
    """What its canvas outdoors keeps (Levels/croquis.miniska entrance) : as the game writes it, from its plan."""
    plan = solve.plans()[ident][1]
    rows = plan["plan"]
    door = next((x, y) for y, r in enumerate(rows) for x, c in enumerate(r) if c == "D")
    start = next(((door[0] + dx, door[1] + dy) for dx, dy in ((0, -1), (-1, 0), (1, 0)) if rows[door[1] + dy][door[0] + dx] == "."), door)
    pre = "croquis_" if ident == 0 else f"croquis_{land_key(g, ident - 1)}_"
    teaches = {0: -1, 1: 1, 2: 3, 3: 2, 4: 0}[ident]
    for name, value in (("traits", plan["strokes"]), ("ponts", len(plan["easels"])), ("pots", len(plan["pots"])), ("x", start[0]), ("y", start[1]), ("teinte", teaches)):
        g.set(f"{pre}conf_{name}", value)
    return plan, start, pre

# The room : where it is entered, the easels of the bridges A, B, C, the pot, the canvas (World/Dungeon/Croquis Plan)
START = (8, 10)
EASELS = {0: (7, 10), 1: (9, 4), 2: (9, 8)}
POT = (2, 9)
CANVAS = (13, 3)


def _state(g):
    return g.eval('Dev.reply((Engine.variable("croquis_traits"): string) + " " + (Engine.variable("croquis_pont_0"): string) + (Engine.variable("croquis_pont_1"): string)'
                  ' + (Engine.variable("croquis_pont_2"): string) + " " + (Engine.variable("croquis_pot"): string))')


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    # As at the start : a stroke, the bridges sketched, the pot there ; in the room, at its door
    for name, value in (("croquis_traits", 1), ("croquis_pot", 0), ("croquis_pont_0", 0), ("croquis_pont_1", 0), ("croquis_pont_2", 0)):
        g.set(name, value)
    _conf(g, 0)
    g.warp("w_croquis", *START)
    g.wait(400)
    _quiet(g)


def _use(g, at):
    reply = g.eval(f"Dev.reply(Walker.use({at[0]}, {at[1]}, -1))", timeout=120)
    _quiet(g)
    return reply


def gaps_hold(g, t):
    """Nothing painted : no way to the island of the pot, nor to the canvas."""
    t.check("the island out of reach", *_closed(g, POT[0] + 1, POT[1]))
    _quiet(g)
    g.warp("w_croquis", *START)
    g.wait(300)
    t.check("the canvas out of reach", *_closed(g, CANVAS[0], CANVAS[1] + 1))


def solved(g, t):
    """The bridge to the pot, the pot (two strokes), the two bridges to the canvas, the canvas : finished, the trainer runs."""
    for at, wanted in ((EASELS[0], "0 100 0"), (POT, "2 100 1"), (EASELS[2], "1 101 1"), (EASELS[1], "0 111 1")):
        _use(g, at)
        t.check(f"after {at}", _state(g) == wanted, (_state(g), wanted))
    t.check("the canvas reached", _use(g, CANVAS) == "done")
    t.check("finished, the run given", g.eval('Dev.reply((Carnet.claimed("croquis_1"): string) + " " + (Carnet.claimed("course"): string))') == "true true")


def wrong_order(g, t):
    """The bridge to the canvas first : no stroke left for the next one ; its easel starts it again (all as at the start, at the door)."""
    _use(g, EASELS[2])
    t.check("painted, no stroke left", _state(g) == "0 001 0", _state(g))
    _use(g, EASELS[1])
    t.check("started again", _state(g) == "1 000 0", _state(g))
    t.check("at the door", g.where()[:2] == START, g.where())


def _land(g, t, ident):
    """The Croquis of a land : the region of its small dungeon written (its canvas in its rest room, its room with it), its room as at the start,
    its way played."""
    land = ident - 1
    at = _smalls().get(land)
    t.check("its small dungeon", at is not None)
    g.warp(f"w_{at[0] // 40}_{at[1] // 40}", at[0] % 40, at[1] % 40)
    g.wait(400)
    _quiet(g)
    plan, start, pre = _conf(g, ident)
    g.set(f"{pre}traits", plan["strokes"])
    for k in range(len(plan["easels"])):
        g.set(f"{pre}pont_{k}", 0)
    for n in range(len(plan["pots"])):
        g.set(f"{pre}pot" if n == 0 else f"{pre}pot_{n}", 0)
    room = f"w_croquis_{ident}"
    t.check("its room written", os.path.isdir(f"{g.folder}/Saves/save1/World/{room}"))
    g.warp(room, *start)
    g.wait(400)
    _quiet(g)
    t.shot("room")
    wins, _ = solve.solve(**plan)
    for step in wins[0]:
        what, at = step.split(" ", 1)
        target = plan["easels"][at] if what == "paint" else tuple(int(v) for v in at.split(","))
        _use(g, target)
    t.check("the canvas reached", _use(g, plan["canvas"]) == "done", wins[0])
    taught = {1: 1, 2: 3, 3: 2, 4: 0}[ident]
    t.check(f"finished, its tint taught ({taught})", g.eval(f'Dev.reply((Carnet.claimed("croquis_terre_{land_key(g, ident - 1)}"): string) + " " + (Carnet.claimed("teinte_{taught}"): string))') == "true true")


def pinceaux(g, t):
    _land(g, t, 1)


def racines(g, t):
    _land(g, t, 2)


def forges(g, t):
    _land(g, t, 3)


def marees(g, t):
    _land(g, t, 4)


def gaps_keys(g, t):
    """With the keys (not the walker) : walked, run into a gap of a bridge sketched (C, the column 8, rows 6 and 7), the trainer is put
    back on this side of it."""
    where = lambda: tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())
    for mode in ("walk", "run"):
        g.warp("w_croquis", 8, 10)
        g.wait(400)
        _quiet(g)
        g.eval(f'Character.setMovement(Engine.entity("trainer"), "{mode}")\nDev.reply("")')
        for _ in range(3):
            g.press("w", 20)
        t.check(f"{mode} : not across", where()[1] >= 8, (mode, where()))
    g.eval('Character.setMovement(Engine.entity("trainer"), "walk")\nDev.reply("")')


def camera_still(g, t):
    """Its room is narrower than the view : the camera stays still, centred, as the trainer walks across it both ways (ska CameraSystem :
    it used to jump between its two edges)."""
    camera = lambda: tuple(int(v) for v in g.eval('c = Map.camera()\nDev.reply((c[0]: string) + " " + (c[1]: string))').split())
    g.warp("w_croquis", *START)
    g.wait(500)
    _quiet(g)
    seen = set()
    for key in ("d", "a", "d", "a"):
        for _ in range(4):
            g.press(key, 6)
            seen.add(camera()[0])
    t.check("still across", len(seen) == 1, sorted(seen))
