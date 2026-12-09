"""The storms (World/Storm, Levels/storm.miniska)."""
import re

import spots
from caselib import RAT, _place, PLACE, ROOM, FIRE, BIRD, SPARK, GROUND, _num, _list, _quiet, _wait, _until, _team, _scene, S, VILLAGE  # noqa: E402


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0] or abs(g.where()[0] - S["place"][0]) + abs(g.where()[1] - S["place"][1]) > 2:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    g.eval('Map.paint(70)\nDev.reply("")')
    g.wait(1600)
    _quiet(g)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def called(g, t):
    """One comes, announced, one at a time ; not indoors."""
    t.check("called", g.eval("(Map.callStorm(0): string)") == "true")
    g.wait(700)
    t.check("announced", g.talking())
    _quiet(g)
    t.check("one at a time", g.eval("(Map.callStorm(0): string)") == "false")
    g.warp(*ROOM)
    g.wait(300)
    t.check("not indoors", _num(g, "Map.stormRing()") == 0)


def refused(g, t):
    """None in the region of the start, in winter, indoors."""
    g.warp(*ROOM)
    t.check("indoors", g.eval("(Map.callStorm(0): string)") == "false")
    variable = f"season_{S['place'][0] // 320}_{S['place'][1] // 320}"
    season = _num(g, f'Engine.variable("{variable}")')
    g.set(variable, 4)
    g.warp(*PLACE)
    g.wait(500)
    winter = _num(g, "Map.season()"), g.eval("(Map.callStorm(0): string)")
    g.warp(*ROOM)
    g.set(variable, season)
    g.warp(*VILLAGE)
    g.wait(500)
    start = g.eval("(Map.callStorm(0): string)")
    g.warp(*PLACE)
    t.check("winter", winter == (3, "false"), winter)
    t.check("the region of the start", start == "false")


def by_itself(g, t):
    """Not under level 15, then an hour after the last one."""
    g.set("orage_dernier", 0)
    g.level(10)
    _wait(g, 11000)
    t.check("too weak", g.variable("orage_dernier") == 0)
    g.level(40)
    _wait(g, 11000)
    t.check("one to come", g.variable("orage_dernier") != 0 and not _list(g, "Map.storm()"), (g.variable("orage_dernier"), _list(g, "Map.storm()"), _num(g, "Party.level(0)"), _num(g, "Map.season()"), g.where()))
    g.set("orage_dernier", -6000)
    t.check("it comes", _until(g, lambda: bool(_list(g, "Map.storm()")), 12000))


def drain(g, t):
    """The colours are taken, less at its edge of the world ; the brush paints little."""
    _place(g, 22)
    before = _num(g, "Map.paintedBlocks()")
    _wait(g, 20000)
    held = _list(g, "Map.storm()")[2]
    t.check("taken", held > 150 and _num(g, "Map.paintedBlocks()") < before - 400, (held, before, _num(g, "Map.paintedBlocks()")))
    t.shot("edge")


def finished_region(g, t):
    """A region all painted loses nothing."""
    g.eval("(Map.paint(0): string)")
    _wait(g, 4000)
    _scene(g, t.seed)
    _place(g, 22)
    _wait(g, 15000)
    t.check("whole", g.eval("(Map.painted(): string)") == "100", g.eval("(Map.painted(): string)"))


def still_or_walking(g, t):
    """Who stands still is struck, who walks hardly."""
    def struck(move):
        before = len(t.logs("the player is struck"))
        # (A strike each 6 s, 6 in 10 of them on the player : none in 30 s, once in 100 ; who stands still waits for it, 90 s at most)
        for k in range(30 if move else 90):
            if move:
                g.press("d" if k % 2 else "a", 55)
                _quiet(g)
            else:
                _wait(g, 1000)
                if k >= 29 and len(t.logs("the player is struck")) > before:
                    break
        return len(t.logs("the player is struck")) - before
    _place(g, 22)
    still = struck(False)
    _place(g, 22) if not _list(g, "Map.storm()") else None
    walking = struck(True)
    t.check("still", still >= 1, still)
    t.check("walking", walking <= max(2, still), (walking, still))


def electric(g, t):
    """An electric chromis first feels nothing."""
    _team(g, SPARK, BIRD)
    _place(g, 14)
    hp = _num(g, "Party.hp(0)")
    g.eval('Map.hush = 0\nDev.reply("")') if False else None
    t.check("struck", _until(g, lambda: len(t.logs("the player is struck")) > 0, 60000))
    t.check("nothing", not t.logs("uses its skill") and _num(g, "Party.hp(0)") == hp or bool(t.logs("Battle :")), (hp, _num(g, "Party.hp(0)")))


def knocked_out(g, t):
    """A strike can knock out, not the last one standing."""
    _place(g, 22)
    for _ in range(30):
        g.eval('Party.strike(12)\nDev.reply("")')
    t.check("the first one", _num(g, "Party.hp(0)") == 0 and _num(g, "Party.hp(1)") == 1, (_num(g, "Party.hp(0)"), _num(g, "Party.hp(1)")))


