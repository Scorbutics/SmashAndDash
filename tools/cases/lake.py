"""The cave under the frozen lake (World/Dungeon/Lake, LakeCave, Levels/lake.miniska) : written in the world of a warm game (sad_lake_put),
the trainer at its way in, in spring. Its way of fewest changes of season (the plan's) played on foot : walked to a stone, its season set
(the map of that season entered again where the trainer stands), the stairs walked onto, the frozen pool of the bottom reached in winter."""
import glob
import shutil
import subprocess

from caselib import _num, _quiet, _scene
from sadlib import ROOT, Failure

SEEDS = 6
REGION = "900, 900"


def setup(g, t):
    g.speed(10)
    world = f"{g.folder}/Saves/save1/World"
    # (Its maps : this seed's, those of a case before gone ; its variables as at the start)
    for old in glob.glob(f"{world}/w_lac_*"):
        shutil.rmtree(old)
    out = subprocess.run([f"{ROOT}/build/bin/sad_lake_put", str(t.seed), "20", "w_253_247", "20", "20", "900", "900", f"{ROOT}/Resources/Chipsets/corr.png", world],
                         capture_output=True, text=True)
    if out.returncode:
        raise Failure(f"sad_lake_put : {out.stderr}")
    lines = out.stdout.strip().split("\n")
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
            x, y = map(int, words[1:])
            t.check("the frozen pool, in winter", _map(g).endswith("_3") and _to(g, x, y) == "arrived", (_map(g), step))
            t.shot("pool")


def out(g, t):
    """The way out : in winter the ice of the lake up there is too thin (a message, the trainer stays) ; in another season, out."""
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
