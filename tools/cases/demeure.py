"""The haunted house of the Pinceaux (a hook's haunted house, its need "haunt" : packs/pinceaux/Data/World/regions/haunted.miniska,
dungeon::HauntedHouse, Levels/cave_door.miniska home) : in by its door, out again by it at once (nothing given) ; then each room cleared by its
shortest way (Map.hauntSolve) and through its top door, up to the last one, down from it before the door : the Carnet mark demeure_pinceaux
and the tint of the autumn."""
from caselib import S, FIRE, _quiet, _scene, _team, _walk, _warp

STROKE = "demeure_pinceaux"
AUTUMN = 2


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [tuple(S["haunted"])]


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    # (Its own team, whose moves hurt ghosts : its painted ghosts become creatures)
    _team(g, FIRE, level=100)
    x, y = S["haunted"]
    for n in range(3):
        for end in ("", "_fini", "_entree", "_vu", "_niveau", "_coeur"):
            g.set(f"fantomes_w_hantee_{x}_{y}_{n}{end}", 0)
    t.data = x, y


def _room(x, y, n):
    return f"w_hantee_{x}_{y}_{n}"


def _claimed(g, key):
    return g.eval(f'Dev.reply((Carnet.claimed("{key}"): string))') == "true"


def _in(g, t):
    """Before its door, then onto it : into its first room."""
    x, y = t.data
    _warp(g, x, y + 2)
    _walk(g, x, y)
    g.wait(800)
    _quiet(g)
    return g.where()


def _clear(g, t, n):
    """The room the trainer is in, cleared by its shortest way."""
    _scene(g, t.seed, quiet=True)
    t.check(f"room {n} : a way", g.eval("Dev.reply((Map.hauntSolve(): string))") == "true", g.where())
    for _ in range(80):
        g.wait(500)
        if g.talking() or "g" not in g.eval("Dev.reply(Map.haunted())"):
            break
    _quiet(g)
    room = g.eval("Dev.reply(Map.haunted())")
    t.check(f"room {n} cleared", room == "" or "g" not in room, room)


def _through(g, top):
    """Out of the room by its door : the top one or the bottom one."""
    got = g.eval(f"Dev.reply(Walker.to(5, {0 if top else 8}))", timeout=60)
    _quiet(g)
    g.wait(600)
    _quiet(g)
    return got


def back(g, t):
    """In, and out again by the door it came in by : before the house, nothing given."""
    x, y = t.data
    t.check("into its first room", _in(g, t)[2] == _room(x, y, 0), g.where())
    t.shot("room")
    _through(g, False)
    px, py, name = g.where()
    t.check("out before its door", name.startswith("w_") and not name.startswith("w_hantee") and (px, py) == (x, y + 1), (px, py, name))
    t.check("nothing given", not _claimed(g, STROKE))


def climbed(g, t):
    """Its three rooms cleared, up and down again : its mark and the autumn."""
    x, y = t.data
    t.check("into its first room", _in(g, t)[2] == _room(x, y, 0), g.where())
    for n in range(3):
        _clear(g, t, n)
        if n == 1:
            t.shot("heart")
        _through(g, True)
        if n < 2:
            t.check(f"up into room {n + 1}", g.where()[2] == _room(x, y, n + 1), g.where())
    px, py, name = g.where()
    t.check("down before its door", not name.startswith("w_hantee") and (px, py) == (x, y + 1), (px, py, name))
    t.shot("out")
    t.check("its mark in the Carnet", _claimed(g, STROKE))
    t.check("the autumn known", _claimed(g, f"teinte_{AUTUMN}"))