def fulgurite(g, t):
    """The lightning leaves some, taken once."""
    for _ in range(6):
        _place(g, 14) if not _list(g, "Map.storm()") else None
        if _until(g, lambda: bool(t.logs("a fulgurite at")), 25000):
            break
        _scene(g, t.seed)
    t.check("one fell", bool(t.logs("a fulgurite at")))
    have, out = _num(g, "Bag.count(37)"), ""
    for line in t.logs("a fulgurite at"):
        x, y = re.search(r"fulgurite at (\d+) (\d+)", line).groups()
        _scene(g, t.seed)
        out = g.eval(f"Walker.use({x}, {y}, -1)", timeout=60)
        _quiet(g)
        if _num(g, "Bag.count(37)") > have:
            return
    t.check("taken", False, out)


def fire(g, t):
    """Near a lit brazier : no strike, nothing taken, no wave."""
    g.warp(*spots.at(S["beside"]))
    g.eval('Map.paint(30)\nDev.reply("")')
    g.wait(1500)
    _quiet(g)
    x, y, _ = g.where()
    g.eval(f'Carnet.claim("feu_{x}_{y}")\nDev.reply("")')
    _scene(g, t.seed)
    _place(g, 14)
    g.wait(1200)
    code = f'n = 0\nfor(dy = -7\n dy <= 7\n dy = dy + 1) do\nfor(dx = -7\n dx <= 7\n dx = dx + 1) do\nif Map.paintedAt({x} + dx, {y} + dy)\nn = n + 1\nend\nend\nend\nDev.reply((n: string))'
    a = g.eval(code)
    _wait(g, 25000)
    t.check("safe", g.eval(code) == a and not t.logs("the player is struck") and not t.logs("a wave"), (a, g.eval(code)))
    g.warp(*PLACE)


def ends(g, t):
    """It ends, with what it held."""
    _place(g, 22)
    _wait(g, 6000)
    g.warp(*ROOM)
    t.check("over", _until(g, lambda: not _list(g, "Map.storm()"), 420000, 20000))
    g.wait(300)
    t.check("gone with it", open(f"{g.folder}/Saves/save1/storm.txt").read() == "")


def waves(g, t):
    """The heart calls them, from its side ; more of them in its middle."""
    _place(g, 14)
    for _ in range(80):
        g.wait(250)
        _quiet(g) if not t.logs("Storm : a wave") else None
        if t.logs("Storm : a wave"):
            break
    m = re.search(r"a wave, (\d) of (\d)", (t.logs("Storm : a wave") or [""])[0])
    t.check("3 of them", m and m.group(1) == m.group(2) == "3", m and m.groups())
    t.shot("wave")
    t.check("they charge", _until(g, lambda: bool(t.logs("wild chromis touch")), 20000, 250), (g.where(), g.script("tools/agent/wild.miniska")))
    _quiet(g)


