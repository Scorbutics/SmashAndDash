"""What the player walks onto."""
import threading

from caselib import BIRD, FIRE, PLACE, _quiet, _scene, _team

# The end of a channel of save1 : a block of water, water on its right half only, the ground to walk on beside it
SHORE = (10635, 9926)


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def _hold(g, keys, n):
    """Keys held together."""
    from sadlib import Game
    other = Game.__new__(Game)
    other.run, other.folder = g.run, g.folder
    threads = [threading.Thread(target=other.press, args=(k, n)) for k in keys[1:]]
    for thread in threads:
        thread.start()
    g.press(keys[0], n)
    for thread in threads:
        thread.join()


def shore(g, t):
    """Nobody goes onto the water without a Pokemon for it, from the shore of a block of water either ; read again there, nobody is put on one."""
    x, y = SHORE
    over = 0
    for keys in ("W", "S", "A", "D", "WA", "WD", "SA", "SD"):
        for first in ("", "W", "S", "A", "D"):
            g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
            _scene(g, t.seed)
            mark = len(t.logs("surf "))
            if first:
                g.press(first, 6)
            for _ in range(2):
                _hold(g, keys, 10)
                on = g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockHasProperty(0, Map.blockX(p), Map.blockY(p), 1): string))') == "true"
                over += on
                if on:
                    g.eval('Engine.script("./Levels/surf.miniska", []: string)\nDev.reply("")')
            g.wait(300)
            _quiet(g)
            t.check(f"{first or '-'} then {keys}", g.variable("surfing") == 0 and len(t.logs("surf ")) == mark, g.where())
            g.set("surfing", 0)
            g.eval('Character.setLayer(Engine.entity("trainer"), 1)\nDev.reply("")')
    t.check("its feet were over it", over > 3, over)
    g.warp(*PLACE)
