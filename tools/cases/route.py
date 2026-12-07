"""The carnet de route (SCRIPTING.md "The carnet de route" : Data/Ui/menu.miniska, Map.journey, Chunks/Journey) : the first page of the
Carnet, what the trainer painted around it and nothing else, the trainer a seal in the middle ; in a room, around its door."""
from PIL import Image

from caselib import _quiet, _scene, _warp, ROOM, S
from sadlib import Failure

SEAL = (178, 44, 34)
MEADOW = (156, 192, 112)


def _count(path, colour, tolerance):
    image = Image.open(path).convert("RGB")
    return sum(1 for p in image.getdata() if all(abs(p[c] - colour[c]) <= tolerance for c in range(3)))


def _page(g, t, name):
    """The menu opened on the Carnet, its first page : the carnet de route ; a shot of it, the menu closed again."""
    g.eval('Engine.script("./Data/Ui/menu.miniska", ["carnet"])\nDev.reply("")')
    g.wait(300)
    path = g.shot(f"route_{name}")
    for _ in range(3):
        g.press("Escape", 2)
        g.wait(200)
    _quiet(g)
    t.shot(name)
    return path


def outdoors(g, t):
    g.speed(4)
    _warp(g, *S["meadow"], t.seed)
    _scene(g, t.seed, quiet=True)
    # (Wider than the seal: of the meadow around it)
    g.eval("Map.paint(30)")
    g.wait(1500)
    t.check("a picture", g.eval('Dev.reply(Map.journey(100, 80, 2))').startswith("memory:journey:"))
    # (Its marks, Data/Ui/journey.miniska : the land painted around it named, nothing not found)
    marks = g.eval('m = Map.journeyMarks()\nout = ""\nm | (l, k) do\nout = out + l + ";"\nend\nDev.reply(out)')
    t.check("the land around it named", " land " in " " + marks, marks)
    path = _page(g, t, "outdoors")
    t.check("the trainer, a seal", _count(path, SEAL, 4) >= 20, path)
    t.check("what it painted", _count(path, MEADOW, 14) >= 100, path)


def room(g, t):
    g.speed(4)
    g.warp(*ROOM)
    g.wait(800)
    if not g.eval('Dev.reply(Map.name())').startswith("w_room_"):
        raise Failure("not in the room")
    t.check("a picture in a room", g.eval('Dev.reply(Map.journey(100, 80, 2))').startswith("memory:journey:"))
    path = _page(g, t, "room")
    t.check("the seal, at the door of the room", _count(path, SEAL, 4) >= 20, path)
    _warp(g, *S["meadow"], t.seed)
