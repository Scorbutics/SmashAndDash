"""The ending (SCRIPTING.md "The ending") : the cracks in the paint of the Beyond (Levels/crack.miniska), shown by the lantern on painted
ground ; the scraper lifts their paint, a fragment of the fresco of the ancients each ; the fourth : where the white tower stands is known."""
import subprocess

import spots
from sadlib import words
from caselib import SP, SPARK, _num, _quiet, _scene, _team, _warp, ROOM, S
from sadlib import ROOT, Failure

LANTERN, SCRAPER = 18, 47
# (A block of save1's Beyond : 200 blocks east of the Blank island nearest the start)
SEED = 7
SEEDS = 1


def _beyond():
    out = subprocess.run([f"{ROOT}/tools/border-lab", "places", str(SEED)], capture_output=True, text=True, timeout=60).stdout
    spots = [tuple(int(v) for v in line.split()[-2:]) for line in out.split("\n") if line.startswith("blank island at")]
    if not spots:
        raise Failure("no Blank island")
    x, y = min(spots, key=lambda p: (p[0] - S["start"][0]) ** 2 + (p[1] - S["start"][1]) ** 2)
    # (Away from where tools/case place wants the Beyond unpainted : 60 blocks east of the island)
    return x + 200, y


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    x, y = _beyond()
    return [(x + 80 * (s % 3), y + 80 * (s // 3)) for s in range(1, 4)] + [(10316, 9900)]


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


def _white(g):
    """save1's white tower (tools/border-lab places 7 : on its Blank island) : its region written (a warp there), its id (white.txt), its door."""
    out = subprocess.run([f"{ROOT}/tools/border-lab", "places", str(SEED)], capture_output=True, text=True, timeout=60).stdout
    line = next((line for line in out.split("\n") if line.startswith("white tower at")), None)
    if line is None:
        raise Failure("no white tower")
    x, y = (int(v) for v in line.split()[3:5])
    world = f"{g.folder}/Saves/save1/World"
    g.warp(f"w_{x // 40}_{(y + 8) // 40}", x % 40, (y + 8) % 40)
    g.wait(1500)
    tower = open(f"{world}/white.txt").read().split()[0]
    dx, dy = (int(v) for v in open(f"{world}/{tower}.landmark").read().split())
    return tower, dx, dy


def white(g, t):
    g.speed(10)
    _team(g, *[SPARK] * 6, level=90)
    tower, x, y = _white(g)
    g.eval(f'Bag.remove({SCRAPER}, Bag.count({SCRAPER}))\nDev.reply("")')
    g.set("toit", 0)
    # (Before its door : the block below it)
    g.warp(f"w_{x // 40}_{(y + 1) // 40}", x % 40, (y + 1) % 40)
    g.wait(800)
    _quiet(g)
    t.check("its mark", _num(g, f'Engine.variable("{tower}_blanche")') == 1, tower)
    t.check("on its Blank island", _num(g, "Map.place()") == 3, (tower, x, y, _num(g, "Map.place()")))
    t.shot("sketch")
    # (A warm game keeps its Carnet : the tower opened by a case before stays open, its door is only played closed the first time)
    opened = g.eval(f'Dev.reply((Carnet.claimed("{tower}_foudre"): string))') == "true"
    fought = _num(g, f"Carnet.stage({SP['STORM_LEGEND']})") >= 2
    if not fought and not opened:
        _use(g, x, y)
        t.check("the master of the storms never fought : closed", bool(t.logs(words("{legend.sign}"))) and _num(g, f'Engine.variable("{tower}_grattee")') == 0)
        g.eval(f'Battle.startGraded({SP["STORM_LEGEND"]}, 20, "ordinary")\nDev.reply("")')
        _quiet(g)
        g.warp(f"w_{x // 40}_{(y + 1) // 40}", x % 40, (y + 1) % 40)
        g.wait(800)
    if not opened:
        t.check("the master of the storms fought", _num(g, f"Carnet.stage({SP['STORM_LEGEND']})") >= 2, _num(g, f"Carnet.stage({SP['STORM_LEGEND']})"))
        _use(g, x, y)
        t.check("no scraper : closed", bool(t.logs("Une lame pourrait")) and _num(g, f'Engine.variable("{tower}_grattee")') == 0)
        g.eval(f'Bag.add({SCRAPER}, 1)\nDev.reply("")')
        _use(g, x, y)
        t.check("its crown scraped : open", _num(g, f'Engine.variable("{tower}_grattee")') == 1)
        g.wait(3200)
        t.shot("scraped")
    _use(g, x, y)
    g.wait(1200)
    t.check("in", g.eval("Dev.reply(Map.name())") == f"{tower}_0", g.eval("Dev.reply(Map.name())"))
    # Its roof : the being of the ancients, then the last page
    # (Not on its stairs down : 8 9)
    g.warp(f"{tower}_9", 8, 8)
    g.wait(800)
    _quiet(g)
    g.eval("Dev.reply(Walker.to(8, 6))", timeout=120)
    g.wait(1500)
    _quiet(g)
    t.check("the white being, fought", _num(g, f"Carnet.stage({SP['WHITE_BEING']})") >= 2 and bool(t.logs("Battle : ")), _num(g, f"Carnet.stage({SP['WHITE_BEING']})"))
    t.check("its battle, the white music (Battle.music)", bool(t.logs("Battle : its music, white")))
    t.check("the last page", g.eval('Dev.reply((Carnet.claimed("derniere_page"): string))') == "true" and _num(g, f"Carnet.stage({SP['LAST_PAGE']})") >= 1)
    # (Its reward undone : the borders drawn on would open every crossing of the cases after this one in this game)
    g.set("bords_dessines", 0)


def _use(g, x, y):
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.use({x}, {y}, -1))", timeout=180)
    _quiet(g)
    return got


def borders(g, t):
    """The reward (Levels/white.miniska, bords_dessines) : the paper of the borders (save1, east of the start : tools/spots.py border) a wall ; drawn on, it is a sketch of the land, walked across."""
    g.speed(10)
    base, paper, beyond = (tuple(S["border"][k]) for k in ("base", "paper", "beyond"))
    free = lambda: g.eval(f"Dev.reply((Map.blockFree({paper[0]}, {paper[1]}): string))") == "true"
    g.set("bords_dessines", 0)
    _warp(g, *S["border"]["base"], t.seed)
    t.check("the paper : a wall", not free())
    t.shot("paper")
    try:
        g.set("bords_dessines", 1)
        # (The chunks staged again : a room, then back)
        g.warp(*ROOM)
        g.wait(500)
        _warp(g, *S["border"]["base"], t.seed)
        t.check("drawn on : walked on", free())
        got = g.eval(f"Dev.reply(Walker.to({beyond[0]}, {beyond[1]}))", timeout=120)
        t.check("across", got == "arrived", got)
        t.shot("drawn")
    finally:
        g.set("bords_dessines", 0)
        g.warp(*ROOM)
        g.wait(500)


def invariant(g, t):
    """The invariant of the borders (WorldState::keepStanding) : warped onto the paper (save1, east of the start : tools/spots.py border), the trainer is put back where it stood ; the borders drawn on, it stays."""
    g.speed(10)
    where = lambda: tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())
    g.set("bords_dessines", 0)
    _warp(g, *S["border"]["base"], t.seed)
    before = where()
    g.warp(*spots.at(S["border"]["paper"]))
    g.wait(600)
    t.check("on the paper : put back", where() == before and bool(t.logs("Invariant : the trainer on the paper")), (before, where()))
    try:
        g.set("bords_dessines", 1)
        g.warp(*ROOM)
        g.wait(500)
        g.warp(*spots.at(S["border"]["paper"]))
        g.wait(600)
        t.check("the borders drawn on : it stays", where() == tuple(S["border"]["paper"]), where())
    finally:
        g.set("bords_dessines", 0)
        g.warp(*ROOM)
        g.wait(500)
