"""The cave under the frozen lake (World/Dungeon/Lake, LakeCave, Levels/lake.miniska) : written in the world of a warm game (sad_lake_put),
the trainer at its way in, in spring. Its way of fewest changes of season (the plan's) played on foot : walked to a stone, its season set
(the map of that season entered again where the trainer stands), the stairs walked onto, the frozen pool of the bottom reached in winter."""
import glob
import shutil
import subprocess

from caselib import SPARK, _closed, _num, _quiet, _scene, _team, _warp, VILLAGE
from sadlib import ROOT, Failure

SEEDS = 6
REGION = "900, 900"
# (World/Dungeon/Moat.h LakeWater)
LAKE_WATER = 14


def _put(g, seed, mouth=VILLAGE, region=(900, 900)):
    """Its maps written (this seed's, those of a case before gone) : the block the trainer comes in on, the way of the plan."""
    world = f"{g.folder}/Saves/save1/World"
    # (Out of them, what the game kept of them forgotten : the characters of the cave of a case before, Map.forget)
    g.warp(*VILLAGE)
    g.wait(300)
    g.eval('Map.forget("w_lac_")\nDev.reply("")')
    for old in glob.glob(f"{world}/w_lac_*"):
        shutil.rmtree(old)
    out = subprocess.run([f"{ROOT}/build/bin/sad_lake_put", str(seed), "20", *map(str, mouth), *map(str, region), f"{ROOT}/Resources/Chipsets/corr.png", world],
                         capture_output=True, text=True)
    if out.returncode:
        raise Failure(f"sad_lake_put : {out.stderr}")
    return out.stdout.strip().split("\n")


def _inside(g, t):
    """The cave of the seed of the case, the trainer at its way in, in spring ; its guards beaten."""
    g.speed(10)
    lines = _put(g, t.seed)
    g.set("season_900_900", 1)
    for name in ["lac_champion", "lac_boss"] + [f"lac_{f}_{k}" for f in range(3) for k in range(6)]:
        g.set(name, 1)
    entry = [v.strip() for v in lines[0].split(",")]
    g.warp(entry[0], int(entry[1]), int(entry[2]))
    g.wait(400)
    _scene(g, t.seed, quiet=True)
    t.data = lines[1:]


def _map(g):
    return g.eval("Dev.reply(Map.name())")


def _to(g, x, y):
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=120)
    _quiet(g)
    return got


def way(g, t):
    """The way of the plan, from spring : each stone, each stairs, then the frozen pool, in winter."""
    _inside(g, t)
    t.check("a way", len(t.data) >= 4 and t.data[-1].startswith("goal"), t.data)
    for step in t.data:
        words = step.split()
        if words[0] == "stone":
            f, x, y, season = map(int, words[1:])
            t.check(f"beside the stone ({step})", _to(g, x, y) == "arrived", (_map(g), step))
            g.eval(f'Engine.script("./Levels/lake.miniska", ["set", "{season}", "{f}", {", ".join(f'"{v.strip()}"' for v in REGION.split(","))}])\nDev.reply("")')
            g.wait(1200)
            t.check(f"the season set ({step})", _map(g) == f"w_lac_{f}_{season}", _map(g))
        elif words[0] == "stairs":
            f, x, y = map(int, words[1:])
            _to(g, x, y)
            g.wait(1200)
            t.check(f"down or up the stairs ({step})", not _map(g).startswith(f"w_lac_{f}_"), _map(g))
        else:
            # (Its middle : the outline of its master asleep there ; beside it)
            x, y = map(int, words[1:])
            t.check("the frozen pool, in winter", _map(g).endswith("_3") and _to(g, x, y + 1) == "arrived", (_map(g), step))
            t.shot("pool")


def out(g, t):
    """The way out : in winter the ice of the lake up there is too thin (a message, the trainer stays) ; in another season, out."""
    _inside(g, t)
    entry = g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split()
    x, y = int(entry[0]), int(entry[1])
    # (The mat : 2 blocks below where the trainer came in)
    g.eval(f'Engine.script("./Levels/lake.miniska", ["set", "3", "0", "900", "900"])\nDev.reply("")')
    g.wait(1200)
    g.eval(f"Dev.reply(Walker.to({x}, {y + 2}))", timeout=60)
    g.wait(800)
    t.check("winter : told, still inside", bool(t.logs("trop fine pour te porter")) and _map(g) == "w_lac_0_3", _map(g))
    _quiet(g)
    g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=60)
    g.eval(f'Engine.script("./Levels/lake.miniska", ["set", "1", "0", "900", "900"])\nDev.reply("")')
    g.wait(1200)
    g.eval(f"Dev.reply(Walker.to({x}, {y + 2}))", timeout=60)
    g.wait(1500)
    _quiet(g)
    t.check("summer : out", _map(g).startswith("w_2"), _map(g))