def heart(g, t):
    """There, with its guards ; beaten, all the colours come back, the storm is over, those it called run."""
    _place(g, 12)
    _wait(g, 9000)
    full = _num(g, "Map.paintedBlocks()")
    held = _list(g, "Map.storm()")[2]
    at = _list(g, "Map.stormHeart()")
    if not t.check("there", len(at) == 2, (g.where(), _list(g, "Map.storm()"), [l[-120:] for l in t.logs("Storm")])):
        return
    t.shot("heart")
    glass = _num(g, "Bag.count(37)")
    g.level(100)
    done = lambda: bool(t.logs("its heart is beaten"))
    answers = []
    for k in range(16):
        at = _list(g, "Map.stormHeart()")
        if done() or len(at) != 2:
            break
        g.heal()
        dx, dy = ((1, 0), (-1, 0), (0, 1), (0, -1))[k % 4]
        answers.append(g.eval(f"Walker.to({at[0] + dx}, {at[1] + dy})", timeout=60))
        if answers[-1] == "arrived":
            g.press("adws"[k % 4], 12)
            g.wait(400)
        _quiet(g)
    t.check("beaten", _until(g, done, 8000), (answers, at, g.where()))
    t.check("glass", _num(g, "Bag.count(37)") >= glass + 3)
    _wait(g, 5000)
    t.check("the colours are back", _num(g, "Map.paintedBlocks()") >= full + 4 * held * 8 // 10, (full, held, _num(g, "Map.paintedBlocks()")))
    t.check("none left around", _num(g, "Map.stormWild()") == 0)
    t.check("over", _until(g, lambda: not _list(g, "Map.storm()"), 30000))


def heart_lost(g, t):
    """Lost against it : nothing comes back, it is still there."""
    _team(g, BIRD, level=3)
    _place(g, 10)
    g.wait(1500)
    at = _list(g, "Map.stormHeart()")
    if t.check("there", len(at) == 2, at):
        g.eval(f"Walker.care(false)")
        g.eval(f"Walker.to({at[0] + 1}, {at[1]})", timeout=60)
        _wait(g, 3000)
        g.eval("Walker.care(true)")
    t.check("not beaten", not t.logs("its heart is beaten"))


def not_saved(g, t):
    """A game stopped in the middle of one, not saved : what it took is given back (its own games : 10 s)."""
    import sadlib
    import warm
    # (Several seeds at once : each its own games)
    first, second = sadlib.mine(f"storm_a{t.seed}"), sadlib.mine(f"storm_b{t.seed}")
    for run in (first, second):
        sadlib.down(run)
    sadlib.up(first, "--from", warm.ready(), *warm.ENV)
    a = sadlib.Game(first)
    a.eval("Walker.settle()")
    setup(a, t)
    full = _num(a, "Map.paintedBlocks()")
    _place(a, 22)
    _wait(a, 20000)
    less = _num(a, "Map.paintedBlocks()")
    sadlib.down(first)
    sadlib.up(second, "--from", first, *warm.ENV)
    b = sadlib.Game(second)
    b.eval("Walker.settle()")
    back = _num(b, "Map.paintedBlocks()")
    sadlib.down(second)
    t.check("given back", less < full - 200 and back >= full - 60, (full, less, back))


def rod(g, t):
    """The lightning rod : the storm stays, the strikes fall on it, a minute ; once a storm."""
    plant = 'Engine.script("./tools/agent/field.miniska", ["44"])\nDev.reply("")'
    g.eval('Bag.add(44, 1)\nDev.reply("")') if not _num(g, "Bag.count(44)") else None
    _place(g, 14)
    for d in range(4):
        g.eval(f'Character.setDirection(Engine.entity("trainer"), {d})\nDev.reply("")')
        g.eval(plant)
        g.wait(400)
        _quiet(g)
        if t.logs("the rod is planted"):
            break
    if not t.check("planted", t.logs("the rod is planted")):
        return
    t.shot("rod")
    x, y, _ = _list(g, "Map.storm()")
    struck = len(t.logs("the player is struck"))
    # (The fights move the player : against the rod, it would be struck with it)
    at = g.where()[:2]
    for _ in range(80):
        g.wait(500)
        _quiet(g)
        if g.where()[:2] != at and not g.fighting():
            g.eval(f'Character.place(Engine.entity("trainer"), {at[0]}, {at[1]})\nDev.reply("")')
    a, b, _ = _list(g, "Map.storm()")
    t.check("it stays", abs(a - x) + abs(b - y) <= 1, (x, y, a, b))
    t.check("the strikes fall on it", len(t.logs("the player is struck")) == struck)
    there = 'Dev.reply((Engine.exists(Engine.entity("paratonnerre")): string))'
    t.check("over after a minute", _until(g, lambda: g.eval(there) == "false", 60000))
    n = len(t.logs("the rod is planted"))
    g.eval(plant)
    g.wait(400)
    _quiet(g)
    t.check("once a storm", len(t.logs("the rod is planted")) == n)


def _run_south(g, steps):
    """The run key held, south (tools/agent/hold.miniska) : the blocks covered."""
    before = g.where()[1]
    g.eval(f'Character.setEndurance(300)\nEngine.script("./tools/agent/hold.miniska", ["Left Shift", "{steps + 10}"])\nDev.press("S", {steps})\nDev.reply("")')
    return g.where()[1] - before


def walk(g, t):
    """Under it the run key only walks, slower and slower towards its heart (World/Storm walkPace : chunks::StormPath, ctest -R sad_chunks)."""
    g.eval('Character.give("run")\nDev.reply("")')
    ran = _run_south(g, 120)
    g.warp(*PLACE)
    _place(g, 26)
    edge = _run_south(g, 120)
    g.warp(*PLACE)
    _place(g, 2)
    near = _run_south(g, 120)
    t.check("its edge : a walk", edge * 3 <= ran * 2, (ran, edge))
    t.check("its heart : slower", near < edge, (edge, near))


def fight(g, t):
    """A fight under it : the lightning falls on its arena, on the fighters, never a K.O. ; its fog, its rain, the painted world stay (the picture)."""
    _place(g, 4)
    g.eval(f'Engine.script("./tools/agent/battle.miniska", ["{RAT}", "64"])\nDev.reply("")')
    for _ in range(80):
        g.wait(100)
        if g.talking():
            g.press("Return", 3)
        if g.fighting():
            break
    t.check("a fight", g.fighting())
    struck = lambda: [int(m.group(1)) for line in t.logs("falls on the arena") for m in [re.search(r", (\d+) fighters struck", line)] if m]
    shot = False
    for _ in range(300):
        if not g.fighting():
            break
        if struck() and not shot:
            g.wait(150)
            t.shot("fight")
            shot = True
        if struck() and sum(struck()) > 0:
            break
        if g.talking():
            g.press("Return", 3)
        g.wait(100)
    t.check("the lightning falls on the arena", len(struck()) >= 1, [line[-120:] for line in t.logs("Storm")][-5:])
    t.check("on a fighter", sum(struck()) >= 1, struck())
    _quiet(g)
    t.check("no K.O. by it", not t.logs("La foudre !"))
