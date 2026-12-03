"""The rooms of the haunted cave (World/Haunt, World/Dungeon/Ghosts, Levels/cave.miniska) : a room of ghosts written in the world of a warm
game (sad_cave_put), the trainer at its door. Faced, the ghosts stay ; its back turned, they come and touch it : back at the door ; its
shortest way played (Map.hauntSolve : the real ghosts, events and script) : each painted in its outline, the room cleared, in colours."""
import subprocess
import time

from caselib import _quiet, VILLAGE
from sadlib import ROOT, Failure

SEEDS = 2
GHOSTS = 2


def _room(g):
    return [line for line in g.eval("Dev.reply(Map.haunted())").split("\n") if line]


def setup(g, t):
    g.speed(1)
    # (A name of its own each time : the variables of a game kept warm)
    name = f"w_hantee_{t.seed}_{int(time.time() * 10) % 1000000}"
    out = subprocess.run([f"{ROOT}/build/bin/sad_cave_put", str(t.seed), str(GHOSTS), name, VILLAGE[0], str(VILLAGE[1]), str(VILLAGE[2]), f"{ROOT}/Resources/Chipsets/corr.png",
                          f"{g.folder}/Saves/save1/World"], capture_output=True, text=True)
    if out.returncode:
        raise Failure(f"sad_cave_put : {out.stderr}")
    _, x, y = out.stdout.split()
    # (A teleport ends with a step out of the way it came, in the way the trainer faces : warped a block further in, then put on its door
    # block : facing down, it would step onto the door, back out of the room)
    g.warp(name, int(x), int(y) - 1)
    g.eval(f'Character.place(Engine.entity("trainer"), {x}, {y})\nDev.reply("")')
    g.wait(400)
    # (The warp of the tools leaves it facing down : through the door, it walks in, up ; turned before its message closes, nothing moves meanwhile)
    g.eval('Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
    _quiet(g)
    g.wait(300)
    t.data = name, int(x), int(y)


def faced(g, t):
    """Coming in, the trainer faces into the room : the ghosts there do not move ; its back turned, they come, touch it : back at the door,
    they back where they started."""
    # (One at the edge of its sight takes a step in, then it is seen : settled, nothing moves)
    g.wait(1500)
    before = _room(g)
    g.wait(2000)
    t.check("faced : still", _room(g) == before, "\n".join(_room(g)) + "\n  before :\n" + "\n".join(before))
    t.shot("faced")
    g.eval('Character.setDirection(Engine.entity("trainer"), 0)\nDev.reply("")')
    g.wait(1200)
    t.shot("coming")
    moved = _room(g) != before
    t.check("its back turned : they come", moved)
    touched = False
    for _ in range(20):
        g.wait(400)
        if g.talking():
            touched = True
            break
    t.check("touched : a message", touched)
    # (Read while its message holds the trainer : nothing moves then ; closed, the ones at the edge of its sight would take a step in)
    after = _room(g)
    _quiet(g)
    # (Where they started : the room as the lab draws it, its door the trainer)
    start = subprocess.run([f"{ROOT}/build/bin/sad_ghost_lab", "draw", str(t.seed), str(GHOSTS)], capture_output=True, text=True).stdout.split("\n\n")[0]
    start = [line.replace("D", "T") for line in start.split("\n") if line]
    # (A ghost painted meanwhile, on its way across an outline, stays : the restless ones only are back where they started)
    cells = lambda rows, c: {(x, y) for y, row in enumerate(rows) for x, v in enumerate(row) if v == c}
    back = cells(after, "g") <= cells(start, "g") and cells(after, "G") <= cells(start, "o") and cells(after, "T") == cells(start, "T")
    t.check("back at the door, the restless ones where they started", back, "\n".join(after) + "\n  the start :\n" + "\n".join(start))


def cleared(g, t):
    """Its shortest way played : each ghost painted in an outline, the room cleared, its colours back."""
    name = t.data[0]
    t.check("a way", g.eval("Dev.reply((Map.hauntSolve(): string))") == "true")
    g.wait(1500)
    t.shot("playing")
    done = False
    for _ in range(60):
        g.wait(500)
        if g.talking() or int(g.eval(f'(Engine.variable("fantomes_{name}_fini"): string)')) == 1:
            done = True
            break
    _quiet(g)
    t.check("cleared", done and int(g.eval(f'(Engine.variable("fantomes_{name}_fini"): string)')) == 1)
    room = "".join(_room(g))
    t.check("all painted", "g" not in room and room.count("G") == GHOSTS, "\n".join(_room(g)))
    t.check("each told", int(g.eval(f'(Engine.variable("fantomes_{name}"): string)')) == (1 << GHOSTS) - 1)
    t.shot("cleared")
