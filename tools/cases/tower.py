"""The tower of the storms (World/Dungeon theme 4, Levels/dungeon.miniska knock)."""
from caselib import BIRD, FIRE, PLACE, _num, _place, _quiet, _scene, _team

# Where the region of the world of save1 (seed 7) that has the nearest tower is
REGION = (34, 34)


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def _knock(g, name):
    """What the door says."""
    g.eval(f'Engine.script("./Levels/dungeon.miniska", ["use", "entrance", "0", "0", "{name}", "0", "w_room_10127_9882", "11", "8", "4"])\nDev.reply("")')
    said = 0
    for _ in range(40):
        g.wait(250)
        if g.talking():
            said += 1
            g.press("Return", 3)
        elif said and g.eval(f'(Carnet.claimed("{name}_foudre"): string)') == "false" and said >= 1:
            g.wait(400)
            if not g.talking():
                break
        elif said:
            break
    done = g.eval(f'(Carnet.claimed("{name}_foudre"): string)') == "true"
    _quiet(g)
    return done


def door(g, t):
    """Closed without the Prism, closed without a storm, opened by both, for good."""
    import time
    name = f"w_fleche_{int(time.time() * 10) % 1000000}_{t.seed}"
    have = _num(g, "Bag.count(42)")
    g.eval(f'Bag.remove(42, {have})\nDev.reply("")') if have else None
    t.check("no Prism", not _knock(g, name))
    _place(g, 22)
    t.check("no Prism in a storm", not _knock(g, name))
    _scene(g, t.seed)
    g.wait(400)
    g.eval('Bag.add(42, 1)\nDev.reply("")')
    t.check("no storm", not _knock(g, name))
    _place(g, 14)
    t.check("both", _knock(g, name))
    t.check("the Prism is kept", _num(g, "Bag.count(42)") == 1)
    g.eval('Bag.remove(42, 1)\nDev.reply("")')
    _quiet(g)
    _scene(g, t.seed)


def outside(g, t):
    """A region of the world has one : its landmark, its entrance (a region is written : 14 s)."""
    import glob
    import os
    g.warp(f"w_{REGION[0] * 8 + 4}_{REGION[1] * 8 + 4}", 20, 20)
    g.wait(600)
    _quiet(g)
    name = f"w_fleche_{REGION[0]}_{REGION[1]}"
    path = f"{g.folder}/Saves/save1/World/{name}.landmark"
    if t.check("its landmark", os.path.exists(path), glob.glob(f"{g.folder}/Saves/save1/World/*.landmark")):
        x, y = (int(v) for v in open(path).read().split())
        g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40 + 2)
        g.wait(800)
        t.check("its entrance", g.eval(f'(Engine.exists(Engine.entity("{name}_entrance_0")): string)') == "true")
        t.shot("tower")
    g.warp(*PLACE)


def again(g, t):
    """Back on a floor, its pits and its traps are there as the first time."""
    import re
    import subprocess
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", "fleche:3", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_fleche_\S+) :", out)
    if not m:
        raise Failure(out)

    def there(floor):
        return int(g.eval('n = 0\nfor(x = 0\n x < 68\n x = x + 1) do\nfor(y = 0\n y < 52\n y = y + 1) do\n'
                          'if Engine.exists(Engine.entity("trap_" + (x: string) + "_" + (y: string)))\nn = n + 1\nend\nend\nend\nDev.reply((n: string))'))
    g.speed(10)
    some = 0
    for f in range(3):
        counts = []
        for _ in range(3):
            g.warp(f"{m.group(1)}_{f}", 8, 11)
            g.wait(400)
            _quiet(g)
            counts.append(there(f))
            g.warp(*PLACE)
            g.wait(200)
        some += counts[0]
        t.check(f"floor {f}, the second time, the third", counts[0] == counts[1] == counts[2], counts)
    t.check("there are some", some > 0)
