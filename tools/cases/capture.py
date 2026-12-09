"""The capture style (the items of capture, the creature sent out and called back : the plan of the packs, step 4) : what the trainer does
with it, seen at fixed moments of a battle (the warm games in lockstep : the same frame each time, --shot their pictures, to compare a
style with another, the Kanto pack with its baseline). A battle against a wild creature (19) on the open field, started without waiting for it :
- summon : its creature sent out at the start (in the air, landed, out) ;
- bag : a capture item of the bag used in the real time (Battle.item) : on its way, on the target, its shakes, its end (caught or not) ;
- recall : its creature called back at the end of a battle won ;
- clash : a capture item played in a clash (the autoplay plays it first : dev_clash_item, Data/Battle/turn.miniska).
Two runs compared pixel for pixel : on fresh warm games (tools/case --down first, with the same SAD_PACKS : the warm games of a pack are its own ; a game that played other cases has another battle, its
AI's timers) ; then only what runs on the real clock differs (the blinking mark of a dialog)."""
import re

from caselib import RAT, FIRE, _quiet, _scene, _team, PLACE
from sadlib import Failure

Wild, WildLevel = RAT, 6
Item = 2


def _start(g, t, level=3):
    g.speed(10)
    g.warp(*PLACE)
    _team(g, FIRE, level=level)
    # (Facing right, whatever it did before in this game : the creature goes out that way)
    g.eval('Character.setDirection(Engine.entity("trainer"), 1)\nDev.reply("")')
    _scene(g, t.seed, quiet=True)
    g.eval(f'Bag.add({Item}, 5)\nDev.reply("")')
    g.eval(f'Engine.script("./tools/agent/battle.miniska", ["{Wild}", "{WildLevel}"])\nDev.reply("")')


def _shots(g, t, moments, prefix):
    """Pictures at those moments (ms from now)."""
    now = 0
    for at, name in moments:
        g.wait(at - now)
        now = at
        t.shot(f"{prefix}_{name}")


def _logged(t, pattern):
    """A line of the log of the case that the pattern finds."""
    return any(re.search(pattern, line) for line in t.logs(""))


def _until(g, t, pattern, ms, step=50):
    for _ in range(0, ms, step):
        if _logged(t, pattern):
            return True
        g.wait(step)
    return _logged(t, pattern)


def summon(g, t):
    _start(g, t)
    _shots(g, t, [(1500, "thrown"), (1950, "landing"), (2100, "open"), (2400, "out")], "summon")
    t.check("the battle started", g.fighting())
    t.check("its creature out, the fight on", _until(g, t, "Battle : fight in the arena", 3000))
    _quiet(g)


def bag(g, t):
    _start(g, t)
    g.wait(2700)
    t.check("the item used", g.eval(f"Dev.reply((Battle.item({Item}): string))") == "true")
    _shots(g, t, [(400, "way"), (1000, "target"), (2200, "shake"), (4400, "end")], "bag")
    _quiet(g)
    t.check("rolled", _logged(t, "Battle : the trainer uses the item 2") and _logged(t, rf"at the wild \w+ {Wild} \(chance"))
    t.check("caught or broken free", bool(_logged(t, rf"the wild \w+ {Wild} is captured") or _logged(t, r"the wild \w+ breaks free")))


def recall(g, t):
    _start(g, t, level=30)
    if not _until(g, t, "Battle won : the outro", 30000):
        raise Failure("the battle is not won")
    _shots(g, t, [(200, "start"), (500, "way"), (900, "back")], "recall")
    _quiet(g)
    t.check("over", not g.fighting())


def clash(g, t):
    _start(g, t, level=8)
    g.wait(2700)
    g.set("dev_clash_item", Item)
    t.check("a clash", g.eval("Dev.reply((Battle.clash(): string))") == "true")
    if not _until(g, t, rf"at the wild \w+ {Wild} \(chance", 20000):
        raise Failure("no capture item played in the clash")
    _shots(g, t, [(300, "thrown"), (900, "in"), (1800, "shake"), (6000, "end")], "clash")
    _quiet(g)
    t.check("caught or broken free", bool(_logged(t, rf"the wild \w+ {Wild} is captured") or _logged(t, "breaks free")))
