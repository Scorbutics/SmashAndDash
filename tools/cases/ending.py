"""The ending (SCRIPTING.md "The ending") : the cracks in the paint of the Beyond (Levels/crack.miniska), shown by the lantern on painted
ground ; the scraper lifts their paint, a fragment of the fresco of the ancients each ; the fourth : where the white tower stands is known."""
import subprocess

from caselib import _num, _quiet, _scene, _warp
from sadlib import ROOT, Failure

LANTERN, SCRAPER = 18, 47
# (A block of save1's Beyond : 60 blocks east of the Blank island nearest the start, tools/case place)
SEED = 7


def _beyond():
    out = subprocess.run([f"{ROOT}/tools/border-lab", "places", str(SEED)], capture_output=True, text=True, timeout=60).stdout
    spots = [tuple(int(v) for v in line.split()[-2:]) for line in out.split("\n") if line.startswith("blank island at")]
    if not spots:
        raise Failure("no Blank island")
    x, y = min(spots, key=lambda p: (p[0] - 10140) ** 2 + (p[1] - 9900) ** 2)
    return x + 60, y


def _arrive(g, cx, cy, roll=5):
    g.eval(f'Engine.script("./Levels/crack.miniska", ["arrive", "w_{cx}_{cy}", "{cx * 40}", "{cy * 40}", "0", "{roll}"])\nDev.reply("")')
    g.wait(300)


def _crack(g, cx, cy):
    """Its block, None : not there."""
    name = f"craquelure_{cx}_{cy}"
    if g.eval(f'Dev.reply((Engine.exists(Engine.entity("{name}")): string))') != "true":
        return None
    return tuple(int(v) for v in g.eval(f'e = Engine.entity("{name}")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split())


def cracks(g, t):
    g.speed(10)
    x, y = _beyond()
    # (Chunks of its own a seed : never scraped by a case before)
    x, y = x + 80 * (t.seed % 3), y + 80 * (t.seed // 3)
    _warp(g, x, y, t.seed)
    _scene(g, t.seed, quiet=True)
    t.check("the Beyond", _num(g, "Map.place()") == 2)
    g.eval(f'Bag.remove({LANTERN}, Bag.count({LANTERN}))\nBag.remove({SCRAPER}, Bag.count({SCRAPER}))\nDev.reply("")')
    cx, cy = x // 40, y // 40
    # (9 chunks around : a chunk may have no open place for one, or lie out of the Beyond ; the first 4 that have one)
    chunks = [(cx + i, cy + j) for j in (-1, 0, 1) for i in (-1, 0, 1)]
    _arrive(g, *chunks[0])
    t.check("no lantern : nothing", _crack(g, *chunks[0]) is None)
    g.eval(f'Bag.add({LANTERN}, 1)\nDev.reply("")')
    for c in chunks:
        g.eval(f'Map.paintAt({c[0] * 40 + 20}, {c[1] * 40 + 20}, 30)\nDev.reply("")')
    scraped = 0
    _arrive(g, *chunks[0], roll=6)
    t.check("not its roll : nothing", _crack(g, *chunks[0]) is None)
    before = len(g.eval('r = ""\nCarnet.claims("fresque_") | (v, k) do\nr = r + v + " "\nend\nDev.reply(r)').split())
    for c in chunks:
        if scraped == 4:
            break
        n = scraped
        # (In its chunk : the game places them as their chunk comes, a chunk not there yet would lose it)
        g.warp(f"w_{c[0]}_{c[1]}", 20, 20)
        g.wait(300)
        _arrive(g, *c)
        at = _crack(g, *c)
        if at is None:
            continue
        scraped += 1
        # (Beside it : the blocks around a crack are free, Levels/crack.miniska place ; the land between two may be cliffs)
        # (A warp only : Map.scene clears what stands around)
        g.warp(f"w_{at[0] // 40}_{(at[1] + 2) // 40}", at[0] % 40, (at[1] + 2) % 40)
        g.wait(300)
        if n == 0:
            _quiet(g)
            g.eval(f"Dev.reply(Walker.use({at[0]}, {at[1]}, -1))", timeout=120)
            _quiet(g)
            t.check("no scraper : still there", _crack(g, *c) is not None)
            g.eval(f'Bag.add({SCRAPER}, 1)\nDev.reply("")')
            t.shot("crack")
        _quiet(g)
        got = g.eval(f"Dev.reply(Walker.use({at[0]}, {at[1]}, -1))", timeout=120)
        _quiet(g)
        t.check(f"scraped : a fragment ({c} {at} : {got})", _crack(g, *c) is None and g.eval(f'Dev.reply((Carnet.claimed("fresque_{c[0]}_{c[1]}"): string))') == "true")
    t.check("the lantern, painted : cracks (4 chunks of 9)", scraped == 4, scraped)
    after = len(g.eval('r = ""\nCarnet.claims("fresque_") | (v, k) do\nr = r + v + " "\nend\nDev.reply(r)').split())
    t.check("four more fragments", after == before + 4, (before, after))
    t.check("the white tower known", g.eval('Dev.reply((Carnet.claimed("tour_blanche"): string))') == "true")
