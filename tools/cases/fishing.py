"""Fishing (Levels/fishing.miniska ; World/Angler, World/Fishing.h ; Graphic/GUI/FishingView) at the shore of the test world (tools/spots.py
shore : the water on its right) : the action key facing the water asks, with the rod only ; the line cast, the float on the water ; struck
at the bite, the chromis leaps out and is fought ; too early, too late, nothing : reeled in, no fight. What bites and when is given
(tools/agent/fish.miniska), the moments caught as they come (Map.fishing : the game runs only during the requests)."""
import os
import re

import spots
from caselib import SPARK, SPLASHER, _team, S, _quiet, _scene

ROD = 55
MAGICARPE = SPLASHER


def _start(g, t, rod=True):
    g.speed(10)
    g.warp(*spots.at(S["shore"]))
    _scene(g, t.seed, quiet=True)
    # (A team that wins what bites : a fight lost ends in its outro, the next cast would come during it)
    _team(g, SPARK, level=40)
    give = f"Bag.add({ROD}, 1)\n" if rod else ""
    g.eval(f'for(i = 0\n i < Party.size()\n i = i + 1) do\nParty.heal(i, 999)\nend\nBag.remove({ROD}, Bag.count({ROD}))\n{give}'
           'Character.setDirection(Engine.entity("trainer"), 1)\nDev.reply("")')


def _phase(g):
    return g.eval("Dev.reply(Map.fishing())")


def _until(g, phases, ms=15000, step=40):
    """Until the line is in one of "phases" ("" : none), in steps of the game : the moment is not passed."""
    for _ in range(0, ms, step):
        p = _phase(g)
        if p in phases:
            return p
        g.wait(step)
    return _phase(g)


def _ends(g):
    """How the lines ended, in turn (the log of the game : World/Angler)."""
    with open(os.path.join(g.folder, "stdout.log"), errors="replace") as log:
        return re.findall(r"Fishing : over, (\w+)", log.read())


def _cast(g, *plan):
    g.eval(f'Engine.script("./tools/agent/fish.miniska", [{", ".join(chr(34) + str(v) + chr(34) for v in plan)}])\nDev.reply("")')


def offer(g, t):
    """The action key facing the water : nothing without the rod ; with it, asked ; no : nothing ; yes : the line cast, given up with the back key."""
    _start(g, t, rod=False)
    g.press("Return", 3)
    g.wait(300)
    t.check("without the rod : nothing asked", not g.talking() and _phase(g) == "")
    g.eval(f'Bag.add({ROD}, 1)\nDev.reply("")')
    g.press("Return", 3)
    g.wait(300)
    t.check("with the rod : asked", g.talking())
    t.shot("asked")
    g.press("Escape", 3)
    g.wait(300)
    t.check("no : no line", not g.talking() and _phase(g) == "")
    g.press("Return", 3)
    g.wait(300)
    g.press("Return", 3)
    t.check("yes : the float on the water", _until(g, {"wait"}) == "wait")
    g.wait(500)
    t.shot("float")
    ended = len(_ends(g))
    g.press("Escape", 3)
    t.check("the back key : reeled in", _until(g, {""}) == "" and _ends(g)[ended:] == ["cancel"])
    g.wait(300)
    t.shot("after")
    t.check("given up : nothing said, the trainer free", not g.talking() and g.eval('Dev.reply((Character.movement(Engine.entity("trainer")): string))') != "locked")


def hooked(g, t):
    """It bites, struck at once : it leaps out of the water at the float, then the battle."""
    _start(g, t)
    before = int(g.eval("Dev.reply((Battle.battles(): string))"))
    _cast(g, MAGICARPE, 1500, 800, 700)
    t.check("a nibble, then it bites", _until(g, {"bite"}) == "bite")
    g.wait(80)
    t.shot("bite")
    g.press("Return", 2)
    t.check("struck in time : it leaps out", _until(g, {"leap"}, ms=200) == "leap")
    g.wait(500)
    t.shot("leap")
    _until(g, {""}, ms=3000)
    for _ in range(60):
        if g.fighting():
            break
        g.wait(100)
    t.check("then the battle", g.fighting() or int(g.eval("Dev.reply((Battle.battles(): string))")) > before)
    _quiet(g)


def missed(g, t):
    """Too early (during a nibble), too late, nothing there : reeled in, told, no battle."""
    _start(g, t)
    before = int(g.eval("Dev.reply((Battle.battles(): string))"))
    ended = len(_ends(g))
    _cast(g, MAGICARPE, 3000, 800, 1000)
    _until(g, {"wait"})
    g.wait(1050)
    g.press("Return", 2)
    _until(g, {""})
    t.check("too early : told", g.talking())
    _quiet(g)
    _cast(g, MAGICARPE, 1000, 500)
    _until(g, {"bite"})
    t.shot("late")
    _until(g, {""})
    t.check("too late : told", g.talking())
    _quiet(g)
    _cast(g, 0, 1200, 800)
    _until(g, {""})
    t.check("nothing : told", g.talking())
    _quiet(g)
    t.check("in turn : early, late, nothing", _ends(g)[ended:] == ["early", "late", "nothing"], str(_ends(g)[ended:]))
    t.check("no battle", int(g.eval("Dev.reply((Battle.battles(): string))")) == before)


def bag(g, t):
    """The rod from the bag (Levels/field.miniska), its dice : the line goes out over the water in front ; struck at each bite, a few casts
    give a battle."""
    _start(g, t)
    before = int(g.eval("Dev.reply((Battle.battles(): string))"))
    for _ in range(6):
        g.eval(f'Engine.script("./tools/agent/use.miniska", ["{ROD}"])\nDev.reply("")')
        if _until(g, {"bite", ""}, ms=9000) == "bite":
            g.press("Return", 2)
            _until(g, {""}, ms=3000)
            for _ in range(60):
                if g.fighting():
                    break
                g.wait(100)
        _quiet(g)
        if int(g.eval("Dev.reply((Battle.battles(): string))")) > before:
            break
    t.check("a bite struck : a battle", int(g.eval("Dev.reply((Battle.battles(): string))")) > before)
