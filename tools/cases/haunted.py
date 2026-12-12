"""The haunted cave (the Etude of the Forges and the Pinceaux : World/Borders Etude::Cave, World/Dungeon/Cave, Levels/cave_mouth.miniska) :
closed ; its stones painted winter, the ice before the mouth of the Forges, into its room ; each room cleared by its shortest way (Map.hauntSolve)
and through its far door ; in its heart its stone painted autumn ; out by the mouth of the Pinceaux : done (open for good, trait_0_2)."""
import math

from caselib import _has_etude, FIRE, _etude, _etude_end, _free, _num, _quiet, _scene, _stone, _team, _walk, _warp

PINCEAUX, FORGES = 0, 2
AUTUMN, WINTER = 2, 3
DROPS = 7
SEEDS = 1


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [_etude(g, PINCEAUX, FORGES)[1]] if _has_etude(g, PINCEAUX, FORGES) else []


def setup(g, t):
    # (A world written before the miasm of the Pinceaux has it ; a new one : their edge a moat, no Etude with their neighbours)
    if not _has_etude(g, PINCEAUX, FORGES):
        return t.skip("no haunted cave in this world (the Pinceaux behind their miasm)")
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    # (Its own team, whose moves hurt ghosts : its painted ghosts become creature, and a sturdy one left by a case before could not touch them,
    # its fight never over)
    _team(g, FIRE, level=100)
    k, middle, pinceaux, forges = _etude(g, PINCEAUX, FORGES)
    for name in (f"passage_{k}", f"etude_{k}", f"etude_{k}_fini", f"etude_{k}_depuis"):
        g.set(name, 0)
    # (Its rooms as never played : a game kept warm crossed it before)
    for n in range(3):
        for end in ("", "_fini", "_entree", "_vu"):
            g.set(f"fantomes_w_hantee_{k}_{n}{end}", 0)
    g.eval(f'Carnet.claim("teinte_{AUTUMN}")\nCarnet.claim("teinte_{WINTER}")\nBag.add({DROPS + AUTUMN}, 1)\nBag.add({DROPS + WINTER}, 1)\nDev.reply("")')
    t.data = k, middle, pinceaux, forges


def _clear(g, t, n):
    """The room the trainer is in, cleared by its shortest way."""
    # (What a run before left in it, a game kept warm : the chromis its painted ghosts became)
    _scene(g, t.seed, quiet=True)
    t.check(f"room {n} : a way", g.eval("Dev.reply((Map.hauntSolve(): string))") == "true", g.where())
    for _ in range(80):
        g.wait(500)
        if g.talking() or "g" not in "".join(line for line in g.eval("Dev.reply(Map.haunted())").split("\n")):
            break
    _quiet(g)
    room = g.eval("Dev.reply(Map.haunted())")
    t.check(f"room {n} cleared", room == "" or "g" not in room, room)


def _through(g, top):
    """Out of the room by its door : the top one or the bottom one (the edge beside the block it is come in on)."""
    x = 5
    got = g.eval(f"Dev.reply(Walker.to({x}, {0 if top else 8}))", timeout=60)
    _quiet(g)
    g.wait(600)
    _quiet(g)
    return got


def _mouth(g, middle, end):
    """A block of the mouth on the side of "end" (the bank) : 7 blocks from the middle of the crossing toward it."""
    dx, dy = end[0] - middle[0], end[1] - middle[1]
    n = math.hypot(dx, dy) or 1
    return _free(g, round(middle[0] + dx / n * 7), round(middle[1] + dy / n * 7))


def crossed(g, t):
    k, middle, pinceaux, forges = t.data
    start = _etude_end(g, middle, forges, pinceaux)
    _warp(g, *start)
    mouth = _mouth(g, middle, start)
    t.shot("closed")
    _walk(g, *mouth)
    g.wait(800)
    _quiet(g)
    t.check("closed : the chasm before its mouth", not g.where()[2].startswith("w_hantee"), (mouth, g.where()))
    # (Winter : the second of the choices of its stone, after the autumn : painted by its variable, the place again)
    g.set(f"passage_{k}", WINTER + 1)
    _warp(g, *start)
    _walk(g, *mouth)
    g.wait(800)
    _quiet(g)
    t.check("across the ice, into the room of the Forges", g.where()[2] == f"w_hantee_{k}_0", (mouth, g.where()))
    t.shot("room")
    # (Its far door : not before the room is cleared ; the trainer back in it, the ghosts as they were)
    _quiet(g)
    g.eval(f'Character.place(Engine.entity("trainer"), 5, 1)\nDev.reply("")')
    g.wait(300)
    g.press("W", 20)
    g.wait(500)
    t.check("its far door refused before it is cleared", g.where()[2] == f"w_hantee_{k}_0" and g.talking(), g.where())
    _quiet(g)
    g.eval(f'Character.place(Engine.entity("trainer"), 5, 7)\nDev.reply("")')
    g.wait(300)
    _clear(g, t, 0)
    _through(g, True)
    t.check("into its heart", g.where()[2] == f"w_hantee_{k}_1", g.where())
    _clear(g, t, 1)
    t.shot("heart")
    # Its stone : autumn (by name : what it offers first depends on the tints the trainer knows, more in a game kept warm)
    _stone(g, k, AUTUMN)
    t.check("the stone of its heart painted autumn", _num(g, f'Engine.variable("passage_{k}")') == AUTUMN + 1)
    _through(g, True)
    t.check("into the room of the Pinceaux", g.where()[2] == f"w_hantee_{k}_2", g.where())
    _clear(g, t, 2)
    _through(g, True)
    _quiet(g)
    t.check("out by the mouth of the Pinceaux", not g.where()[2].startswith("w_hantee"), g.where())
    t.shot("out")
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_0_2"): string))') == "true")


def again(g, t):
    """Into a room, out, in again (its ghosts kept with it, as after a reload) : its script run again, the ghosts restless : they come when the
    trainer turns its back (ChunkEntities::placeTraps)."""
    k, middle, pinceaux, forges = t.data
    start = _etude_end(g, middle, forges, pinceaux)
    g.set(f"passage_{k}", WINTER + 1)
    _warp(g, *start)
    mouth = _mouth(g, middle, start)
    for n in range(2):
        _walk(g, *mouth)
        g.wait(800)
        _quiet(g)
        t.check(f"in ({n})", g.where()[2] == f"w_hantee_{k}_0", g.where())
        before = g.eval("Dev.reply(Map.haunted())")
        t.check(f"ghosts ({n})", "g" in before, before)
        # (Its back to the room : down, toward the door it came in by)
        g.eval('Character.setDirection(Engine.entity("trainer"), 0)\nDev.reply("")')
        g.wait(1500)
        after = g.eval("Dev.reply(Map.haunted())")
        t.check(f"they come ({n})", after != before, after)
        _quiet(g)
        _warp(g, *start)
