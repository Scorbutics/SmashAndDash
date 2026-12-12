"""The heart of the miasm of the Pinceaux (packs/pinceaux : Levels/miasm.miniska, placed by its hook of the regions miasm_heart.miniska ;
SCRIPTING.md "The lands as files", the edges) : out of its season the ford from the valley is closed ; past it the heart waits ; fought and
beaten : the variable douves_pinceaux, every ford of the miasm open in every season (World/WorldStreamer moatOpen). The fords themselves in
their seasons : tools/ford-walk."""
from caselib import PLACE, ROOM, SPARK, _num, _quiet, _scene, _team

SEEDS = 1
LAND = "pinceaux"
OPEN = f"douves_{LAND}"
HEART = f"coeur_{LAND}"
# (The valley : its number after the most lands there may be, borders::ValleyNumber)
VALLEY = 8
WINTER = 3


def _ford(g):
    """The ford from the valley into the land of a moat whose fords have their seasons (Map.fords : its ends outside and inside, its
    season), None : none in this world."""
    listed = g.eval('f = Map.fords()\nout = ""\nf | (line) do\nout = out + line + ";"\nend\nDev.reply(out)')
    for line in [l for l in listed.split(";") if l.strip()]:
        a, b, ox, oy, ix, iy, season = (int(w) for w in line.split())
        if a == VALLEY and season >= 0:
            return (ox, oy), (ix, iy), season
    return None


def _warm_blocks(g):
    ford = _ford(g)
    if ford is None:
        return []
    (ox, oy), (ix, iy), _ = ford
    # (And farther in : its heart may stand in the next region, Data/World/regions/miasm_heart.miniska)
    return [(ox, oy), (ix, iy), (ix + (ix - ox) // 2, iy + (iy - oy) // 2)]


def _warp(g, x, y):
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(400)


def _free(g, x, y):
    """The nearest block that is dry and free around (x, y)."""
    for r in range(0, 8):
        for j in range(-r, r + 1):
            for i in range(-r, r + 1):
                if max(abs(i), abs(j)) == r and g.eval(f"Dev.reply((Map.blockFree({x + i}, {y + j}): string) + (Map.blockHasProperty(0, {x + i}, {y + j}, 1): string))") == "truefalse":
                    return x + i, y + j
    return x, y


def _across(g, t, outside, inside, season):
    """Walked across the ford in this season (its region's : read as its chunks come, through a room) : "arrived", or why not."""
    middle = ((outside[0] + inside[0]) // 2, (outside[1] + inside[1]) // 2)
    g.set(f"season_{middle[0] // 320}_{middle[1] // 320}", season + 1)
    g.warp(*ROOM)
    g.wait(300)
    _warp(g, *inside)
    _warp(g, *outside)
    _scene(g, t.seed, quiet=True)
    start = _free(g, *outside)
    _warp(g, *start)
    end = _free(g, *inside)
    # (Walker.way plans through the chunks not loaded yet : walked, as tools/ford-walk)
    way = g.eval(f"Dev.reply(Walker.way({end[0]}, {end[1]}))", timeout=30)
    return g.eval(f"Dev.reply(Walker.to({end[0]}, {end[1]}))", timeout=120) if way.startswith("way") else way


def heart(g, t):
    # (The borders of the world are known outdoors : Map.fords)
    g.warp(*PLACE)
    g.wait(300)
    ford = _ford(g)
    if ford is None:
        return t.skip("no moat with its seasons out of the valley in this world")
    outside, inside, season = ford
    g.speed(4)
    g.set(OPEN, 0)
    _team(g, SPARK, SPARK, SPARK, level=90)
    out = (season + 1) % 4
    way = _across(g, t, outside, inside, out)
    t.check("out of its season : closed", way != "arrived", way)
    # (Past it : its heart, as its chunk comes)
    _warp(g, *_free(g, *inside))
    g.wait(800)
    _scene(g, t.seed, quiet=True)
    t.check("its heart past the ford", g.eval(f'Dev.reply((Engine.exists(Engine.entity("{HEART}")): string))') == "true")
    t.shot("heart")
    drops = _num(g, "Bag.count(7)")
    _quiet(g)
    got = g.eval(f'Dev.reply(Walker.useNamed("{HEART}", -1))', timeout=180)
    _quiet(g)
    g.wait(1500)
    _quiet(g)
    t.check("fought", bool(t.logs("Battle : ")), got)
    t.check("beaten : open for good", _num(g, f'Engine.variable("{OPEN}")') == 1 and _num(g, "Bag.count(7)") == drops + 2, (_num(g, f'Engine.variable("{OPEN}")'), _num(g, "Bag.count(7)")))
    t.check("its heart gone", g.eval(f'Dev.reply((Engine.exists(Engine.entity("{HEART}")): string))') == "false")
    way = _across(g, t, outside, inside, out)
    t.check("out of its season : open now", way == "arrived", way)
    way = _across(g, t, outside, inside, WINTER if season != WINTER else 0)
    t.check("in another season : open too", way == "arrived", way)
    t.shot("open")
    g.set(OPEN, 0)