def _lake():
    """save1's lake (tools/border-lab places 7) : its middle, its region."""
    out = subprocess.run([f"{ROOT}/tools/border-lab", "places", "7"], capture_output=True, text=True, timeout=60).stdout
    line = next((line for line in out.split("\n") if line.startswith("frozen lake at")), None)
    if line is None:
        raise Failure("no frozen lake")
    words = line.replace("(", "").replace(")", "").split()
    return (int(words[3]), int(words[4])), (int(words[6]), int(words[7]))


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    (mx, my), _ = _lake()
    return [(mx, my + LAKE_WATER + 4)]


def above(g, t):
    """The lake of save1 : winter, its thin ice neither walked on (its islet out of reach) ; painted summer, its bed walked to the islet,
    the mouth : the first floor of the cave in summer ; out of it, back on the islet."""
    (mx, my), (rx, ry) = _lake()
    g.speed(10)
    # (Its cave as the world writes it with its region : the plan of the seed of the world, its way out before the mouth)
    _put(g, 7, (f"w_{mx // 40}_{(my + 1) // 40}", mx % 40, (my + 1) % 40), (rx, ry))
    g.set(f"season_{rx}_{ry}", 0)
    _warp(g, mx, my + LAKE_WATER + 4)
    t.check("winter, of itself", _num(g, "Map.season()") == 3, _num(g, "Map.season()"))
    t.check("the thin ice : no way to the islet", *_closed(g, mx, my + 1))
    t.shot("winter")
    g.set(f"season_{rx}_{ry}", 2)
    _warp(g, mx, my + LAKE_WATER + 4)
    t.check("summer : its bed to the islet", _to(g, mx, my + 1) == "arrived", _map(g))
    t.shot("summer")
    _to(g, mx, my)
    g.wait(1200)
    t.check("the mouth : the cave in summer", _map(g) == "w_lac_0_1", _map(g))
    entry = g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split()
    _to(g, int(entry[0]), int(entry[1]) + 2)
    g.wait(1500)
    _quiet(g)
    t.check("out : on the islet", _map(g).startswith("w_2") and g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))') == f"{mx} {my + 1}",
            (_map(g), g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))')))


def master(g, t):
    """The legend of the snows, asleep under the ice of the bottom (its outline, pnj1060), only in winter : its boss there, nothing ; no wax, nothing ;
    the wax, its outline painted : the duel. Not caught, it flies away ; back once the lake was in another season, then winter again."""
    _inside(g, t)
    _team(g, *[SPARK] * 3, level=70)
    goal = next(step for step in t.data if step.startswith("goal")).split()
    x, y = int(goal[1]), int(goal[2])
    g.set("dormeur_parti", 0)
    g.set("lac_boss", 0)
    g.eval('Bag.remove(46, Bag.count(46))\nDev.reply("")')
    g.warp("w_lac_2_3", x, y + 1)
    g.wait(800)
    _quiet(g)
    t.check("its outline, in winter", g.eval('Dev.reply((Engine.exists(Engine.entity("lac_dormeur")): string))') == "true")
    got = _use(g, x, y)
    t.check("its boss there : nothing", bool(t.logs("veille encore")) and not t.logs("Battle : ") and _outline(g), got)
    g.set("lac_boss", 1)
    _use(g, x, y)
    t.check("no wax : nothing", bool(t.logs("Sans cire")) and _outline(g))
    g.eval('Bag.add(46, 1)\nDev.reply("")')
    _use(g, x, y)
    t.check("the wax, painted : the duel", bool(t.logs("ouvre les yeux")) and _num(g, "Bag.count(46)") == 0)
    t.check("not caught : flown away, gone", _num(g, 'Engine.variable("dormeur_parti")') == 1 and not _outline(g))
    g.warp("w_lac_2_3", x, y + 1)
    g.wait(800)
    t.check("still gone in winter", not _outline(g))
    g.eval('Engine.script("./Levels/lake.miniska", ["set", "0", "2", "900", "900"])\nDev.reply("")')
    g.wait(1200)
    g.eval('Engine.script("./Levels/lake.miniska", ["set", "3", "2", "900", "900"])\nDev.reply("")')
    g.wait(1200)
    t.check("another season, then winter : back", _outline(g))


def _outline(g):
    return g.eval('Dev.reply((Engine.exists(Engine.entity("lac_dormeur")): string))') == "true"


def _use(g, x, y):
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.use({x}, {y}, -1))", timeout=180)
    _quiet(g)
    return got


def look(g, t):
    """Its tileset (tools/render3d/scenes/lake.js) : the first floor in each season, as the trainer comes in (--shot : a picture of each)."""
    lines = _put(g, t.seed)
    entry = [v.strip() for v in lines[0].split(",")]
    for season in range(4):
        g.warp(f"w_lac_0_{season}", int(entry[1]), int(entry[2]))
        g.wait(600)
        t.check(f"the season {season}", _map(g) == f"w_lac_0_{season}", _map(g))
        t.shot(f"season{season}")
